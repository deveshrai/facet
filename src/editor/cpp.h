// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "types.h"

#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

// Reads what a C++ file has for QML: its classes with their properties, functions and signals. Only
// as far as moc needs it, so it doesn't mind what else there is, nor what is still being written.
struct CppClass
{
    struct Member
    {
        QString name, type; // what it returns
        QStringList arguments, types;
        int at = 0; // in the text
    };
    struct Property
    {
        QString name, type, write, member;
        QString value; // what it begins with, as QML, if it's written in the class
        bool readOnly = false, constant = false;
        int at = 0;
    };
    QString name, qml; // qml: what pages call it; empty if they can't
    QStringList bases;
    bool meta = false; // Q_OBJECT or the like: moc has to see it
    bool singleton = false, creatable = true;
    QList<Property> properties;
    QList<Member> methods, signals_;
    QMap<QString, QStringList> enums; // the values, with their numbers where they have one: "Big = 4"
    QStringList roles; // of a list
    QString children; // Q_CLASSINFO("DefaultProperty", "children")
    QString file; // the path
    int at = 0;
};

struct CppFile
{
    QList<CppClass> classes;
    QStringList near, far; // #include "..." and #include <...>
    QMap<QString, QStringList> roles; // of classes in other files, whose roleNames() is here
    bool meta = false; // for moc
    bool program = false; // it has a main(), or it's a test
    bool whole = true; // each bracket has its other one

    static CppFile read(const QString &text);
};

bool isCpp(const QString &path);
bool isHeader(const QString &path);

// int -> int, QString -> string, const QList<int> & -> var. Classes stay as they are.
QString qmlType(const QString &cpp);

// Of its own classes, and with what they inherit from each other.
class CppTypes
{
public:
    CppTypes() = default;
    explicit CppTypes(const QList<CppClass> &all);
    const QList<CppClass> &all() const { return m_all; }
    const CppClass *find(const QString &qml) const;
    const CppClass *byName(const QString &cpp) const;
    QString kind(const CppClass &c) const; // the first class above it that isn't here: QObject, QQuickItem, ...
    TypeInfo info(const CppClass &c) const; // for suggestions
    // QML in its place, for where C++ can't be built. `lines`: where each of its lines comes from.
    QString standIn(const CppClass &c, QList<int> *lines = nullptr) const;

private:
    QList<CppClass> m_all;
};
