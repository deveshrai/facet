// SPDX-License-Identifier: GPL-3.0-or-later
// What Workspace does while one types: the other bracket or quotation mark, and tidying up. It looks
// at the events and not at the keys in QML, because on-screen keyboards send no keys for these.
#include "workspace.h"

#include <QCoreApplication>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QTextBlock>

using namespace Qt::StringLiterals;

static QChar otherOf(QChar c)
{
    switch (c.unicode()) {
    case '{': return u'}';
    case '(': return u')';
    case '[': return u']';
    case '"': case '\'': case '`': return c;
    default: return {};
    }
}

bool Workspace::eventFilter(QObject *o, QEvent *e)
{
    if (!m_editor || o != m_editor->parent() || !m_current)
        return false;
    bool mine = false;
    if (e->type() == QEvent::KeyPress) {
        const auto *k = static_cast<QKeyEvent *>(e);
        // Alt makes these letters on many keyboards, and Ctrl with it on Windows
        const bool command = (k->modifiers() & Qt::ControlModifier && !(k->modifiers() & Qt::AltModifier)) || k->modifiers() & Qt::MetaModifier;
        if (m_autoTidy && k->matches(QKeySequence::Paste)) {
            paste();
            mine = true;
        } else if (k->key() == Qt::Key_Backspace && !(k->modifiers() & ~(Qt::KeypadModifier | Qt::ShiftModifier))) {
            mine = rubOut();
        } else if (!command && k->text().size() == 1 && k->text()[0].isPrint()) {
            mine = type(k->text()[0]);
        }
    } else if (e->type() == QEvent::InputMethod) {
        const auto *i = static_cast<QInputMethodEvent *>(e);
        // Then Android sets the cursor once more, to where it would be without what is done here
        if (std::exchange(m_leaveCursor, false) && i->commitString().isEmpty() && i->preeditString().isEmpty() && i->replacementLength() == 0
            && std::any_of(i->attributes().cbegin(), i->attributes().cend(), [](const QInputMethodEvent::Attribute &a) { return a.type == QInputMethodEvent::Selection; }))
            return true;
        const QString composing = o->property("preeditText").toString();
        if (i->preeditString().size() == 1 && composing.isEmpty() && m_autoClose) {
            // On Android each character is composed first and handed over right after that. What is
            // selected goes with the first of the two, so it's kept for the second.
            const int from = o->property("selectionStart").toInt(), to = o->property("selectionEnd").toInt();
            m_wrapped = to > from && !otherOf(i->preeditString()[0]).isNull() ? m_current->plain().sliced(from, to - from) : QString();
        }
        if (!i->preeditString().isEmpty() || (!composing.isEmpty() && composing != i->commitString()))
            return false; // a word is being composed
        if (i->commitString().size() == 1 && i->replacementLength() == 0) {
            const QChar c = i->commitString()[0];
            const QString wrapped = std::exchange(m_wrapped, {});
            if (!composing.isEmpty() && (!otherOf(c).isNull() || u"})]"_s.contains(c))) {
                QInputMethodEvent nothing; // it isn't composed any more
                QCoreApplication::sendEvent(o, &nothing);
            }
            if (!wrapped.isEmpty() && !otherOf(c).isNull()) {
                QTextCursor t(m_current->text());
                t.setPosition(o->property("cursorPosition").toInt());
                t.insertText(c + wrapped + otherOf(c));
                mine = true;
            } else {
                mine = type(c);
                if (!mine && !composing.isEmpty() && o->property("preeditText").toString().isEmpty())
                    return false; // the event brings the character by itself
            }
            m_leaveCursor = mine && !composing.isEmpty();
        } else if (i->commitString().isEmpty() && i->replacementLength() == 1 && i->replacementStart() == -1)
            mine = rubOut();
    }
    if (mine) {
        e->accept();
        emit typed();
    }
    return mine;
}

