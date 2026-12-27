// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewer.h"

#import <AppKit/AppKit.h>

// The preview belongs to the editor: no second icon in the Dock, no menu bar of its own, and it
// doesn't come to the front by starting. A click still gives it the keyboard.
void beAccessory() { [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory]; }
