// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "util.h"

/* Legacy cleanup for the retired in-process cheat overlay.
 * SeedFusion no longer ships or injects any cheat module: these helpers only
 * remove leftover subsdkN files and markers written by older SeedFusion builds
 * so upgraded consoles do not load a stale module into a game. */
#define OVERLAY_MARK "cheat-overlay.seedswap"

void overlay_clear(const char *dir);
/* kaiHEN 1.0.0 attach module will be added to this 64-bit game's LayeredFS view. */
bool kaihen_attach_for(const char *dir, bool wide);
/* Remove leftover overlay / stand-in modules and marks from a /kaihen/contents folder that is not a managed host. */
bool overlay_clean_foreign_strays(const char *dir);
