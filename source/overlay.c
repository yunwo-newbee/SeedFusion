// SPDX-License-Identifier: GPL-2.0-only
#include "overlay.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "stand.h"
#include "vfs_raw.h"

static void read_mark(const char *dir, const char *file, char *module, size_t mn) {
    char p[224];
    snprintf(p, sizeof(p), "%s/%s", dir, file);
    char *t = read_text(VFS_SD, p, 512);
    module[0] = 0;
    if (!t) return;
    for (const char *l = t; *l;) {
        const char *eol = strchr(l, '\n');
        size_t len = eol ? (size_t)(eol - l) : strlen(l);
        if (len > 7 && !strncmp(l, "module=", 7))
            snprintf(module, mn, "%.*s", (int)(len - 7), l + 7);
        l = eol ? eol + 1 : l + len;
    }
    free(t);
}

static bool slot_name_ok(const char *m) {
    return !strncmp(m, "subsdk", 6) && m[6] >= '0' && m[6] <= '9' && !m[7];
}

static void delete_module(const char *dir, const char *module) {
    if (!slot_name_ok(module)) return;
    char p[224];
    snprintf(p, sizeof(p), "%s/exefs/%s", dir, module);
    bool d = false;
    if (pvfs_stat(VFS_SD, p, &d, NULL) == 0 && !d) pvfs_delete(VFS_SD, p);
}

static bool same_bytes(const char *p, const uint8_t *want, size_t n) {
    PVfsFile *f = pvfs_open(VFS_SD, p, false);
    if (!f) return false;
    uint8_t *buf = malloc(n ? n : 1);
    size_t got = 0;
    const bool ok = buf && pvfs_read(f, 0, buf, n, &got) == 0 && got == n && !memcmp(buf, want, n);
    free(buf);
    pvfs_close(f);
    return ok;
}

/* kaiHEN 1.0.0's configuration file is a sectioned INI. Only the values
 * SeedFusion needs are read here: [layeredfs] enabled, [modules] attach and
 * the per-game [game.<TID>] attach override. Missing keys keep kaiHEN 1.0.0's
 * defaults; malformed values are ignored like kaiHEN's own parser. */
static bool kaihen_is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r';
}

static void kaihen_trim(const char **text, size_t *len) {
    while (*len && kaihen_is_space((*text)[0])) {
        (*text)++;
        (*len)--;
    }
    while (*len && kaihen_is_space((*text)[*len - 1])) (*len)--;
}

static bool kaihen_parse_bool(const char *text, size_t len, bool *out) {
    kaihen_trim(&text, &len);
    if ((len == 1 && text[0] == '1') || (len == 4 && !memcmp(text, "true", 4))) {
        *out = true;
        return true;
    }
    if ((len == 1 && text[0] == '0') || (len == 5 && !memcmp(text, "false", 5))) {
        *out = false;
        return true;
    }
    return false;
}

/* a is a 16-byte slice of an INI section header (not NUL-terminated). */
static bool kaihen_hex16_equal(const char *a, const char *b) {
    if (!a || !b || strlen(b) != 16) return false;
    for (int i = 0; i < 16; i++) {
        char ca = a[i], cb = b[i];
        if (ca >= 'A' && ca <= 'F') ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'F') cb = (char)(cb - 'A' + 'a');
        if (ca != cb) return false;
    }
    return true;
}

/* Whether kaiHEN 1.0.0 will add its attach module to this game's LayeredFS
 * view: on by default for every 64-bit game (Switch 1 and Switch 2), unless
 * [layeredfs] enabled = 0, [modules] attach = 0, or the game's own section
 * sets attach = 0. The module file must also be installed. */
bool kaihen_attach_for(const char *dir, bool wide) {
    if (!wide) return false;
    bool is_dir = false;
    if (pvfs_stat(VFS_SD, "/kaihen/bin/attach/subsdk", &is_dir, NULL) != 0 || is_dir)
        return false;

    char *cfg = read_text(VFS_SD, "/kaihen/config/kaihen.ini", 64 * 1024);
    if (!cfg) return true; /* kaiHEN 1.0.0 default: attach on */

    const char *base = strrchr(dir, '/');
    base = base ? base + 1 : dir;
    bool layeredfs_enabled = true;
    bool modules_attach = true;
    bool game_attach = true;
    bool has_game_attach = false;
    int section = 0; /* 0 other, 1 [layeredfs], 2 [modules], 3 this game */

    for (const char *p = cfg; p && *p;) {
        const char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        for (size_t i = 0; i < len; i++) {
            if (p[i] == ';' && (i == 0 || kaihen_is_space(p[i - 1]))) {
                len = i;
                break;
            }
        }
        const char *s = p;
        size_t n = len;
        kaihen_trim(&s, &n);
        if (n && s[0] != '#') {
            if (s[0] == '[' && n >= 2 && s[n - 1] == ']') {
                const char *sec = s + 1;
                size_t sl = n - 2;
                kaihen_trim(&sec, &sl);
                if (sl == 9 && !memcmp(sec, "layeredfs", 9)) section = 1;
                else if (sl == 7 && !memcmp(sec, "modules", 7)) section = 2;
                else if (sl == 21 && !memcmp(sec, "game.", 5) && kaihen_hex16_equal(sec + 5, base))
                    section = 3;
                else section = 0;
            } else {
                const char *eq = memchr(s, '=', n);
                if (eq) {
                    const char *key = s;
                    size_t kl = (size_t)(eq - s);
                    const char *val = eq + 1;
                    size_t vl = (size_t)(s + n - val);
                    kaihen_trim(&key, &kl);
                    bool on = false;
                    if (kaihen_parse_bool(val, vl, &on)) {
                        if (section == 1 && kl == 7 && !memcmp(key, "enabled", 7))
                            layeredfs_enabled = on;
                        else if (section == 2 && kl == 6 && !memcmp(key, "attach", 6))
                            modules_attach = on;
                        else if (section == 3 && kl == 6 && !memcmp(key, "attach", 6)) {
                            game_attach = on;
                            has_game_attach = true;
                        }
                    }
                }
            }
        }
        p = eol ? eol + 1 : NULL;
    }
    free(cfg);
    if (!layeredfs_enabled) return false;
    return has_game_attach ? game_attach : modules_attach;
}

