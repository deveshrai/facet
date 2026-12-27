// SPDX-License-Identifier: GPL-3.0-or-later
#include "state.h"

#include <private/qqmlanybinding_p.h>

#include <QColor>
#include <QJSValue>
#include <QMetaProperty>
#include <QQmlProperty>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSet>

#include <functional>

using namespace Qt::StringLiterals;

// "Rectangle_QMLTYPE_12" and "Rectangle_QMLTYPE_31_QML_40" are the same before and after a change.
static QString className(const QObject *o)
{
    QString n = QString::fromLatin1(o->metaObject()->className());
    if (const qsizetype i = n.indexOf("_QML"_L1); i > 0)
        n.truncate(i);
    return n;
}

// Calls f for each object with its place: the way to it from the root, by class and number.
static void walk(QObject *root, const QString &place, const std::function<void(QObject *, const QString &)> &f)
{
    QSet<QObject *> seen;
    const std::function<void(QObject *, const QString &)> go = [&](QObject *o, const QString &at) {
        if (seen.contains(o) || seen.size() > 20000)
            return;
        seen.insert(o);
        f(o, at);
        QObjectList next;
        if (auto *w = qobject_cast<QQuickWindow *>(o))
            next << w->contentItem();
        if (auto *i = qobject_cast<QQuickItem *>(o))
            for (QQuickItem *c : i->childItems())
                next << c;
        for (QObject *c : o->children())
            if (!next.contains(c))
                next << c;
        QHash<QString, int> count;
        for (QObject *c : std::as_const(next)) {
            const QString n = className(c);
            go(c, at + '/' + n + QString::number(count[n]++));
        }
    };
    go(root, place);
}

static void everything(QObject *root, const QList<QObject *> &singletons,
                       const std::function<void(QObject *, const QString &)> &f)
{
    if (root)
        walk(root, "app"_L1, f);
    for (QObject *s : singletons)
        walk(s, className(s), f);
}

// Where the properties written in QML begin; those before are Qt's.
static int ownFrom(const QObject *o)
{
    int from = o->metaObject()->propertyCount();
    for (const QMetaObject *m = o->metaObject(); m && QByteArrayView(m->className()).contains("_QML"); m = m->superClass())
        from = m->propertyOffset();
    return from;
}

// The app's own properties, and of Qt's those that people and scripts change. Not sizes, places and
// the like: layouts set them, and would be given the ones from before the edit.
static bool carries(const QMetaProperty &p, int ownFrom)
{
    if (!p.isWritable() || !p.isReadable() || p.isConstant())
        return false;
    static const QSet<QByteArray> ofQt{"checked", "checkState", "color", "contentX", "contentY", "currentIndex", "currentTime",
                                       "cursorPosition", "displayText", "editText", "enabled", "muted", "opacity", "placeholderText",
                                       "playing", "position", "running", "selectedColor", "selectedDate", "selectedFile", "selectedFolder",
                                       "source", "state", "text", "value", "visible", "volume", "month", "year", "from", "to", "z"};
    if (p.propertyIndex() < ownFrom && !ofQt.contains(p.name()))
        return false;
    switch (p.typeId()) {
    case QMetaType::Bool: case QMetaType::Int: case QMetaType::UInt: case QMetaType::Double: case QMetaType::Float:
    case QMetaType::QString: case QMetaType::QColor: case QMetaType::QUrl: case QMetaType::QDate: case QMetaType::QDateTime:
    case QMetaType::QPointF: case QMetaType::QSizeF: case QMetaType::QRectF: case QMetaType::QVariant:
        return true;
    default:
        return p.isEnumType() || p.metaType() == QMetaType::fromType<QJSValue>();
    }
}

static bool same(const QVariant &a, const QVariant &b)
{
    if (a.metaType() == QMetaType::fromType<QJSValue>() && b.metaType() == a.metaType())
        return a.value<QJSValue>().strictlyEquals(b.value<QJSValue>());
    return a == b;
}

