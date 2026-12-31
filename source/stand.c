// SPDX-License-Identifier: GPL-2.0-only
#include "stand.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "overlay.h"
#include "vfs_raw.h"

extern const uint8_t seedswap_standin_nso[], seedswap_standin_nso_end[];
extern const uint8_t seedswap_standin_lang_nso[], seedswap_standin_lang_nso_end[];

static const char MAGIC[16] = "NX2STANDIN-SAC1";
/* The same module with the "tell the game this language" slot compiled in. It
 * is only ever written into a game whose language was picked in the library;
 * every other game keeps the plain module, which is the build that has been on
 * hardware the longest. */
static const char MAGIC_LANG[16] = "NX2STANDIN-LNG1";
/* Temporary-storage folder written into the module's standinTemp slot. */
static const char MAGIC_TEMP[16] = "NX2STANDIN-TMP1";
/* Save folder written into the module's standinSaves slot. */
static const char MAGIC_SAVES[16] = "NX2STANDIN-SAV1";
#define STAND_NAMES 192

static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

static const uint8_t *sac(const uint8_t *npdm, size_t n, uint32_t *size) {
    *size = 0;
    if (!npdm || n < 0x80 || memcmp(npdm, "META", 4)) return NULL;
    uint32_t aci = rd32(npdm + 0x70), aci_size = rd32(npdm + 0x74);
    if (aci_size < 0x40 || (uint64_t)aci + aci_size > n || memcmp(npdm + aci, "ACI0", 4)) return NULL;
    uint32_t at = rd32(npdm + aci + 0x28), len = rd32(npdm + aci + 0x2c);
    if ((uint64_t)at + len > aci_size) return NULL;
    *size = len;
    return npdm + aci + at;
}

static bool sac_has(const uint8_t *r, uint32_t n, const uint8_t *entry) {
    uint32_t want = (entry[0] & 7) + 1;
    for (uint32_t at = 0; at < n;) {
        uint32_t len = (r[at] & 7) + 1;
        if (at + 1 + len > n) break;
        if (!(r[at] & 0x80) && len == want && !memcmp(r + at + 1, entry + 1, len)) return true;
        at += 1 + len;
    }
    return false;
}

static bool other_form(const uint8_t *r, uint32_t n, const char *name) {
    size_t stem = strcspn(name, ":");
    for (uint32_t at = 0; at < n;) {
        uint32_t len = (r[at] & 7) + 1;
        if (at + 1 + len > n) break;
        const char *e = (const char *)r + at + 1;
        if (!(r[at] & 0x80) && len >= stem && !memcmp(e, name, stem) && (len == stem || e[stem] == ':')) return true;
        at += 1 + len;
    }
    return false;
}


int stand_missing(const uint8_t *game, size_t gn, const uint8_t *run, size_t rn, char *names, size_t namesn) {
    uint32_t gs, rs;
    const uint8_t *g = sac(game, gn, &gs), *r = sac(run, rn, &rs);
    if (names && namesn) names[0] = 0;
    if (!g || !r) return 0;
    int count = 0;
    for (uint32_t at = 0; at < gs;) {
        uint32_t len = (g[at] & 7) + 1;
        if (at + 1 + len > gs) break;
        char name[9];
        snprintf(name, sizeof(name), "%.*s", (int)len, (const char *)g + at + 1);
        if (!(g[at] & 0x80) && !sac_has(r, rs, g + at) && strncmp(name, "jit", 3) && !other_form(r, rs, name)) {
            count++;
            if (names && strlen(names) + len + 3 < namesn)
                snprintf(names + strlen(names), namesn - strlen(names), "%s%s", names[0] ? ", " : "", name);
        }
        at += 1 + len;
    }
    return count;
}

