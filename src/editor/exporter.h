// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QDir>
#include <QSize>
#include <QStringList>

#include <functional>

// Makes a Qt project of the pages in a folder: the files, a main.cpp that starts them, and a
// CMakeLists.txt, as Qt Creator and Quarry open it.
class Exporter
{
public:
    // The text of a file as it is in the editor; null if it isn't open there.
    using Open = std::function<QByteArray(const QString &path)>;

    struct Plan
    {
        QStringList code, others; // relative to the folder. The code: QML and JavaScript
        QStringList native; // the C++
        qint64 bytes = 0;
        bool window = false; // the page is one. If not, it's put into one
        QStringList notes; // what might not work
        QString wrong; // why it can't be done at all
    };

    Exporter(const QString &folder, const QStringList &names, Open open);

    // everything: all in the folder. If not, what the page leads to.
    Plan plan(const QString &page, bool everything) const;
    // Makes a folder in `where`, called module(name), and returns what went wrong, if anything did.
    QString write(const Plan &plan, const QString &page, const QString &where, const QString &name, const QString &id) const;

    static QString module(const QString &name); // My recipes -> MyRecipes
    static bool goodId(const QString &id);

private:
    QByteArray bytes(const QString &name) const;
    static QString inProject(const QStringList &native, const QString &name); // src/...
    QString text(const QString &name) const { return QString::fromUtf8(bytes(name)); }
    void follow(const QString &name, QStringList *code, QStringList *others, QStringList *notes) const;
    QStringList assets(const QString &folder, bool deep) const;
    QString rootType(const QString &name, QStringList *seen) const;
    QString component(const QString &from, const QString &type) const; // the file of a type, or nothing
    QString wrapper(const QString &page, const QString &title, const QStringList &code) const;

    const QDir m_dir;
    QStringList m_names, m_native;
    const Open m_open;
};
