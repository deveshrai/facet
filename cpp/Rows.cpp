#include "NAME.h"

NAME::NAME(QObject *parent) : QAbstractListModel(parent)
{
    m_rows = {{"Milk", true}, {"Bread"}, {"Apples"}};
}

int NAME::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

// The value of one role in one row
QVariant NAME::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};
    const Row &row = m_rows[index.row()];
    switch (role) {
    case TitleRole: return row.title;
    case DoneRole: return row.done;
    }
    return {};
}

// The names that pages use for the roles
QHash<int, QByteArray> NAME::roleNames() const
{
    return {{TitleRole, "title"}, {DoneRole, "done"}};
}

void NAME::add(const QString &title)
{
    beginInsertRows({}, count(), count()); // views have to know before and after
    m_rows.append({title});
    endInsertRows();
    emit countChanged();
}

void NAME::remove(int row)
{
    if (row < 0 || row >= count())
        return;
    beginRemoveRows({}, row, row);
    m_rows.removeAt(row);
    endRemoveRows();
    emit countChanged();
}

void NAME::setDone(int row, bool done)
{
    if (row < 0 || row >= count() || m_rows[row].done == done)
        return;
    m_rows[row].done = done;
    emit dataChanged(index(row), index(row), {DoneRole});
}