static uint8_t *module_for(const uint8_t *run, size_t rn, const char *lang, const char *temp_dir, const char *saves_dir,
                           uint64_t saves_title, size_t *out_n) {
    const bool want_lang = lang && lang[0];
    const bool want_temp = temp_dir && temp_dir[0];
    const bool want_saves = saves_dir && saves_dir[0];
    const uint8_t *blob = want_lang ? seedswap_standin_lang_nso : seedswap_standin_nso;
    size_t n = (size_t)((want_lang ? seedswap_standin_lang_nso_end : seedswap_standin_nso_end) - blob);
    uint8_t *m = malloc(n);
    if (!m) return NULL;
    memcpy(m, blob, n);
    uint8_t *list = NULL;
    for (size_t k = 0x100; k + 16 + 8 + STAND_NAMES * 8 <= n && !list; k++)
        if (!memcmp(m + k, MAGIC, 16)) list = m + k + 16;
    if (!list) {
        free(m);
        return NULL;
    }
    memset(list, 0, 8 + STAND_NAMES * 8);
    uint32_t rs, count = 0;
    const uint8_t *r = sac(run, rn, &rs);
    for (uint32_t at = 0; r && at < rs && count < STAND_NAMES;) {
        uint32_t len = (r[at] & 7) + 1;
        if (at + 1 + len > rs) break;
        if (!(r[at] & 0x80)) memcpy(list + 8 + 8 * count++, r + at + 1, len);
        at += 1 + len;
    }
    memcpy(list, &count, 4);
    if (want_lang) {
        /* magic[16] / flags u32 / code[8]: the module hands this code back
         * wherever the console would have named the system language. */
        uint8_t *slot = NULL;
        for (size_t k = 0x100; k + 16 + 12 <= n && !slot; k++)
            if (!memcmp(m + k, MAGIC_LANG, 16)) slot = m + k + 20;
        if (!slot) {
            free(m);
            return NULL;
        }
        memset(slot, 0, 8);
        size_t k = 0;
        while (k < 7 && lang[k]) slot[k] = (uint8_t)lang[k], k++;
    }
    if (want_temp) {
        /* magic[16] / dir[0x200] / title u64: the SD folder whose "temp"
         * subfolder serves temporary storage. The module adds "/temp". */
        uint8_t *slot = NULL;
        for (size_t k = 0x100; k + 16 + 0x200 + 8 <= n && !slot; k++)
            if (!memcmp(m + k, MAGIC_TEMP, 16)) slot = m + k + 16;
        if (!slot) {
            free(m);
            return NULL;
        }
        memset(slot, 0, 0x200 + 8);
        size_t k = 0;
        while (k < 0x1ff && temp_dir[k]) slot[k] = (uint8_t)temp_dir[k], k++;
    }
    if (want_saves) {
        /* magic[16] / dir[0x200] / title u64: the SD folder whose "<user id>"
         * subfolders serve the game's account saves directly. */
        uint8_t *slot = NULL;
        for (size_t k = 0x100; k + 16 + 0x200 + 8 <= n && !slot; k++)
            if (!memcmp(m + k, MAGIC_SAVES, 16)) slot = m + k + 16;
        if (!slot) {
            free(m);
            return NULL;
        }
        memset(slot, 0, 0x200 + 8);
        size_t k = 0;
        while (k < 0x1ff && saves_dir[k]) slot[k] = (uint8_t)saves_dir[k], k++;
        for (int b = 0; b < 8; b++) slot[0x200 + b] = (uint8_t)(saves_title >> (8 * b));
    }
    *out_n = n;
    return m;
}

static bool mark_read(const char *dir, char *module, size_t mn, char *owners, size_t on) {
    char p[200];
    snprintf(p, sizeof(p), "%s/" STAND_MARK, dir);
    char *t = read_text(VFS_SD, p, 1024);
    module[0] = owners[0] = 0;
    if (!t) return false;
    for (const char *l = t; *l;) {
        const char *eol = strchr(l, '\n');
        size_t len = eol ? (size_t)(eol - l) : strlen(l);
        if (len > 7 && !strncmp(l, "module=", 7)) snprintf(module, mn, "%.*s", (int)(len - 7), l + 7);
        else if (len > 6 && !strncmp(l, "owner=", 6) && strlen(owners) + len < on)
            snprintf(owners + strlen(owners), on - strlen(owners), "%.*s\n", (int)(len - 6), l + 6);
        l = eol ? eol + 1 : l + len;
    }
    free(t);
    return module[0] != 0;
}

static bool owner_in(const char *owners, const char *owner) {
    size_t n = strlen(owner);
    for (const char *l = owners; *l; l = strchr(l, '\n') ? strchr(l, '\n') + 1 : l + strlen(l))
        if (!strncmp(l, owner, n) && l[n] == '\n') return true;
    return false;
}

static void owner_drop(char *owners, const char *owner) {
    char kept[256] = "";
    size_t n = strlen(owner);
    for (const char *l = owners; *l;) {
        const char *eol = strchr(l, '\n');
        size_t len = eol ? (size_t)(eol - l) : strlen(l);
        if (len && !(len == n && !strncmp(l, owner, n)) && strlen(kept) + len + 2 < sizeof(kept))
            snprintf(kept + strlen(kept), sizeof(kept) - strlen(kept), "%.*s\n", (int)len, l);
        l = eol ? eol + 1 : l + len;
    }
    strcpy(owners, kept);
}