/* A slot is taken when the game's own exefs.nsp has that subsdk, when a loose
 * file in exefs/ already uses the name (another mod, a .stub, or a copy left
 * from the previous game in this folder), or when the stand-in sits there.
 * With no stand-in the highest free slot is left alone: it is where a stand-in
 * or kaiHEN's Switch 2 attach module goes. If the only free slot is that last
 * one, a Switch 2 game keeps it for the attach module instead of taking it. */
static int pick_overlay_slot(unsigned busy, int stand_slot, bool keep_last_for_attach) {
    int f[10], n = 0;
    for (int s = 9; s >= 0; s--)
        if (!(busy >> s & 1u) && s != stand_slot) f[n++] = s;
    if (n == 0) return -1;
    if (stand_slot < 0 && n >= 2) return f[1];
    if (stand_slot < 0 && keep_last_for_attach) return -1;
    return f[0];
}

/* Overlay builds carry libinject's log strings and SFCE's name; the exact
 * bytes change between releases, so identify our file by those markers. */
static bool overlay_path_ours(const char *path) {
    return exefs_file_has_magic(path, "libinject") || exefs_file_has_magic(path, "SFCE") ||
           exefs_file_has_magic(path, "SeedFusion");
}

static void drop_overlay_copies(const char *dir, const char *skip_a, const char *skip_b) {
    exefs_drop_magic(dir, "libinject", skip_a, skip_b);
    exefs_drop_magic(dir, "SFCE", skip_a, skip_b);
    exefs_drop_magic(dir, "SeedFusion", skip_a, skip_b);
}

void overlay_clear(const char *dir) {
    char old[16], stand[16], op[224], p[224];
    read_mark(dir, OVERLAY_MARK, old, sizeof(old));
    read_mark(dir, STAND_MARK, stand, sizeof(stand));
    if (!slot_name_ok(stand)) stand[0] = 0;
    if (slot_name_ok(old)) {
        snprintf(op, sizeof(op), "%s/exefs/%s", dir, old);
        /* Only remove the file when it is our module: a loose file with the
         * same name may now be another mod's. */
        if (overlay_path_ours(op) && (!stand[0] || strcmp(old, stand))) delete_module(dir, old);
        snprintf(p, sizeof(p), "%s/%s", dir, OVERLAY_MARK);
        bool d = false;
        if (pvfs_stat(VFS_SD, p, &d, NULL) == 0 && !d) pvfs_delete(VFS_SD, p);
    }
    drop_overlay_copies(dir, NULL, stand);
}

bool overlay_apply(const char *dir, unsigned used_slots, bool wide) {
    (void)used_slots;
    (void)wide;
    /* Old libinject/Cheat Engine subsdk injection is retired.  Only clean up
     * files and markers left by earlier SeedFusion builds; games are launched
     * without any SeedFusion cheat module in the process. */
    overlay_clear(dir);
    return false;
}

/* A /kaihen/contents/<title>/exefs folder that is not one of the managed
 * hosts can still hold an old loose copy of our overlay or stand-in from an
 * earlier build (or from the game being installed to HOME). kaiHEN loads
 * every loose subsdk there, so our stray module would join a normal launch
 * of that title and can stop it from starting. Drop only files that carry
 * our markers; anything else in the folder belongs to someone else. */
bool overlay_clean_foreign_strays(const char *dir) {
    char folder[192], mark[240];
    bool removed = false, d = false;
    snprintf(folder, sizeof(folder), "%s/exefs", dir);
    VfsEntry *e = NULL;
    int count = 0;
    if (pvfs_list(VFS_SD, folder, &e, &count) == 0) {
        for (int i = 0; i < count; i++) {
            const char *nm = e[i].name;
            if (e[i].is_dir) continue;
            bool slot = !strncmp(nm, "subsdk", 6) && nm[6] >= '0' && nm[6] <= '9' && !nm[7];
            if (!slot && strcmp(nm, "cheat-overlay.nso")) continue;
            char p[240];
            snprintf(p, sizeof(p), "%s/%s", folder, nm);
            if (overlay_path_ours(p) || exefs_file_has_magic(p, "NX2STANDIN-")) {
                if (pvfs_delete(VFS_SD, p) == 0) {
                    app_log("cheat overlay: %s removed (stray module in a non-host folder)", p);
                    removed = true;
                }
            }
        }
    }
    free(e);
    snprintf(mark, sizeof(mark), "%s/" OVERLAY_MARK, dir);
    if (pvfs_stat(VFS_SD, mark, &d, NULL) == 0 && !d) { pvfs_delete(VFS_SD, mark); removed = true; }
    snprintf(mark, sizeof(mark), "%s/" STAND_MARK, dir);
    if (pvfs_stat(VFS_SD, mark, &d, NULL) == 0 && !d) { pvfs_delete(VFS_SD, mark); removed = true; }
    return removed;
}
