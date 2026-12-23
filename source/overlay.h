// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "util.h"

/* SeedFusion's in-game runtime overlay (libinject host + Cheat Engine tab).
 * It sits beside the game's normal exefs in SD:/kaihen/contents/<host>/exefs
 * as subsdkN, so every 64-bit game launched through a host gets the same
 * in-game Hub (L + Down) without touching the game's own files. */
bool overlay_apply(const char *dir, unsigned used_slots, bool wide);
void overlay_clear(const char *dir);

/* Settings shown in 模组 -> 金手指 (saved in config.ini). */
bool overlay_enabled(void);
bool overlay_set_enabled(bool on);
int  overlay_hotkey_count(void);
const char *overlay_hotkey_label(int index);
uint32_t overlay_hotkey_mask(int index);
uint32_t overlay_current_hotkey_mask(void);
void overlay_format_combo(uint32_t mask, char *out, size_t n);
int  overlay_hotkey_index(void);
bool overlay_set_hotkey_index(int index);