static void remove_module(const char *dir, const char *module) {
    char p[200], folder[176];
    snprintf(folder, sizeof(folder), "%s/exefs", dir);
    snprintf(p, sizeof(p), "%s/%s", folder, module);
    bool d = false;
    if (pvfs_stat(VFS_SD, p, &d, NULL) == 0 && !d) pvfs_delete(VFS_SD, p);
    VfsEntry *e = NULL;
    int count = 0;
    if (pvfs_list(VFS_SD, folder, &e, &count) == 0 && !count) pvfs_rmtree(VFS_SD, folder);
    free(e);
}

static bool mark_write(const char *dir, const char *module, const char *owners) {
    char text[400], p[200];
    size_t k = (size_t)snprintf(text, sizeof(text), "module=%s\n", module);
    for (const char *l = owners; *l && k < sizeof(text);) {
        const char *eol = strchr(l, '\n');
        size_t len = eol ? (size_t)(eol - l) : strlen(l);
        if (len) k += (size_t)snprintf(text + k, sizeof(text) - k, "owner=%.*s\n", (int)len, l);
        l = eol ? eol + 1 : l + len;
    }
    snprintf(p, sizeof(p), "%s/" STAND_MARK, dir);
    if (k >= sizeof(text)) return false;
    char *old = read_text(VFS_SD, p, 400);
    if (old) {
        const bool same = !strcmp(old, text);
        free(old);
        if (same) return true;
    }
    return write_text(VFS_SD, p, text);
}

/// 1 when the file at p already holds exactly these bytes.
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

static bool module_valid(const char *m) {
    return m && !strncmp(m, "subsdk", 6) && m[6] >= '0' && m[6] <= '9' && !m[7];
}

/* Module name recorded in the overlay's mark ("" when none). */
static void read_overlay_module(const char *dir, char *module, size_t mn) {
    char p[224];
    module[0] = 0;
    snprintf(p, sizeof(p), "%s/%s", dir, OVERLAY_MARK);
    char *t = read_text(VFS_SD, p, 512);
    if (!t) return;
    for (const char *l = t; *l;) {
        const char *eol = strchr(l, '\n');
        size_t len = eol ? (size_t)(eol - l) : strlen(l);
        if (len > 7 && !strncmp(l, "module=", 7)) snprintf(module, mn, "%.*s", (int)(len - 7), l + 7);
        l = eol ? eol + 1 : l + len;
    }
    free(t);
    if (!module_valid(module)) module[0] = 0;
}

unsigned exefs_loose_slots(const char *dir, const char *skip_a, const char *skip_b) {
    char folder[176];
    snprintf(folder, sizeof(folder), "%s/exefs", dir);
    VfsEntry *e = NULL;
    int count = 0;
    unsigned used = 0;
    if (pvfs_list(VFS_SD, folder, &e, &count) == 0) {
        for (int i = 0; i < count; i++) {
            if (e[i].is_dir) continue;
            const char *nm = e[i].name;
            if (strncmp(nm, "subsdk", 6) || nm[6] < '0' || nm[6] > '9') continue;
            const char *tail = nm + 7;
            if (*tail && strcmp(tail, ".stub")) continue;
            if ((skip_a && *skip_a && !strcmp(nm, skip_a)) || (skip_b && *skip_b && !strcmp(nm, skip_b))) continue;
            used |= 1u << (nm[6] - '0');
        }
    }
    free(e);
    return used;
}

bool exefs_file_has_magic(const char *path, const char *magic) {
    const size_t ml = magic ? strlen(magic) : 0;
    PVfsFile *f = ml ? pvfs_open(VFS_SD, path, false) : NULL;
    if (!f) return false;
    int64_t sz = pvfs_size(f);
    if (sz < (int64_t)ml || sz > (4 << 20)) {
        pvfs_close(f);
        return false;
    }
    uint8_t *buf = malloc((size_t)sz);
    size_t got = 0;
    const bool ok = buf && pvfs_read(f, 0, buf, (size_t)sz, &got) == 0 && got == (size_t)sz;
    pvfs_close(f);
    bool found = false;
    if (ok)
        for (size_t i = 0; i + ml <= got; i++)
            if (buf[i] == (uint8_t)magic[0] && !memcmp(buf + i, magic, ml)) {
                found = true;
                break;
            }
    free(buf);
    return found;
}

