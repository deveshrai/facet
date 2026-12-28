// SPDX-License-Identifier: GPL-3.0-or-later
// exports TO FOLDER PAGE NAME [some]: makes a project as the window does. For tools/check-export.py
#include "workspace.h"
#include <QGuiApplication>
#include <QStandardPaths>
int main(int argc, char **argv) {
    QGuiApplication app(argc, argv); QStandardPaths::setTestModeEnabled(true);
    Workspace w; if (!w.open(QUrl::fromLocalFile(argv[2]))) { printf("can't open %s\n", argv[2]); return 1; }
    const bool all = argc < 6; const QString page = QString::fromUtf8(argv[3]), name = QString::fromUtf8(argv[4]);
    const QVariantMap p = w.exportPlan(page, all);
    for (const QString &n : p["notes"].toStringList()) printf("  note: %s\n", qPrintable(n));
    const QVariantMap r = w.exportProject(page, all, name, w.exportId(name, QString()), QString::fromUtf8(argv[1]));
    printf("%s: %s%s\n", argv[4], qPrintable(r["wrong"].toString()), qPrintable(r["path"].toString()));
    return r["wrong"].toString().isEmpty() ? 0 : 1;
}
