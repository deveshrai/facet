// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QJsonObject>
#include <QList>
#include <QMetaType>
#include <QString>

// What a page says while it runs: console.log, or a mistake.
struct Message
{
    QString text;
    QString file; // the path, or the address of something that isn't a file
    int line = 0;
    int times = 1;
    bool wrong = false;

    bool same(const Message &m) const { return line == m.line && wrong == m.wrong && file == m.file && text == m.text; }

    // The one in the list that this one repeats, or -1. A mistake can turn up with every picture
    // that is drawn, and in turn with others. What the page writes itself stays in its order.
    static qsizetype find(const QList<Message> &all, const Message &m)
    {
        for (qsizetype i = all.size() - 1; i >= 0; --i) {
            if (all[i].same(m))
                return i;
            if (!m.wrong && !all[i].wrong)
                break;
        }
        return -1;
    }

    QJsonObject toJson() const
    {
        return {{QStringLiteral("text"), text}, {QStringLiteral("file"), file}, {QStringLiteral("line"), line},
                {QStringLiteral("times"), times}, {QStringLiteral("wrong"), wrong}};
    }
    static Message fromJson(const QJsonObject &o)
    {
        return {o[QStringLiteral("text")].toString(), o[QStringLiteral("file")].toString(), o[QStringLiteral("line")].toInt(),
                o[QStringLiteral("times")].toInt(1), o[QStringLiteral("wrong")].toBool()};
    }
};
Q_DECLARE_METATYPE(Message)
