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
/* Loose subsdk slots already used in <dir>/exefs, ignoring up to two module
 * names that belong to us (the marks of the overlay and the stand-in). */
unsigned exefs_loose_slots(const char *dir, const char *skip_a, const char *skip_b);
/* Whether the file at path contains the ASCII magic (a build marker of one of
 * our own modules; the stand-in is patched per game so its bytes differ from
 * the embedded template, its magic never does). */
bool exefs_file_has_magic(const char *path, const char *magic);
/* Delete loose subsdkN files in <dir>/exefs carrying the magic, except
 * skip_a/skip_b: removes stray copies from an older slot or older build so
 * they never load beside the current module. */
void exefs_drop_magic(const char *dir, const char *magic, const char *skip_a, const char *skip_b);
