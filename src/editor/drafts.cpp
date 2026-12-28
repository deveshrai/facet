// SPDX-License-Identifier: GPL-3.0-or-later
#include "drafts.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

using namespace Qt::StringLiterals;

Drafts::Drafts() : m_all(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/Drafts"_L1) {}

Drafts::~Drafts()
{
    m_lock.reset();
    if (!m_mine.isEmpty())
        QDir().rmdir(m_mine); // only if it's empty
}

static std::unique_ptr<QLockFile> lockOf(const QString &folder)
{
    auto l = std::make_unique<QLockFile>(folder + "/lock"_L1);
    l->setStaleLockTime(0); // however long it runs; who has ended is found out all the same
    return l;
}

bool Drafts::begin()
{
    if (!m_mine.isEmpty())
        return true;
    const QString mine = m_all + '/'_L1 + QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (!QDir().mkpath(mine))
        return false;
    QFile::setPermissions(m_all, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    m_lock = lockOf(mine);
    if (!m_lock->tryLock(0))
        return false;
    m_mine = mine;
    return true;
}

QString Drafts::file(const QString &path) const
{
    return m_mine + '/'_L1 + QString::fromLatin1(QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha256).toHex().left(32)) + ".json"_L1;
}

bool Drafts::write(const Draft &d)
{
    if (!begin())
        return false;
    const QByteArray b = QJsonDocument(QJsonObject{{"path"_L1, d.path}, {"text"_L1, d.text}, {"base"_L1, QString::fromLatin1(d.base)},
                                                   {"cursor"_L1, d.cursor}, {"windows"_L1, d.windows}, {"mark"_L1, d.mark},
                                                   {"when"_L1, QDateTime::currentMSecsSinceEpoch()}}).toJson(QJsonDocument::Compact);
    QSaveFile f(file(d.path));
    return f.open(QIODevice::WriteOnly) && f.write(b) == b.size() && f.commit();
}

void Drafts::remove(const QString &path)
{
    if (!m_mine.isEmpty())
        QFile::remove(file(path));
}

QList<Draft> Drafts::left(bool onlyOne)
{
    QList<Draft> r;
    m_left.clear();
    const QStringList folders = QDir(m_all).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &name : folders) {
        const QString folder = m_all + '/'_L1 + name;
        if (folder == m_mine)
            continue;
        // Android doesn't tell who has the number of a process that has ended, so it isn't asked there.
        if (!onlyOne && !lockOf(folder)->tryLock(0))
            continue;
        m_left << folder;
        for (const QFileInfo &i : QDir(folder).entryInfoList({"*.json"_L1}, QDir::Files)) {
            QFile f(i.filePath());
            const QJsonObject o = f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()).object() : QJsonObject();
            if (!o["text"_L1].isString() || o["path"_L1].toString().isEmpty())
                continue;
            r << Draft{o["path"_L1].toString(), o["text"_L1].toString(), o["base"_L1].toString().toLatin1(), o["cursor"_L1].toInt(),
                       o["windows"_L1].toBool(), o["mark"_L1].toBool(), o["when"_L1].toInteger()};
        }
    }
    std::sort(r.begin(), r.end(), [](const Draft &a, const Draft &b) { return a.when < b.when; });
    for (qsizetype i = r.size() - 1; i > 0; --i) // two that had the same file: the newest
        for (qsizetype k = i - 1; k >= 0; --k)
            if (r[k].path == r[i].path)
                r.removeAt(k), --i;
    return r;
}

void Drafts::forgetLeft()
{
    for (const QString &folder : std::as_const(m_left)) {
        QDir d(folder);
        for (const QString &name : d.entryList({"*.json"_L1, "lock"_L1}, QDir::Files))
            d.remove(name);
        QDir().rmdir(folder);
    }
    m_left.clear();
}
