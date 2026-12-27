// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QHash>
#include <QMap>
#include <QStringList>

// What there is to know about a type, Qt's or one written in QML.
struct TypeInfo
{
    QString base, more, attached; // the types it adds to: the one it's made from, and one of the same thing
    QMap<QString, QString> properties; // the type's name; ends in ! when it can't be set
    QMap<QString, QStringList> signals_, methods, enums; // with the names of the arguments, or the values
    QHash<QString, QString> flags; // other names of the enums
    bool singleton = false, creatable = true;
};

struct ModuleInfo
{
    QMap<QString, QString> types; // the name in QML, and the one to find it with
    QStringList with; // the modules that come along
    bool hidden = false;
};

// Qt's own types, from types.json (tools/make-types.py).
struct QtTypes
{
    QHash<QString, TypeInfo> types;
    QMap<QString, ModuleInfo> modules;
    static const QtTypes &get();
};
