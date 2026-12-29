// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scan.h"

#include <QHash>
#include <functional>

// One thing that could be meant.
struct Offer
{
    enum Kind { Property, Handler, Method, Type, Value, Id, Word, Module, Color };
    QString name, detail;
    Kind kind;
    // What is written, with | where the cursor goes. A module that has to be imported for it.
    QString insert, import;
    int rank = 0; // the lower the better
};

// What could follow at a place in a QML file.
class Completer
{
public:
    // The text of the component of that name in the same folder; null if there is none.
    using Component = std::function<QString(const QString &name)>;

    // `own`: types written in C++, by their names
    Completer(const QString &text, const QStringList &components, Component component, const QHash<QString, TypeInfo> &own = {});

    struct Result
    {
        int from = 0; // what is replaced begins here
        QList<Offer> offers; // the best first
        bool sure = true; // false: a suggestion that Return shouldn't take
    };
    Result at(int position, bool asked);

private:
    using Visit = std::function<bool(const TypeInfo &type, const QString &name, int distance)>;
    void each(const QString &type, const Visit &visit) const; // it and those it's made from; ends with false
    const TypeInfo *info(const QString &type) const;
    QString typeNamed(const QString &name) const; // as this file names it; empty if it doesn't know it
    QString nameOf(const QString &type) const; // the other way round
    QStringList imported() const;
    QString addText(const QString &name, const QString &text); // another file's component
    QString typeOfBlock(int block) const;
    QString typeOfProperty(const QString &type, const QString &property) const;
    QString typeOfPath(const QStringList &path, int block) const; // of anchors.fill, page.width, ...
    QString typeOfWord(const QString &word, int block) const;

    void members(const QString &type, bool forSetting, int block);
    void script(const QString &type); // what follows a dot in JavaScript
    void values(const QString &type, const QString &property, int block);
    bool enums(const QString &type, int block, bool all);
    void types(bool asObject, bool inValue);
    void names(int block, int position); // all that has a name in JavaScript there
    void offer(Offer::Kind kind, const QString &name, const QString &detail, const QString &insert, int rank, const QString &import = {});

    Scan m_scan;
    const QStringList m_components;
    QStringList m_own;
    QHash<QString, TypeInfo> m_types; // those of this file and its neighbors
    QHash<QString, QString> m_ids; // and their types
    QStringList m_modules;
    QString m_expected; // the type of the property that is given a value
    QList<Offer> m_offers;
    QString m_after; // what is right of the cursor on its line
    QString m_indent;
};
