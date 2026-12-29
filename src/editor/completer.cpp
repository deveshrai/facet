// SPDX-License-Identifier: GPL-3.0-or-later
#include "completer.h"

#include <QColor>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

using namespace Qt::StringLiterals;

const QtTypes &QtTypes::get()
{
    static const QtTypes all = [] {
        QtTypes r;
        QFile f(u":/qt/qml/Facet/src/editor/types.json"_s);
        if (!f.open(QIODevice::ReadOnly))
            return r;
        const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        const QJsonObject classes = o["classes"_L1].toObject(), modules = o["modules"_L1].toObject();
        const auto lists = [](const QJsonValue &v) {
            QMap<QString, QStringList> m;
            const QJsonObject o = v.toObject();
            for (auto i = o.begin(); i != o.end(); ++i)
                m[i.key()] = i.value().toVariant().toStringList();
            return m;
        };
        const auto strings = [](const QJsonValue &v, auto *m) {
            const QJsonObject o = v.toObject();
            for (auto i = o.begin(); i != o.end(); ++i)
                m->insert(i.key(), i.value().toString());
        };
        for (auto i = classes.begin(); i != classes.end(); ++i) {
            const QJsonObject c = i.value().toObject();
            TypeInfo &t = r.types[i.key()];
            t.base = c["base"_L1].toString();
            t.more = c["more"_L1].toString();
            t.attached = c["attached"_L1].toString();
            strings(c["p"_L1], &t.properties);
            strings(c["a"_L1], &t.flags);
            t.signals_ = lists(c["s"_L1]);
            t.methods = lists(c["m"_L1]);
            t.enums = lists(c["e"_L1]);
            t.singleton = c.contains("one"_L1);
            t.creatable = !c.contains("no"_L1);
        }
        for (auto i = modules.begin(); i != modules.end(); ++i) {
            const QJsonObject m = i.value().toObject();
            ModuleInfo &n = r.modules[i.key()];
            strings(m["t"_L1], &n.types);
            n.with = m["with"_L1].toVariant().toStringList();
            n.hidden = m.contains("hidden"_L1);
        }
        return r;
    }();
    return all;
}

Completer::Completer(const QString &text, const QStringList &components, Component component, const QHash<QString, TypeInfo> &own)
    : m_scan(text), m_components(components), m_own(own.keys())
{
    m_modules = imported();
    m_own.sort();
    for (auto i = own.cbegin(); i != own.cend(); ++i)
        m_types['@'_L1 + i.key()] = i.value();
    // The components of the folder that this file names.
    QSet<QString> used;
    for (const Scan::Block &b : std::as_const(m_scan.blocks))
        used << b.name;
    for (const Scan::Token &t : std::as_const(m_scan.tokens))
        if (t.kind == Scan::Token::Word)
            used << text.sliced(t.from, t.to - t.from);
    for (const QString &c : components)
        if (used.contains(c) && component)
            if (const QString t = component(c); !t.isNull())
                addText(c, t);
    for (int i = 1; i < m_scan.blocks.size(); ++i) {
        const Scan::Block &b = m_scan.blocks[i];
        if (b.kind != Scan::Block::Object)
            continue;
        TypeInfo t = b.own;
        t.base = typeNamed(b.name);
        m_types['#'_L1 + QString::number(i)] = t;
        if (!b.component.isEmpty())
            m_types['@'_L1 + b.component] = t;
        if (!b.id.isEmpty())
            m_ids[b.id] = '#'_L1 + QString::number(i);
    }
    // An inline component may be used above the place where it's written.
    for (int i = 1; i < m_scan.blocks.size(); ++i)
        if (const auto t = m_types.find('#'_L1 + QString::number(i)); t != m_types.end() && t->base.isEmpty())
            t->base = typeNamed(m_scan.blocks[i].name);
}

QString Completer::addText(const QString &name, const QString &text)
{
    const Completer other(text, {}, {});
    const int root = other.m_scan.root();
    if (root < 0)
        return {};
    TypeInfo t = other.m_types.value('#'_L1 + QString::number(root));
    for (QString &p : t.properties) // an alias means something only in there
        if (p.startsWith('='_L1))
            p = other.typeOfPath(p.sliced(1).remove('!'_L1).split('.'_L1), root);
    if (t.base.startsWith('@'_L1) || t.base.startsWith('#'_L1))
        t.base = u"QQuickItem"_s;
    m_types['@'_L1 + name] = t;
    return '@'_L1 + name;
}

const TypeInfo *Completer::info(const QString &type) const
{
    if (const auto i = m_types.constFind(type); i != m_types.cend())
        return &*i;
    const auto &all = QtTypes::get().types;
    const auto i = all.constFind(type);
    return i == all.cend() ? nullptr : &*i;
}

void Completer::each(const QString &type, const Visit &visit) const
{
    QStringList todo{type};
    QSet<QString> seen;
    for (int distance = 0; !todo.isEmpty() && distance < 40; ++distance) {
        const QString t = todo.takeFirst();
        const TypeInfo *i = info(t);
        if (!i || seen.contains(t))
            continue;
        seen << t;
        if (!visit(*i, t, distance))
            return;
        if (!i->more.isEmpty())
            todo << i->more;
        todo << i->base;
    }
}