void exefs_drop_magic(const char *dir, const char *magic, const char *skip_a, const char *skip_b) {
    char folder[176];
    snprintf(folder, sizeof(folder), "%s/exefs", dir);
    VfsEntry *e = NULL;
    int count = 0;
    if (pvfs_list(VFS_SD, folder, &e, &count) != 0) {
        free(e);
        return;
    }
    for (int i = 0; i < count; i++) {
        const char *nm = e[i].name;
        if (e[i].is_dir || strncmp(nm, "subsdk", 6) || nm[6] < '0' || nm[6] > '9' || nm[7]) continue;
        if ((skip_a && *skip_a && !strcmp(nm, skip_a)) || (skip_b && *skip_b && !strcmp(nm, skip_b))) continue;
        char p[224];
        snprintf(p, sizeof(p), "%s/%s", folder, nm);
        if (exefs_file_has_magic(p, magic)) pvfs_delete(VFS_SD, p);
    }
    free(e);
}

/* All stand-in builds carry this marker; the per-game patch only changes data
 * after it, so this identifies our module in any slot and any build. */
#define STAND_MAGIC "NX2STANDIN-"

static bool stand_file_ours(const char *dir, const char *module) {
    if (!module_valid(module)) return false;
    char p[224];
    snprintf(p, sizeof(p), "%s/exefs/%s", dir, module);
    return exefs_file_has_magic(p, STAND_MAGIC);
}

static void drop_all(const char *dir, const char *module) {
    char p[200];
    remove_module(dir, module);
    snprintf(p, sizeof(p), "%s/" STAND_MARK, dir);
    bool d = false;
    if (pvfs_stat(VFS_SD, p, &d, NULL) == 0) pvfs_delete(VFS_SD, p);
}

bool stand_marked(const char *dir) {
    char module[16], owners[256];
    return mark_read(dir, module, sizeof(module), owners, sizeof(owners));
}

void stand_clear(const char *dir, const char *owner) {
    char module[16], owners[256];
    if (!mark_read(dir, module, sizeof(module), owners, sizeof(owners))) {
        exefs_drop_magic(dir, STAND_MAGIC, NULL, NULL); /* strays left without a mark */
        return;
    }
    if (!owner_in(owners, owner)) return;
    owner_drop(owners, owner);
    if (owners[0] && mark_write(dir, module, owners)) {
        exefs_drop_magic(dir, STAND_MAGIC, module, NULL);
        return;
    }
    drop_all(dir, module);
    exefs_drop_magic(dir, STAND_MAGIC, NULL, NULL);
    app_log("stand-in: %s/exefs/%s removed", dir, module);
}

