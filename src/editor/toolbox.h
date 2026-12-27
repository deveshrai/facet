// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

class QTextDocument;

// The components to choose from, from toolbox.txt, and how one gets into a file.
struct Tool
{
    QString group, name, about, code;
    QStringList modules;
    static const QList<Tool> &all();
};

// Writes code into the document as part of the object at the position, on lines of its own, with the
// imports it needs. All of it is undone at once. Returns where the cursor goes: the end of it.
int insertCode(QTextDocument *d, const QString &text, int position, QString code, const QStringList &modules);
// Adds what is missing, and returns how much further everything below is. more: something comes below
// that isn't in the text.
int insertImports(QTextDocument *d, const QString &text, const QStringList &modules, bool more = false);
