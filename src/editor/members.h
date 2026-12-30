// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "cpp.h"

class QTextDocument;

// Changes to a class that go to several places at once, and the class in a page.
namespace Members {

enum Kind { Property, Function, Signal };

// What is to be written for a new one, as it's asked for: "int count", "int sum(int a, int b)",
// "finished(QString result)".
struct Member
{
    Kind kind = Property;
    QString type, name, arguments; // the arguments with their brackets
    bool constant = false; // a function that changes nothing
    QString value; // what a property begins with, if it's written there
    QString wrong; // why it can't be one
};
Member read(Kind kind, const QString &written);

// Writes it into the class. `code` is the document of its .cpp, or null: then everything goes into
// the header. `set`: pages may change the property. Returns where to go on: in the function that is
// still empty, if there is one, which is in `code` then; otherwise in the header.
struct Place { bool inCode = false; int at = 0; };
Place add(QTextDocument *header, QTextDocument *code, const QString &className, const Member &m, bool set, const QStringList &headers);

// A first use of the class in a page, with the modules it needs.
QString use(const CppClass &c, const QString &kind, QStringList *modules);

}