QStringList Completer::imported() const
{
    QStringList r{u"QML"_s};
    for (const Scan::Import &i : m_scan.imports)
        if (i.as.isEmpty())
            r << i.module;
    const auto &modules = QtTypes::get().modules;
    for (qsizetype i = 0; i < r.size(); ++i)
        for (const QString &w : modules.value(r[i]).with)
            if (!r.contains(w))
                r << w;
    return r;
}

QString Completer::typeNamed(const QString &name) const
{
    const auto &modules = QtTypes::get().modules;
    if (const qsizetype dot = name.lastIndexOf('.'_L1); dot > 0) {
        for (const Scan::Import &i : m_scan.imports)
            if (i.as == QStringView(name).first(dot))
                return modules.value(i.module).types.value(name.sliced(dot + 1));
        return {};
    }
    if (m_types.contains('@'_L1 + name))
        return '@'_L1 + name;
    for (const QString &m : m_modules)
        if (const QString t = modules.value(m).types.value(name); !t.isEmpty())
            return t;
    return {};
}

QString Completer::nameOf(const QString &type) const
{
    const auto &modules = QtTypes::get().modules;
    QString other;
    for (const QString &m : m_modules) {
        const auto module = modules.constFind(m);
        if (module == modules.cend())
            continue;
        for (auto i = module->types.begin(); i != module->types.end(); ++i) {
            if (i.value() == type)
                return i.key();
            // The controls: a type written in QML with the C++ one below it
            if (const TypeInfo *t = info(i.value()); t && t->base == type && i.value().contains('/'_L1) && (other.isEmpty() || i.key().size() < other.size()))
                other = i.key();
        }
    }
    return other;
}

QString Completer::typeOfBlock(int block) const
{
    const Scan::Block &b = m_scan.blocks[block];
    if (b.kind == Scan::Block::Object)
        return '#'_L1 + QString::number(block);
    if (b.kind == Scan::Block::Group) {
        QString t = typeOfBlock(b.parent);
        const QStringList path = b.name.split('.'_L1);
        for (const QString &p : path)
            t = p[0].isUpper() ? info(typeNamed(p)) ? info(typeNamed(p))->attached : QString() : typeOfProperty(t, p);
        return t;
    }
    return {};
}

static QString plainType(QString t)
{
    if (t.endsWith('!'_L1))
        t.chop(1);
    return t;
}

QString Completer::typeOfProperty(const QString &type, const QString &property) const
{
    QString found;
    each(type, [&](const TypeInfo &t, const QString &, int) {
        found = t.properties.value(property);
        return found.isEmpty();
    });
    found = plainType(found);
    if (found.startsWith('='_L1)) { // an alias
        const int root = m_scan.root();
        const QStringList path = found.sliced(1).split('.'_L1);
        return root < 0 || path.first() == property ? QString() : typeOfPath(path, root);
    }
    // A name as QML has it, or the C++ one.
    if (!found.isEmpty() && !info(found))
        if (const QString t = typeNamed(found); !t.isEmpty())
            return t;
    return found;
}

QString Completer::typeOfWord(const QString &word, int block) const
{
    const int object = m_scan.objectOf(block);
    if (m_ids.contains(word))
        return m_ids[word];
    if (word == "this"_L1 && object >= 0)
        return typeOfBlock(object);
    if (word == "parent"_L1) {
        for (int b = object < 0 ? -1 : m_scan.objectOf(m_scan.blocks[object].parent); b >= 0; b = m_scan.objectOf(m_scan.blocks[b].parent)) {
            bool item = false;
            each(typeOfBlock(b), [&](const TypeInfo &, const QString &n, int) { item = n == "QQuickItem"_L1; return !item; });
            if (item)
                return typeOfBlock(b);
        }
        return u"QQuickItem"_s;
    }
    if (word[0].isUpper()) {
        const QString t = typeNamed(word);
        const TypeInfo *i = info(t);
        return i && i->singleton ? t : QString();
    }
    for (const int b : {object, m_scan.root()})
        if (b >= 0)
            if (const QString t = typeOfProperty(typeOfBlock(b), word); !t.isEmpty())
                return t;
    return {};
}

QString Completer::typeOfPath(const QStringList &path, int block) const
{
    QString t = typeOfWord(path.first(), block);
    for (qsizetype i = 1; i < path.size() && !t.isEmpty(); ++i)
        t = typeOfProperty(t, path[i]);
    return t;
}

void Completer::offer(Offer::Kind kind, const QString &name, const QString &detail, const QString &insert, int rank, const QString &import)
{
    m_offers << Offer{name, detail, kind, insert, import, rank};
}

static QString shown(QString type)
{
    type = plainType(type);
    if (type.startsWith('='_L1))
        return u"alias"_s;
    if (type.startsWith('@'_L1))
        return type.sliced(1);
    static const QHash<QString, QString> names{{u"QQuickItem"_s, u"Item"_s}, {u"QQuickAnchorLine"_s, u"anchor line"_s}, {u"QObject"_s, u"object"_s},
                                               {u"QJSValue"_s, u"var"_s}, {u"QQuickTransition"_s, u"Transition"_s}, {u"list<QQuickItem>"_s, u"items"_s}};
    if (const auto n = names.constFind(type); n != names.cend())
        return *n;
    if (type.contains("::"_L1))
        type = type.sliced(type.lastIndexOf("::"_L1) + 2);
    for (const auto &prefix : {"QQuick"_L1, "QQml"_L1, "Q"_L1})
        if (type.startsWith(prefix) && type.size() > prefix.size() && type[prefix.size()].isUpper())
            return type.sliced(prefix.size());
    return type;
}

