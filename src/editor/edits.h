// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scan.h"

#include <QColor>
#include <QList>
#include <QString>

class QTextDocument;

// Changes to the text that go beyond typing, and what a place in it is about. Each change is one
// step for Undo.
namespace Edits {

struct Span
{
    int from = 0, to = 0;
    bool operator==(const Span &o) const { return from == o.from && to == o.to; }
};

// Whole lines, those the span touches. They return what is to be selected then.
Span duplicate(QTextDocument *d, Span s);
Span remove(QTextDocument *d, Span s);
Span move(QTextDocument *d, Span s, bool up);

// Sets each line as far in as its brackets say, and takes away spaces at the ends of lines. Lines
// that go on with a statement keep their distance from its beginning. Returns how many changed.
// Writes #include <what> below the others; returns how much longer the text before the place is.
int include(QTextDocument *d, const Scan &scan, const QString &what);

bool whole(const Scan &scan); // each bracket has its other one
int tidy(QTextDocument *d, const QString &text, Span s, Scan::Language language = Scan::Qml);

// The next larger part that means something: a word, a value, a statement, an object, ...
Span larger(const Scan &scan, Span s);

// The word at a place, or right before it. Empty in texts and comments.
Span wordAt(const Scan &scan, int position);
QList<Span> uses(const Scan &scan, const QString &word);
void replace(QTextDocument *d, const QList<Span> &spans, const QString &with);

// The object at a place that can be put into another one, by its block; -1 if there is none.
int wrappable(const Scan &scan, int position);
Span wrap(QTextDocument *d, const Scan &scan, int block, const QString &type, const QStringList &modules);

// The color written there. The span is without the quotation marks.
QColor colorAt(const Scan &scan, int position, Span *where);
QString colorText(const QColor &c);

// Where the name at a place comes from.
struct Definition
{
    int position = -1; // in this text
    QString type, member; // or in the file of this type; the member may be empty
    QString file; // or a file that is named in quotation marks
};
Definition definition(const Scan &scan, int position);
int member(const Scan &scan, int block, const QString &name); // where the object declares it, or -1

// The type that help at this place would be about: the one written there, or the object's.
QString typeAt(const Scan &scan, int position);

}
