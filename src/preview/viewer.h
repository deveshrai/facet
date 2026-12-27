// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The viewer: a small program that shows one QML file. Session starts it, tells it what to do and
// hears how it went; the changes come through Qt's preview service, past everything here.

bool isViewer(int argc, char *argv[]);
int runViewer(int argc, char *argv[]);
