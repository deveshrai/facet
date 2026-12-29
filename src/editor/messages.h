// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "message.h"

#include <QAbstractListModel>
#include <qqmlregistration.h>

// What the page in the preview has said since it began.
class Messages : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Workspace has them")
    Q_PROPERTY(int count READ count NOTIFY changed)
    // The newest mistake in a file: what the status line is about.
    Q_PROPERTY(QString trouble READ trouble NOTIFY changed)
    Q_PROPERTY(QString troubleName READ troubleName NOTIFY changed)
    Q_PROPERTY(int troubleLine READ troubleLine NOTIFY changed)
public:
    static constexpr int most = 500;
    enum Role { Text = Qt::UserRole, Place, Times, Wrong, InFile };

    using QAbstractListModel::QAbstractListModel;
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : int(m_all.size()); }
    QVariant data(const QModelIndex &i, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_all.size()); }
    QString trouble() const { return m_trouble.text.section(u'\n', 0, 0); }
    QString troubleName() const;
    int troubleLine() const { return m_trouble.line; }
    const Message &newestMistake() const { return m_trouble; }
    Message at(int row) const { return m_all.value(row); }

    void add(const QList<Message> &some);
    void setBuilt(const QList<Message> &some); // what the compiler says. It comes first, and stays when the page begins anew
    void begin(); // the page does
    Q_INVOKABLE void clear();
    Q_INVOKABLE void copy() const;
    Q_INVOKABLE QString textAt(int row) const { return at(row).text; }

signals:
    void changed();

private:
    static bool inFile(const Message &m) { return m.file.startsWith(u'/') || m.file.mid(1, 2) == QStringLiteral(":/"); }
    static QString name(const Message &m);

    QList<Message> m_all;
    Message m_trouble;
    int m_built = 0; // how many are the compiler's
};
