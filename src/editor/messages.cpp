// SPDX-License-Identifier: GPL-3.0-or-later
#include "messages.h"

#include <QClipboard>
#include <QGuiApplication>

using namespace Qt::StringLiterals;

QVariant Messages::data(const QModelIndex &i, int role) const
{
    if (!checkIndex(i, CheckIndexOption::IndexIsValid))
        return {};
    const Message &m = m_all[i.row()];
    switch (role) {
    case Text: return m.text;
    case Place: return m.line > 0 ? name(m) + ':' + QString::number(m.line) : name(m);
    case Times: return m.times;
    case Wrong: return m.wrong;
    case InFile: return inFile(m);
    }
    return {};
}

QHash<int, QByteArray> Messages::roleNames() const
{
    return {{Text, "text"}, {Place, "place"}, {Times, "times"}, {Wrong, "wrong"}, {InFile, "inFile"}};
}

QString Messages::name(const Message &m) { return m.file.section('/'_L1, -1); }

QString Messages::troubleName() const { return name(m_trouble); }

void Messages::add(const QList<Message> &some)
{
    for (const Message &m : some) {
        if (const qsizetype i = Message::find(m_all, m); i >= 0) {
            m_all[i].times += m.times;
            emit dataChanged(index(int(i)), index(int(i)), {Times});
            continue;
        }
        if (m_all.size() >= most) {
            beginRemoveRows({}, m_built, m_built);
            m_all.removeAt(m_built);
            endRemoveRows();
        }
        beginInsertRows({}, int(m_all.size()), int(m_all.size()));
        m_all << m;
        endInsertRows();
        if (m.wrong && inFile(m))
            m_trouble = m;
    }
    emit changed();
}

void Messages::setBuilt(const QList<Message> &some)
{
    const QList<Message> now = some.mid(0, 100);
    if (now.isEmpty() && m_built == 0)
        return;
    beginResetModel();
    m_all = now + m_all.sliced(m_built);
    m_built = int(now.size());
    endResetModel();
    emit changed();
}

void Messages::begin()
{
    if (m_all.size() == m_built)
        return;
    beginResetModel();
    m_all.resize(m_built);
    m_trouble = {};
    endResetModel();
    emit changed();
}

void Messages::clear()
{
    if (m_all.isEmpty())
        return;
    beginResetModel();
    m_all.clear();
    m_built = 0;
    m_trouble = {};
    endResetModel();
    emit changed();
}

void Messages::copy() const
{
    QString t;
    for (int i = 0; i < m_all.size(); ++i) {
        const QString place = data(index(i), Place).toString();
        t += (place.isEmpty() ? QString() : place + ": "_L1) + m_all[i].text
            + (m_all[i].times > 1 ? u" (×%1)"_s.arg(m_all[i].times) : QString()) + '\n'_L1;
    }
    QGuiApplication::clipboard()->setText(t);
}