// The ones written most, before the hundred others.
static int popularity(const QString &name)
{
    static const QStringList most{u"id"_s, u"width"_s, u"height"_s, u"anchors"_s, u"text"_s, u"color"_s, u"font"_s, u"onClicked"_s, u"spacing"_s, u"model"_s,
        u"delegate"_s, u"visible"_s, u"source"_s, u"radius"_s, u"title"_s, u"x"_s, u"y"_s, u"opacity"_s, u"enabled"_s, u"checked"_s, u"value"_s, u"from"_s, u"to"_s,
        u"padding"_s, u"placeholderText"_s, u"currentIndex"_s, u"implicitWidth"_s, u"implicitHeight"_s, u"onTapped"_s, u"onTriggered"_s, u"Layout"_s,
        u"fill"_s, u"centerIn"_s, u"margins"_s, u"pixelSize"_s, u"bold"_s, u"fillWidth"_s, u"fillHeight"_s, u"preferredWidth"_s, u"preferredHeight"_s, u"alignment"_s,
        u"Text"_s, u"Rectangle"_s, u"Item"_s, u"Button"_s, u"Column"_s, u"Row"_s, u"Image"_s, u"ListView"_s, u"ColumnLayout"_s, u"RowLayout"_s, u"Label"_s,
        u"parent"_s, u"clip"_s, u"z"_s, u"scale"_s, u"rotation"_s, u"duration"_s, u"running"_s, u"interval"_s, u"property"_s, u"function"_s};
    const qsizetype i = most.indexOf(name);
    return i < 0 ? 100 : int(i);
}

// Of a list, the type of what is in it
static QString element(const QString &type)
{
    return type.startsWith("list<"_L1) ? type.sliced(5, type.size() - 6) : type;
}

void Completer::members(const QString &type, bool forSetting, int block)
{
    const QStringList set = block >= 0 ? m_scan.blocks[block].set : QStringList();
    const bool colon = m_after.startsWith(':'_L1);
    QSet<QString> seen;
    each(type, [&](const TypeInfo &t, const QString &in, int distance) {
        const bool own = in.startsWith('#'_L1) || in.startsWith('@'_L1); // declared in the project, so more likely meant
        for (auto p = t.properties.begin(); p != t.properties.end(); ++p) {
            const QString plain = plainType(p.value());
            const TypeInfo *inner = info(plain);
            const bool group = inner && (p.value().endsWith('!'_L1) || QStringList{u"font"_s, u"QQuickIcon"_s, u"QEasingCurve"_s}.contains(plain))
                && !plain.startsWith("list"_L1) && plain != "string"_L1;
            if ((p.value().endsWith('!'_L1) && !group) || seen.contains(p.key()) || set.contains(p.key()))
                continue;
            // A group that can't be set, and has nothing in it to set either
            if (group && (plain == "QQuickAnchorLine"_L1 || plain == "QQuickItem"_L1 || plain == "QObject"_L1 || plain == "rect"_L1 || plain == "size"_L1 || plain == "point"_L1))
                continue;
            seen << p.key();
            const int rank = own ? -5 : 30 * distance + popularity(p.key());
            if (group)
                offer(Offer::Property, p.key(), shown(plain), p.key() + '.'_L1, rank);
            else if (plain.startsWith("list<"_L1) && !colon)
                offer(Offer::Property, p.key(), shown(plain), p.key() + u": [\n    |\n]"_s, rank);
            else
                offer(Offer::Property, p.key(), shown(plain), p.key() + (colon ? ""_L1 : ": "_L1), rank);
            if (forSetting && !plain.startsWith('='_L1)) {
                const QString on = "on"_L1 + p.key()[0].toUpper() + p.key().sliced(1) + "Changed"_L1;
                if (!seen.contains(on) && !set.contains(on)) {
                    seen << on;
                    offer(Offer::Handler, on, {}, on + (colon ? ""_L1 : ": "_L1), rank + 200);
                }
            }
        }
        for (auto s = t.signals_.begin(); s != t.signals_.end(); ++s) {
            const QString on = "on"_L1 + s.key()[0].toUpper() + s.key().sliced(1);
            if (seen.contains(on) || set.contains(on))
                continue;
            seen << on;
            const bool changed = s.key().endsWith("Changed"_L1);
            QStringList a = s.value();
            a.removeAll(QString());
            const QString insert = colon ? on : a.isEmpty() || changed ? on + ": "_L1 : on + ": ("_L1 + a.join(", "_L1) + ") => |"_L1;
            offer(Offer::Handler, on, changed ? QString() : a.join(", "_L1), insert, own && !changed ? -4 : 30 * distance + popularity(on) + (changed ? 200 : 15));
        }
        return true;
    });
}