bool Workspace::type(QChar c)
{
    QObject *item = m_editor->parent();
    const bool closes = u"})]"_s.contains(c);
    const QChar other = otherOf(c);
    if (!closes && other.isNull())
        return false;
    QTextDocument *d = m_current->text();
    int from = item->property("selectionStart").toInt(), to = item->property("selectionEnd").toInt();
    const int at = item->property("cursorPosition").toInt();
    if (from == to)
        from = to = at;
    const auto tracked = [&](int position) {
        for (qsizetype i = m_closers.size() - 1; i >= 0; --i)
            if (m_closers[i].position() == position)
                return i;
        return qsizetype(-1);
    };
    const QChar next = d->characterAt(to), before = from > 0 ? d->characterAt(from - 1) : QChar();
    const auto cursor = [&](int position) { item->setProperty("cursorPosition", position); };

    if (m_autoClose && from == to && next == c && (closes || c == other)) // one that came by itself
        if (const qsizetype i = tracked(at); i >= 0) {
            m_closers.removeAt(i);
            cursor(at + 1);
            return true;
        }
    if (closes) {
        // The first on its line goes below the line of its other one
        if (!m_autoTidy || from != to || !QStringView(d->findBlock(at).text()).first(at - d->findBlock(at).position()).trimmed().isEmpty())
            return false;
        QTextCursor t(d);
        t.setPosition(at);
        t.insertText(c);
        const QTextBlock line = d->findBlock(at);
        const int left = int(line.length()) - (at + 1 - line.position()); // tidying changes what's before it
        Edits::tidy(d, m_current->plain(), {at, at}, language());
        const QTextBlock now = d->findBlockByNumber(line.blockNumber());
        cursor(now.position() + now.length() - left);
        return true;
    }
    if (!m_autoClose)
        return false;

    const QString text = m_current->plain();
    const Scan scan(text, language());
    if (from != to) { // around what is selected
        QTextCursor t(d);
        t.beginEditBlock();
        t.setPosition(to);
        t.insertText(other);
        t.setPosition(from);
        t.insertText(c);
        t.endEditBlock();
        QMetaObject::invokeMethod(item, "select", Q_ARG(int, from + 1), Q_ARG(int, to + 1));
        return true;
    }
    if (scan.quiet(at) || before == '\\'_L1)
        return false;
    for (const Scan::Token &t : scan.tokens)
        if (t.kind == Scan::Token::String && t.from < at) {
            // In a text. One that has no end yet goes to the end of its line
            const bool closed = t.to - t.from > 1 && otherOf(text[t.to - 1]) == text[t.to - 1];
            if (at < t.to || (at == t.to && !closed))
                return false;
        }
    if (!next.isNull() && !next.isSpace() && next != QChar::ParagraphSeparator && !u"})],;:"_s.contains(next))
        return false; // right before something: it's meant to go around that
    if (c == other) {
        qsizetype word = at;
        while (word > 0 && (text[word - 1].isLetterOrNumber() || text[word - 1] == '_'_L1))
            --word;
        const QStringView w = QStringView(text).sliced(word, at - word); // don't; and u"..." in C++
        if (!w.isEmpty() && !(language() == Scan::Cpp && (w == "u"_L1 || w == "U"_L1 || w == "L"_L1 || w == "u8"_L1)))
            return false;
        if (c == '`'_L1 && language() == Scan::Cpp)
            return false;
    } else {
        int open = 0;
        for (int i = 0; i < scan.tokens.size(); ++i)
            if (scan.tokens[i].kind == Scan::Token::Sign)
                open += (scan.word(i)[0] == c) - (scan.word(i)[0] == other);
        if (open < 0)
            return false; // the other one is there already, and waits for this
    }
    QTextCursor t(d);
    t.setPosition(at);
    t.insertText(QString(c) + other);
    cursor(at + 1);
    t.setPosition(at + 1);
    m_closers << t;
    if (m_closers.size() > 50)
        m_closers.removeFirst();
    return true;
}

bool Workspace::rubOut()
{
    QObject *item = m_editor->parent();
    const int at = item->property("cursorPosition").toInt();
    if (!m_autoClose || at == 0 || item->property("selectionStart") != item->property("selectionEnd"))
        return false;
    QTextDocument *d = m_current->text();
    const QChar before = d->characterAt(at - 1);
    if (otherOf(before).isNull() || otherOf(before) != d->characterAt(at))
        return false;
    for (qsizetype i = m_closers.size() - 1; i >= 0; --i)
        if (m_closers[i].position() == at) {
            m_closers.removeAt(i);
            QTextCursor t(d);
            t.setPosition(at - 1);
            t.setPosition(at + 1, QTextCursor::KeepAnchor);
            t.removeSelectedText();
            return true;
        }
    return false;
}

void Workspace::paste()
{
    if (!m_editor || !m_current)
        return;
    QObject *item = m_editor->parent();
    QTextDocument *d = m_current->text();
    const int from = qMin(item->property("selectionStart").toInt(), item->property("selectionEnd").toInt());
    QMetaObject::invokeMethod(item, "paste");
    const int to = item->property("cursorPosition").toInt();
    if (!m_autoTidy || to <= from || d->findBlock(from) == d->findBlock(to))
        return; // within a line there's nothing to do
    const QString text = m_current->plain();
    if (Edits::whole(Scan(text, language())))
        Edits::tidy(d, text, {from, to}, language());
}
