// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QVariant>

// What an app has made of itself since it was loaded: the properties of its objects that hold
// other values than they began with, such as a counter, the open tab, or how far a list is
// scrolled. Loading the changed file again and putting these back keeps the app where it was.
class State
{
public:
    using Values = QHash<QString, QVariant>; // by the object's place in the app and the property

    static Values read(QObject *root, const QList<QObject *> &singletons);

    // Puts back what had changed from `before` to `now`, where the new file begins with the same
    // value as the old one: a value that was edited wins.
    // `begins` is what the new one began with.
    static void restore(QObject *root, const QList<QObject *> &singletons, const Values &before, const Values &now,
                        const Values &begins);

    // Pages on a stack were made while it ran; loading the file again wouldn't bring them back.
    static int stacked(QObject *root);

    static Values changes(const Values &before, const Values &now);
    static QJsonObject toJson(const Values &v); // what can be written down, for after a crash
    static void restore(QObject *root, const QList<QObject *> &singletons, const QJsonObject &saved);
};
