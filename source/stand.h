// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "util.h"

#define STAND_MARK "standin.seedswap"

int stand_missing(const uint8_t *game, size_t gn, const uint8_t *run, size_t rn, char *names, size_t namesn);
/* lang: a console language code ("en-US", "zh-Hans") the game is to be told it
 * runs in, or NULL/"" to leave the console's own answer alone.
 * temp_dir: an SD folder whose "temp" subfolder serves the game's temporary
 * storage (nn::fs::MountTemporaryStorage), or NULL/"" when not needed.
 * saves_dir: an SD folder in which the game's own account/device saves live
 * (one "<user id>" subfolder per user), or NULL/"" to keep the old save swap.
 * saves_title: the game's title id written beside saves_dir. */
bool stand_apply(const char *dir, const uint8_t *game, size_t gn, const uint8_t *run, size_t rn, unsigned used_slots,
                 const char *owner, const char *lang, const char *temp_dir, const char *saves_dir,
                 uint64_t saves_title);
void stand_clear(const char *dir, const char *owner);
bool stand_marked(const char *dir);