void Completer::script(const QString &type)
{
    QSet<QString> seen;
    each(type, [&](const TypeInfo &t, const QString &in, int distance) {
        const bool own = in.startsWith('#'_L1) || in.startsWith('@'_L1);
        const auto add = [&](Offer::Kind kind, const QString &n, const QString &detail, const QString &insert, int more) {
            if (!seen.contains(n))
                offer(kind, n, detail, insert, own ? -5 : 30 * distance + popularity(n) + more);
            seen << n;
        };
        for (auto p = t.properties.begin(); p != t.properties.end(); ++p)
            add(Offer::Property, p.key(), shown(p.value()), p.key(), 0);
        for (const auto *all : {&t.methods, &t.signals_})
            for (auto m = all->begin(); m != all->end(); ++m)
                if (!m.key().endsWith("Changed"_L1) && !m.key()[0].isUpper())
                    add(Offer::Method, m.key(), '('_L1 + m.value().join(", "_L1) + ')'_L1, m.key() + (m_after.startsWith('('_L1) ? ""_L1 : m.value().isEmpty() ? "()"_L1 : "(|)"_L1), 30);
        return true;
    });
    // What JavaScript has for texts and lists
    const auto js = [this](const char *names) {
        for (const QString &n : QString::fromLatin1(names).split(' '_L1)) {
            const bool call = n.endsWith('('_L1);
            const QString name = call ? n.chopped(1) : n;
            offer(call ? Offer::Method : Offer::Property, name, {}, call && !m_after.startsWith('('_L1) ? name + "(|)"_L1 : name, 60);
        }
    };
    if (type == "string"_L1 || type == "url"_L1)
        js("length arg( charAt( endsWith( includes( indexOf( padEnd( padStart( repeat( replace( replaceAll( slice( split( startsWith( substring( toLowerCase( toUpperCase( trim(");
    else if (type.startsWith("list<"_L1) || type == "var"_L1)
        js("length concat( every( filter( find( findIndex( forEach( includes( indexOf( join( map( pop( push( reduce( reverse( slice( some( sort( splice(");
    else if (type == "real"_L1 || type == "int"_L1)
        js("toFixed( toLocaleString( toString(");
    else if (type == "date"_L1)
        js("getDate( getDay( getFullYear( getHours( getMinutes( getMonth( getSeconds( getTime( toLocaleDateString( toLocaleTimeString( toLocaleString(");
}

// The values of an enum, if the type is one.
bool Completer::enums(const QString &type, int block, bool all)
{
    QString in, name = type;
    if (const qsizetype i = type.lastIndexOf("::"_L1); i > 0) {
        in = type.first(i);
        name = type.sliced(i + 2);
    } else if (block >= 0) {
        in = typeOfBlock(block);
    }
    QString found;
    QStringList values, chain;
    each(in, [&](const TypeInfo &t, const QString &n, int) {
        chain << n;
        const QString e = t.enums.contains(name) ? name : t.flags.value(name);
        if (e.isEmpty())
            return true;
        found = n;
        values = t.enums.value(e);
        return false;
    });
    if (values.isEmpty())
        return false;
    // Text.AlignHCenter in a Text and in a Label: the nearest name to where it's declared
    QString prefix = found == "Qt"_L1 ? found : nameOf(found);
    for (qsizetype i = chain.size() - 1; prefix.isEmpty() && i >= 0; --i)
        if (!chain[i].startsWith('#'_L1))
            prefix = nameOf(chain[i]);
    if (prefix.isEmpty())
        return false;
    int rank = 0;
    for (const QString &v : std::as_const(values))
        if (all || v[0].isUpper())
            offer(Offer::Value, prefix + '.'_L1 + v, {}, prefix + '.'_L1 + v, rank++);
    return true;
}

void Completer::values(const QString &type, const QString &property, int block)
{
    const QString last = property.sliced(property.lastIndexOf('.'_L1) + 1);
    if (type == "bool"_L1) {
        offer(Offer::Value, u"true"_s, {}, u"true"_s, -20);
        offer(Offer::Value, u"false"_s, {}, u"false"_s, -19);
    } else if (type == "color"_L1) {
        for (const QString &c : QColor::colorNames())
            offer(Offer::Color, c, {}, '"'_L1 + c + '"'_L1, 20);
    } else if (type == "QQuickAnchorLine"_L1) {
        const bool across = last == "left"_L1 || last == "right"_L1 || last == "horizontalCenter"_L1;
        QStringList lines = across ? QStringList{u"left"_s, u"horizontalCenter"_s, u"right"_s} : QStringList{u"top"_s, u"verticalCenter"_s, u"bottom"_s, u"baseline"_s};
        lines.removeOne(last);
        lines.prepend(last);
        for (const QString &l : std::as_const(lines))
            offer(Offer::Value, "parent."_L1 + l, {}, "parent."_L1 + l, -20 + int(lines.indexOf(l)));
        const int here = m_scan.objectOf(block);
        for (auto i = m_ids.begin(); i != m_ids.end(); ++i) {
            const int other = i.value().sliced(1).toInt();
            if (other != here && here >= 0 && m_scan.blocks[other].parent == m_scan.blocks[here].parent) // only siblings will do
                for (const QString &l : std::as_const(lines))
                    offer(Offer::Value, i.key() + '.'_L1 + l, {}, i.key() + '.'_L1 + l, -10 + int(lines.indexOf(l)));
        }
    } else if (type == "QQuickItem"_L1) {
        offer(Offer::Value, u"parent"_s, {}, u"parent"_s, -20);
        const int here = m_scan.objectOf(block);
        for (auto i = m_ids.begin(); i != m_ids.end(); ++i)
            if (const int other = i.value().sliced(1).toInt(); other != here && here >= 0 && m_scan.blocks[other].parent == m_scan.blocks[here].parent)
                offer(Offer::Value, i.key(), {}, i.key(), -10);
    } else if (last == "weight"_L1 && type == "int"_L1) {
        enums(u"QQuickFontEnums::FontWeight"_s, block, true);
    } else {
        enums(type, block, true);
    }
}

