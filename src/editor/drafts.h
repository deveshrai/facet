// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

#include <memory>

class QLockFile;

// What isn't saved yet of one file.
struct Draft
{
    QString path, text;
    QByteArray base; // a hash of what the file held when the changes began
    int cursor = 0;
    bool windows = false, mark = false; // how the file ends lines, and begins
    qint64 when = 0;
};

// Drafts are kept in a folder of Facet's own, for when it's ended before they are saved: by Android
// while it's in the background, by a crash, by an empty battery. Each running Facet has a folder
// there, which is locked. The ones without anybody to lock them are left over.
class Drafts
{
public:
    Drafts();
    ~Drafts(); // what's in there stays for the next one

    bool write(const Draft &d);
    void remove(const QString &path);

    // Those left over, the newest last, one for each file. They stay until forgetLeft().
    QList<Draft> left(bool onlyOne); // onlyOne: no other Facet can be running
    void forgetLeft();

private:
    bool begin();
    QString file(const QString &path) const;

    const QString m_all;
    QString m_mine; // empty until there is something to write
    std::unique_ptr<QLockFile> m_lock;
    QStringList m_left;
};