bool stand_apply(const char *dir, const uint8_t *game, size_t gn, const uint8_t *run, size_t rn, unsigned used_slots,
                 const char *owner, const char *lang, const char *temp_dir, const char *saves_dir, uint64_t saves_title) {
    char names[400];
    /* META flag bit 0 is set on a 64-bit (AArch64) program. The stand-in module
     * is a 64-bit NSO: a 32-bit game's process can't load it, so nothing is put
     * in (a picked language included, it keeps the console's own language). */
    const bool wide = gn >= 0x10 && (game[0x0c] & 1);
    int missing = wide ? stand_missing(game, gn, run, rn, names, sizeof(names)) : 0;
    /* A picked language needs the module in the game even when the game may
     * open every service it asks for: answering "this language" is a thing only
     * a module inside the process can do. */
    const bool want_lang = wide && lang && lang[0];
    const bool want_temp = wide && temp_dir && temp_dir[0];
    const bool want_saves = wide && saves_dir && saves_dir[0];
    if (!wide && lang && lang[0])
        app_log("stand-in: %s: 32-bit game, the 64-bit stand-in (and its language slot) is left out", dir);
    if (!wide && temp_dir && temp_dir[0])
        app_log("stand-in: %s: 32-bit game, temporary storage cannot be served by the 64-bit stand-in", dir);
    if (!wide && saves_dir && saves_dir[0])
        app_log("stand-in: %s: 32-bit game, saves stay swapped with the title's (the 64-bit stand-in can't run)", dir);
    /* Slots taken by the game itself (exefs.nsp), by loose files already in
     * exefs/ (another mod's subsdkN, a .stub, a copy left from the previous
     * game in this folder), and by the overlay's recorded slot. Our own
     * marked stand-in file is excluded so it never blocks itself. */
    char module[16] = "", owners[256] = "";
    bool had = mark_read(dir, module, sizeof(module), owners, sizeof(owners)) && module_valid(module);
    if (!had) module[0] = owners[0] = 0;
    /* The recorded module only belongs to us while the file still holds one
     * of our builds; a foreign file with the same name counts as occupied. */
    const bool had_ours = had && stand_file_ours(dir, module);
    char ov_mod[16];
    read_overlay_module(dir, ov_mod, sizeof(ov_mod));
    /* Remove every other stand-in copy in this folder first (older slot,
     * older build, another game's leftover). They are all our own module,
     * and once a game has native subsdk modules in low slots, even one stray
     * loose subsdkN replaces the game's own module of that name and stops
     * it from starting. */
    exefs_drop_magic(dir, STAND_MAGIC, had_ours ? module : NULL, ov_mod);
    const unsigned native = used_slots & 0x3ffu;
    const unsigned loose = exefs_loose_slots(dir, had_ours ? module : "", ov_mod);
    unsigned busy = native | loose;
    if (ov_mod[0]) busy |= 1u << (ov_mod[6] - '0');
    int slot = 9;
    while (slot >= 0 && (busy >> slot & 1)) slot--;
    if ((!missing && !want_lang && !want_saves && !want_temp) || slot < 0) {
        if ((missing || want_saves || want_temp) && slot < 0)
            app_log("stand-in: %s: no free module slot (native=0x%03x loose=0x%03x overlay=%s)", dir, native, loose,
                    ov_mod[0] ? ov_mod : "none");
        stand_clear(dir, owner);
        return false;
    }
    char want[16], folder[176], p[200];
    snprintf(want, sizeof(want), "subsdk%d", slot);
    if (had && strcmp(module, want)) {
        if (had_ours) remove_module(dir, module);
        owners[0] = 0;
    }
    if (!had) owners[0] = 0;
    size_t n = 0;
    uint8_t *m = module_for(run, rn, want_lang ? lang : NULL, want_temp ? temp_dir : NULL,
                            want_saves ? saves_dir : NULL, want_saves ? saves_title : 0, &n);
    snprintf(folder, sizeof(folder), "%s/exefs", dir);
    snprintf(p, sizeof(p), "%s/%s", folder, want);
    /* Any stand-in copy in another slot would load beside this one; drop them. */
    exefs_drop_magic(dir, STAND_MAGIC, want, ov_mod);
    bool d = false, ok = m && mkdirs(VFS_SD, folder);
    bool same = false;
    if (ok && pvfs_stat(VFS_SD, p, &d, NULL) == 0) same = !d && same_bytes(p, m, n);
    if (ok && !same) {
        if (pvfs_stat(VFS_SD, p, &d, NULL) == 0) pvfs_delete(VFS_SD, p);
        PVfsFile *f = pvfs_create(VFS_SD, p, (int64_t)n) == 0 ? pvfs_open(VFS_SD, p, true) : NULL;
        ok = f && pvfs_write(f, 0, m, n) == 0 && pvfs_flush(f) == 0;
        if (f) pvfs_close(f);
    }
    free(m);
    if (!owner_in(owners, owner) && strlen(owners) + strlen(owner) + 2 < sizeof(owners))
        snprintf(owners + strlen(owners), sizeof(owners) - strlen(owners), "%s\n", owner);
    if (!ok || !mark_write(dir, want, owners)) {
        app_log("ERROR stand-in: %s could not be written: %s", p, pvfs_last_error());
        drop_all(dir, want);
        return false;
    }
    if (want_lang || want_temp || want_saves) {
        char what[460] = "";
        if (want_saves)
            snprintf(what + strlen(what), sizeof(what) - strlen(what), "saves on SD in %s", saves_dir);
        if (want_lang)
            snprintf(what + strlen(what), sizeof(what) - strlen(what), "%slanguage %s", what[0] ? ", " : "", lang);
        if (want_temp)
            snprintf(what + strlen(what), sizeof(what) - strlen(what), "%stemporary storage in %s/temp",
                     what[0] ? ", " : "", temp_dir);
        app_log("stand-in: %s/exefs/%s serves %s (%d service%s answered)", dir, want, what, missing,
                missing == 1 ? "" : "s");
    } else
        app_log("stand-in: %s/exefs/%s opens %d service%s the game may not open through kaiHEN: %s", dir, want, missing,
                missing == 1 ? "" : "s", names);
    return true;
}
