#pragma once

#include <QAbstractListModel>
#include <qqmlregistration.h>

// A list for a ListView or a Repeater. In a page:
//     NAME { id: rows }
//     ListView {
//         model: rows
//         delegate: CheckBox {
//             required property int index
//             required property string title
//             required property bool done
//             text: title
//             checked: done
//             onToggled: rows.setDone(index, checked)
//         }
//     }
//     Button { text: "Add"; onClicked: rows.add("Something new") }
class NAME : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role { TitleRole = Qt::UserRole, DoneRole };

    explicit NAME(QObject *parent = nullptr);

    // What every list has to say about itself
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_rows.size()); }

    Q_INVOKABLE void add(const QString &title);
    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE void setDone(int row, bool done);

signals:
    void countChanged();

private:
    struct Row
    {
        QString title;
        bool done = false;
    };
    QList<Row> m_rows;
};