void Completer::types(bool asObject, bool inValue)
{
    const bool bare = m_after.startsWith('{'_L1) || m_after.startsWith('.'_L1);
    const QString body = bare ? QString() : u" {\n    |\n}"_s;
    const auto &all = QtTypes::get();
    QSet<QString> seen;
    const auto add = [&](const QString &name, const QString &type, const QString &from, const QString &import, int rank) {
        if (seen.contains(name) || !name[0].isUpper())
            return;
        seen << name;
        const TypeInfo *t = info(type);
        // What the property takes: State for states
        if (!m_expected.isEmpty() && m_expected != "QObject"_L1 && m_expected != "QQuickItem"_L1)
            each(type, [&](const TypeInfo &, const QString &n, int) {
                rank -= n == m_expected ? 200 : 0;
                return n != m_expected;
            });
        const bool only = t && (!t->creatable || t->singleton); // Layout, Keys: only for what is attached or in them
        if (asObject && t && only && t->attached.isEmpty())
            return;
        if (asObject && !only)
            offer(Offer::Type, name, from, name + body, rank + popularity(name), import);
        else if (!inValue || only || (t && !t->enums.isEmpty()))
            offer(Offer::Type, name, from, bare ? name : name + '.'_L1, rank + popularity(name) + (asObject ? 0 : 60), import);
    };
    for (const Scan::Block &b : std::as_const(m_scan.blocks))
        if (!b.component.isEmpty())
            add(b.component, '@'_L1 + b.component, u"in this file"_s, {}, -20);
    for (const QString &c : m_components)
        add(c, '@'_L1 + c, u"in this folder"_s, {}, -20);
    for (const QString &c : std::as_const(m_own))
        add(c, '@'_L1 + c, u"C++"_s, {}, -20);
    for (const QString &m : m_modules)
        if (const auto i = all.modules.constFind(m); i != all.modules.cend())
            for (auto t = i->types.begin(); t != i->types.end(); ++t)
                add(t.key(), t.value(), m == "QML"_L1 ? QString() : m, {}, 90);
    for (const Scan::Import &i : std::as_const(m_scan.imports))
        if (!i.as.isEmpty())
            for (const auto &[name, type] : all.modules.value(i.module).types.asKeyValueRange())
                if (const TypeInfo *t = info(type); t && t->creatable && name[0].isUpper())
                    offer(Offer::Type, i.as + '.'_L1 + name, i.module, i.as + '.'_L1 + name + (asObject ? body : QString()), 180);
    // What another import would bring. It's added with it.
    for (const QString &m : {u"QtQuick"_s, u"QtQuick.Controls"_s, u"QtQuick.Layouts"_s, u"QtQuick.Shapes"_s, u"QtQuick.Effects"_s, u"QtQuick.Dialogs"_s,
                             u"QtCore"_s, u"QtMultimedia"_s, u"QtQuick.Particles"_s})
        if (!m_modules.contains(m) && !(m == "QtQuick.Controls"_L1 && std::any_of(m_modules.cbegin(), m_modules.cend(), [](const QString &i) { return i.startsWith("QtQuick.Controls."_L1); })))
            for (const auto &[name, type] : all.modules.value(m).types.asKeyValueRange())
                add(name, type, "import "_L1 + m, m, 210);
}

void Completer::names(int block, int position)
{
    for (auto i = m_ids.begin(); i != m_ids.end(); ++i)
        offer(Offer::Id, i.key(), m_scan.blocks[i.value().sliced(1).toInt()].name, i.key(), 0);
    // What the functions around it have declared: arguments and variables
    QSet<QString> seen;
    for (int b = block; b > 0; b = m_scan.blocks[b].parent) {
        const Scan::Block &s = m_scan.blocks[b];
        if (s.kind != Scan::Block::Script)
            continue;
        const auto local = [&](int token) {
            const QString n = m_scan.word(token).toString();
            if (!seen.contains(n))
                offer(Offer::Id, n, {}, n, -5);
            seen << n;
        };
        const int last = s.end < 0 ? int(m_scan.tokens.size()) : s.end;
        for (int i = s.token + 1; i + 1 < last && m_scan.tokens[i].to < position; ++i)
            if (const QStringView w = m_scan.word(i); (w == "let"_L1 || w == "const"_L1 || w == "var"_L1) && m_scan.tokens[i + 1].kind == Scan::Token::Word)
                local(i + 1);
        int i = s.token - 1; // f(a, b) {   (a, b) => {   a => {
        if (i > 1 && m_scan.word(i) == ">"_L1 && m_scan.word(i - 1) == "="_L1)
            i -= 2;
        if (i >= 0 && m_scan.tokens[i].kind == Scan::Token::Word && i != s.token - 1)
            local(i);
        else if (i >= 0 && m_scan.word(i) == ")"_L1)
            for (--i; i >= 0 && m_scan.word(i) != "("_L1; --i)
                if (m_scan.tokens[i].kind == Scan::Token::Word && (m_scan.word(i - 1) == "("_L1 || m_scan.word(i - 1) == ","_L1))
                    local(i);
    }
    const int object = m_scan.objectOf(block);
    offer(Offer::Id, u"parent"_s, {}, u"parent"_s, 2);
    QList<int> objects{object};
    if (m_scan.root() != object)
        objects << m_scan.root();
    int more = 5;
    for (const int o : std::as_const(objects)) {
        if (o < 0)
            continue;
        const qsizetype before = m_offers.size();
        script(typeOfBlock(o));
        for (qsizetype i = before; i < m_offers.size(); ++i)
            m_offers[i].rank += m_offers[i].rank < 0 ? 0 : more;
        more += 60;
    }
    for (const QString &w : u"let const if else for while do return switch case break continue new typeof function true false null undefined"_s.split(' '_L1))
        offer(Offer::Word, w, {}, w, 110);
    for (const QString &w : u"qsTr parseInt parseFloat String Number isNaN"_s.split(' '_L1))
        offer(Offer::Method, w, {}, w + (m_after.startsWith('('_L1) ? ""_L1 : "(|)"_L1), 130);
    for (const QString &w : u"Qt Math console JSON Date Array Object"_s.split(' '_L1))
        offer(Offer::Word, w, {}, w, 130);
}