State::Values State::read(QObject *root, const QList<QObject *> &singletons)
{
    Values v;
    everything(root, singletons, [&](QObject *o, const QString &at) {
        const QMetaObject *m = o->metaObject();
        const int own = ownFrom(o);
        for (int i = 0; i < m->propertyCount(); ++i) {
            const QMetaProperty p = m->property(i);
            if (!carries(p, own) || (o->isWindowType() && p.name() == QByteArrayView("visible")) || QQmlAnyBinding::ofProperty(o, QQmlPropertyIndex(p.propertyIndex())))
                continue; // a binding finds its value again by itself
            QVariant x = p.read(o);
            if (x.metaType() == QMetaType::fromType<QJSValue>())
                x = x.value<QJSValue>().toVariant(); // the engine it's from goes away with the app
            if (x.metaType().flags() & QMetaType::PointerToQObject)
                continue; // that object won't be there any more
            v.insert(at + '.' + QString::fromLatin1(p.name()), x);
        }
    });
    return v;
}

State::Values State::changes(const Values &before, const Values &now)
{
    Values v;
    for (auto it = now.cbegin(); it != now.cend(); ++it)
        if (const auto b = before.constFind(it.key()); b != before.cend() && !same(*b, *it))
            v.insert(it.key(), *it);
    return v;
}

static void write(QObject *root, const QList<QObject *> &singletons, const std::function<const QVariant *(const QString &)> &find)
{
    // Twice: what the first round sets may make objects, or limits, that the second needs.
    for (int round = 0; round < 2; ++round) {
        everything(root, singletons, [&](QObject *o, const QString &at) {
            const QMetaObject *m = o->metaObject();
            const int own = ownFrom(o);
            for (int i = 0; i < m->propertyCount(); ++i) {
                const QMetaProperty p = m->property(i);
                if (!carries(p, own))
                    continue;
                const QVariant *x = find(at + '.' + QString::fromLatin1(p.name()));
                if (x && !same(p.read(o), *x) && !QQmlAnyBinding::ofProperty(o, QQmlPropertyIndex(p.propertyIndex())))
                    QQmlProperty(o, QString::fromLatin1(p.name())).write(*x);
            }
        });
    }
}

void State::restore(QObject *root, const QList<QObject *> &singletons, const Values &before, const Values &now,
                    const Values &begins)
{
    const Values changed = changes(before, now);
    if (changed.isEmpty())
        return;
    write(root, singletons, [&](const QString &k) -> const QVariant * {
        const auto c = changed.constFind(k);
        if (c == changed.cend())
            return nullptr;
        const auto b = begins.constFind(k);
        return b == begins.cend() || same(*b, before.value(k)) ? &*c : nullptr;
    });
}

int State::stacked(QObject *root)
{
    int n = 0;
    walk(root, {}, [&](QObject *o, const QString &) {
        if (o->inherits("QQuickStackView"))
            n += o->property("depth").toInt();
    });
    return n;
}

QJsonObject State::toJson(const Values &v)
{
    QJsonObject o;
    for (auto it = v.cbegin(); it != v.cend(); ++it) {
        const QVariant x = it->metaType() == QMetaType::fromType<QJSValue>() ? it->value<QJSValue>().toVariant() : *it;
        const QJsonValue j = QJsonValue::fromVariant(x.typeId() == QMetaType::QColor ? QVariant(x.value<QColor>().name(QColor::HexArgb)) : x);
        if (!j.isNull() && !j.isUndefined())
            o.insert(it.key(), j);
    }
    return o;
}

void State::restore(QObject *root, const QList<QObject *> &singletons, const QJsonObject &saved)
{
    if (saved.isEmpty())
        return;
    Values v;
    for (auto it = saved.begin(); it != saved.end(); ++it)
        v.insert(it.key(), it.value().toVariant());
    write(root, singletons, [&](const QString &k) -> const QVariant * {
        const auto c = v.constFind(k);
        return c == v.cend() ? nullptr : &*c;
    });
}