// How well a name fits what has been written: 0 best, -1 not at all.
static int fits(const QString &name, const QString &written)
{
    if (name.startsWith(written))
        return 0;
    if (name.startsWith(written, Qt::CaseInsensitive)) // recta may be Rectangle, but wi rather is width
        return written[0].isLower() && name[0].isUpper() ? 250 : 60;
    if (written.size() < 2)
        return -1;
    // The part after a dot, as in Text.AlignRight, or a word in it, as in horizontalAlignment
    for (qsizetype i = 1; i < name.size(); ++i)
        if ((name[i - 1] == '.'_L1 || (name[i].isUpper() && !name[i - 1].isUpper())) && QStringView(name).sliced(i).startsWith(written, Qt::CaseInsensitive))
            return name[i - 1] == '.'_L1 ? 60 : 900;
    // cL for ColumnLayout
    qsizetype k = 0;
    for (qsizetype i = 0; i < name.size() && k < written.size(); ++i)
        if ((i == 0 || name[i].isUpper()) && name[i].toUpper() == written[k].toUpper())
            ++k;
    return k == written.size() && written.size() >= 2 ? 600 : -1;
}

Completer::Result Completer::at(int position, bool asked)
{
    Result r;
    m_offers.clear();
    m_expected.clear();
    const QString &text = m_scan.text;
    int from = position;
    while (from > 0 && (text[from - 1].isLetterOrNumber() || text[from - 1] == '_'_L1))
        --from;
    r.from = from;
    const QString written = text.sliced(from, position - from);
    if (m_scan.quiet(position) || (!written.isEmpty() && written[0].isDigit()))
        return r;
    qsizetype line = text.indexOf('\n'_L1, position);
    m_after = text.sliced(position, (line < 0 ? text.size() : line) - position).trimmed();
    if (!m_after.isEmpty() && (m_after[0].isLetterOrNumber() || m_after[0] == '_'_L1) && !asked && position < text.size() && !text[position].isSpace())
        return r; // in the middle of a word

    // The tokens before the one being written
    const int before = m_scan.tokenBefore(from);
    if (const int t = before + 1; t < m_scan.tokens.size() && m_scan.tokens[t].kind == Scan::Token::String && m_scan.tokens[t].from < position && m_scan.tokens[t].to >= position) {
        const Scan::Token &s = m_scan.tokens[t];
        const bool closed = s.to - s.from > 1 && text[s.to - 1] == text[s.from];
        if (closed && s.to <= position)
            return r;
        // Text: only a color's name can be offered
        const int block = m_scan.blockAt(position), begin = m_scan.statement(t, block);
        if (t - begin < 2 || s.from + 1 != from || m_scan.word(t - 1) != ":"_L1)
            return r;
        QString type = typeOfBlock(block);
        for (int i = begin; i < t - 1; i += 2)
            type = typeOfProperty(type, m_scan.word(i).toString());
        if (type != "color"_L1 && m_scan.word(begin) != "property"_L1)
            return r;
        if (type == "color"_L1 || (begin + 1 < t && m_scan.word(begin + 1) == "color"_L1))
            for (const QString &c : QColor::colorNames())
                offer(Offer::Color, c, {}, c, 0);
    } else {
        const int block = m_scan.blockAt(from);
        const Scan::Block &b = m_scan.blocks[block];
        const auto word = [&](int i) { return i >= 0 && i < m_scan.tokens.size() ? m_scan.word(i) : QStringView(); };

        // The words with dots between them that lead here: page.header.
        QStringList path;
        int first = before;
        if (word(before) == "."_L1) {
            int i = before;
            bool good = true;
            while (word(i) == "."_L1) {
                --i;
                if (i < 0 || m_scan.tokens[i].kind != Scan::Token::Word) {
                    good = false; // f(x). or "text". : no telling what that is, except for texts
                    break;
                }
                path.prepend(word(i).toString());
                --i;
            }
            first = i;
            if (!good) {
                if (i >= 0 && m_scan.tokens[i].kind == Scan::Token::String)
                    script(u"string"_s);
                path = {QString()};
            }
        }
        const bool declares = b.kind == Scan::Block::Object || b.kind == Scan::Block::Group || b.kind == Scan::Block::File || b.kind == Scan::Block::List;
        // The statement up to here
        int begin = first + 1;
        const int open = b.token;
        const bool newLine = !path.isEmpty() ? m_scan.tokens[first + 1].newLine : m_scan.tokenBefore(from) < 0 || text.sliced(m_scan.tokens[before].to, from - m_scan.tokens[before].to).contains('\n'_L1);
        if (declares && first > open) {
            const QStringView w = word(first);
            const bool goesOn = !newLine || (m_scan.tokens[first].kind == Scan::Token::Sign && w.size() == 1 && u":,.+-*/%?&|=<>(!["_s.contains(w[0]));
            if (goesOn && w != ";"_L1 && w != "}"_L1)
                begin = m_scan.statement(first, block);
        }
        int colon = -1;
        for (int i = begin; declares && i <= first; ++i)
            if (word(i) == ":"_L1) {
                colon = i;
                break;
            }
        const bool fresh = begin > first; // nothing is before it in the statement

        if (b.kind == Scan::Block::File && word(begin) == "import"_L1) {
            const QString lead = path.isEmpty() ? QString() : path.join('.'_L1) + '.'_L1;
            if (before == begin || word(before) == "."_L1) {
                const auto &modules = QtTypes::get().modules;
                for (auto i = modules.begin(); i != modules.end(); ++i)
                    if (!i->hidden && i.key().startsWith(lead) && !m_modules.contains(i.key()))
                        offer(Offer::Module, i.key().sliced(lead.size()), {}, i.key().sliced(lead.size()), int(i.key().count('.'_L1)));
            }
        } else if (declares && colon < 0) {
            const int object = m_scan.objectOf(block);
            if (!path.isEmpty() && (fresh || begin == first + 1)) { // anchors.   Layout.
                if (path.first()[0].isUpper()) {
                    const TypeInfo *t = info(typeNamed(path.first()));
                    if (path.size() == 1 && t && !t->attached.isEmpty())
                        members(t->attached, true, -1);
                    for (const Scan::Import &i : std::as_const(m_scan.imports))
                        if (i.as == path.first())
                            for (const auto &[name, type] : QtTypes::get().modules.value(i.module).types.asKeyValueRange())
                                offer(Offer::Type, name, i.module, name + u" {\n    |\n}"_s, popularity(name));
                } else {
                    QString t = typeOfBlock(block);
                    for (const QString &p : std::as_const(path))
                        t = typeOfProperty(t, p);
                    members(t, false, -1);
                    const QString lead = path.join('.'_L1) + '.'_L1;
                    const QStringList set = b.set;
                    m_offers.removeIf([&](const Offer &o) { return set.contains(lead + o.name) || o.name == "objectName"_L1; });
                }
            } else if (fresh) {
                if (b.kind == Scan::Block::Object) {
                    members(typeOfBlock(block), true, block);
                    if (!b.set.contains("id"_L1))
                        offer(Offer::Word, u"id"_s, {}, u"id: "_s, 0);
                    for (const char *w : {"property", "readonly property", "required property", "signal", "function", "component"})
                        offer(Offer::Word, QString::fromLatin1(w), {}, QString::fromLatin1(w) + ' '_L1, 90);
                    types(true, false);
                } else if (b.kind == Scan::Block::Group) {
                    members(typeOfBlock(block), false, block);
                } else if (b.kind == Scan::Block::List || m_scan.root() < 0 || m_scan.tokens[m_scan.blocks[m_scan.root()].token].from > position) {
                    if (b.kind == Scan::Block::File && m_scan.root() < 0)
                        offer(Offer::Word, u"import"_s, {}, u"import "_s, 0);
                    if (b.kind == Scan::Block::File && m_scan.root() >= 0)
                        offer(Offer::Word, u"import"_s, {}, u"import "_s, 0);
                    else {
                        if (b.kind == Scan::Block::List)
                            m_expected = element(typeOfProperty(typeOfBlock(b.parent), b.property));
                        types(true, false);
                    }
                }
            } else if (word(first) == "on"_L1) { // NumberAnimation on x
                each(object < 0 ? QString() : typeOfBlock(object), [&](const TypeInfo &t, const QString &, int distance) {
                    for (auto p = t.properties.begin(); p != t.properties.end(); ++p)
                        if (!p.value().endsWith('!'_L1))
                            offer(Offer::Property, p.key(), shown(p.value()), p.key() + (m_after.startsWith('{'_L1) ? ""_L1 : " {\n    |\n}"_L1), distance * 30 + popularity(p.key()));
                    return true;
                });
            } else if (word(first) == "property"_L1) {
                for (const QString &t : u"int real string bool color var url date font point size rect list<string> alias"_s.split(' '_L1))
                    offer(Offer::Word, t, {}, t + ' '_L1, int(m_offers.size()));
                for (const QString &m : std::as_const(m_modules))
                    for (const auto &[name, type] : QtTypes::get().modules.value(m).types.asKeyValueRange())
                        if (name[0].isUpper())
                            offer(Offer::Type, name, m, name + ' '_L1, 140);
                for (const QString &c : m_components)
                    offer(Offer::Type, c, u"in this folder"_s, c + ' '_L1, 35);
            } else if (word(first) == "readonly"_L1 || word(first) == "required"_L1 || word(first) == "default"_L1) {
                offer(Offer::Word, u"property"_s, {}, u"property "_s, 0);
            }
        } else if (declares || b.kind == Scan::Block::Script || b.kind == Scan::Block::Paren) {
            // A value, or JavaScript
            QString type, property;
            int owner = block;
            if (colon >= 0) {
                int name = colon - 1;
                while (name - 2 >= begin && word(name - 1) == "."_L1)
                    name -= 2;
                for (int i = name; i < colon; ++i)
                    property += word(i);
                if (word(begin) == "id"_L1 || word(begin) == "component"_L1 || word(begin) == "signal"_L1 || word(begin) == "function"_L1) {
                    if (word(begin) == "component"_L1 && first == colon)
                        types(true, false);
                    else
                        return r;
                } else {
                    type = typeOfBlock(block);
                    for (const QString &p : property.split('.'_L1))
                        type = p.isEmpty() ? QString() : p[0].isUpper() ? (info(typeNamed(p)) ? info(typeNamed(p))->attached : QString()) : typeOfProperty(type, p);
                }
            }
            if (!path.isEmpty()) {
                if (path.first().isEmpty()) {
                    // done above
                } else if (path.size() == 1 && path.first()[0].isUpper() && !m_ids.contains(path.first())) {
                    const QString name = path.first();
                    const QString t = typeNamed(name);
                    if (name == "Qt"_L1) {
                        script(u"QtObject"_s);
                    } else if (name == "Math"_L1) {
                        for (const QString &n : u"abs acos asin atan atan2 ceil cos exp floor hypot log log10 log2 max min pow random round sign sin sqrt tan trunc"_s.split(' '_L1))
                            offer(Offer::Method, n, {}, n + (n == "random"_L1 ? "()"_L1 : "(|)"_L1), 0);
                        offer(Offer::Value, u"PI"_s, {}, u"PI"_s, 0);
                    } else if (name == "JSON"_L1) {
                        for (const QString &n : {u"parse"_s, u"stringify"_s})
                            offer(Offer::Method, n, {}, n + "(|)"_L1, 0);
                    }
                    QSet<QString> wanted; // the values this property takes come first
                    const qsizetype mark = m_offers.size();
                    values(type, property, owner);
                    for (const Offer &o : m_offers.sliced(mark))
                        if (o.name.startsWith(name + '.'_L1))
                            wanted << o.name.sliced(name.size() + 1);
                    m_offers.resize(mark);
                    if (const TypeInfo *i = info(t)) {
                        if (i->singleton)
                            script(t);
                        if (!i->attached.isEmpty())
                            script(i->attached);
                    }
                    QSet<QString> seen;
                    each(t.isEmpty() && name == "Qt"_L1 ? u"QtObject"_s : t, [&](const TypeInfo &i, const QString &, int distance) {
                        for (const QStringList &e : i.enums)
                            for (const QString &v : e)
                                if (!seen.contains(v)) {
                                    seen << v;
                                    offer(Offer::Value, v, {}, v, wanted.contains(v) ? -50 : 10 + distance);
                                }
                        return true;
                    });
                } else if (path.size() == 1 && path.first() == "console"_L1) {
                    for (const char *n : {"log", "warn", "error", "info", "debug", "time", "timeEnd", "trace"})
                        offer(Offer::Method, QString::fromLatin1(n), {}, QString::fromLatin1(n) + "(|)"_L1, int(m_offers.size()));
                } else {
                    script(typeOfPath(path, block));
                }
            } else {
                const QStringView w = word(before);
                const bool operand = before < 0 || before == colon || m_scan.tokens[before].kind == Scan::Token::Sign || newLine
                    || QStringList{u"return"_s, u"case"_s, u"new"_s, u"typeof"_s, u"in"_s, u"of"_s, u"else"_s}.contains(w);
                if (!operand || (!w.isEmpty() && (w == "let"_L1 || w == "const"_L1 || w == "var"_L1 || w == "function"_L1)))
                    return r;
                if (colon >= 0 && before == colon) {
                    values(type, property, owner);
                    if (written.isEmpty() && !asked) { // right after the colon: only if there's a choice of few
                        if (m_offers.size() > 40)
                            m_offers.clear();
                        r.sure = false;
                    } else {
                        const bool object = info(type) && !QStringList{u"string"_s, u"font"_s, u"color"_s, u"url"_s, u"date"_s}.contains(type);
                        m_expected = element(type);
                        if (object || type == "Component"_L1 || type == "var"_L1 || type.isEmpty())
                            types(true, false);
                    }
                } else if (colon >= 0) { // color: on ? "red" : …
                    values(type, property, owner);
                    if (type == "color"_L1)
                        m_offers.removeIf([](const Offer &o) { return o.kind != Offer::Color; });
                }
                if (!written.isEmpty() || asked) {
                    names(block, position);
                    types(false, true);
                }
            }
        }
    }

    // Those that fit, each once, the best first
    QHash<QString, qsizetype> at;
    for (Offer &o : m_offers) {
        const int f = written.isEmpty() ? 0 : fits(o.name, written);
        if (f < 0)
            continue;
        o.rank += f;
        if (const auto i = at.constFind(o.name); i != at.cend()) {
            if (r.offers[*i].rank > o.rank)
                r.offers[*i] = o;
            continue;
        }
        at[o.name] = r.offers.size();
        r.offers << o;
    }
    std::stable_sort(r.offers.begin(), r.offers.end(), [](const Offer &a, const Offer &b) { return a.rank != b.rank ? a.rank < b.rank : a.name.compare(b.name, Qt::CaseInsensitive) < 0; });
    if (r.offers.size() > 100)
        r.offers.resize(100);
    // Nothing left to complete
    if (r.offers.size() == 1 && r.offers.first().insert == written)
        r.offers.clear();
    return r;
}
