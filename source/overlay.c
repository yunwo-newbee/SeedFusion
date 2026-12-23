// SPDX-License-Identifier: GPL-2.0-only
#include "overlay.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "stand.h"
#include "vfs_raw.h"

extern const uint8_t seedfusion_overlay_nso[], seedfusion_overlay_nso_end[];

#define OVERLAY_MARK "cheat-overlay.seedswap"
#define OVERLAY_PLUGIN_INI "/kaihen/config/overlay.ini"

typedef struct {
    const char *label;
    uint32_t mask;
} OverlayHotkey;

/* Must match the button bits in libinject's ounce_overlay.h. */
static const OverlayHotkey kHotkeys[] = {
    {"L + ↓",     (1u << 6) | (1u << 15)},
    {"ZL + ↓",    (1u << 8) | (1u << 15)},
    {"ZL + ZR",   (1u << 8) | (1u << 9)},
    {"L + R + ↓", (1u << 6) | (1u << 7) | (1u << 15)},
    {"L + R",     (1u << 6) | (1u << 7)},
};
#define HOTKEY_COUNT ((int)(sizeof(kHotkeys) / sizeof(kHotkeys[0])))

bool overlay_enabled(void) {
    char *t = read_text(VFS_SD, CONFIG_INI, 64 * 1024);
    char v[16] = "";
    bool on = !t || !ini_get(t, "cheat_overlay", v, sizeof(v)) || strcmp(v, "0");
    free(t);
    return on;
}

static bool config_write_key(const char *key, const char *value) {
    char *t = read_text(VFS_SD, CONFIG_INI, 64 * 1024);
    ini_text_set(&t, key, value);
    bool ok = t && write_text(VFS_SD, CONFIG_INI, t);
    if (!ok) app_log("ERROR config.ini %s not written: %s", key, vfs_last_error());
    free(t);
    return ok;
}

bool overlay_set_enabled(bool on) {
    if (!config_write_key("cheat_overlay", on ? "1" : "0")) return false;
    app_log("cheat overlay: %s", on ? "on" : "off");
    return true;
}

int overlay_hotkey_count(void) { return HOTKEY_COUNT; }

const char *overlay_hotkey_label(int index) {
    if (index < 0 || index >= HOTKEY_COUNT) index = 0;
    return kHotkeys[index].label;
}

uint32_t overlay_hotkey_mask(int index) {
    if (index < 0 || index >= HOTKEY_COUNT) index = 0;
    return kHotkeys[index].mask;
}

uint32_t overlay_current_hotkey_mask(void) {
    char *t = read_text(VFS_SD, OVERLAY_PLUGIN_INI, 4096);
    char v[24] = "";
    uint32_t mask = 0;
    if (t && ini_get(t, "key_combo", v, sizeof(v)))
        mask = (uint32_t)strtoul(v, NULL, 0);
    free(t);
    return mask;
}

int overlay_hotkey_index(void) {
    uint32_t mask = overlay_current_hotkey_mask();
    for (int i = 0; mask && i < HOTKEY_COUNT; i++)
        if (kHotkeys[i].mask == mask) return i;
    char *t = read_text(VFS_SD, CONFIG_INI, 64 * 1024);
    char v[16] = "";
    int idx = t && ini_get(t, "cheat_hotkey", v, sizeof(v)) ? atoi(v) : 0;
    free(t);
    if (idx < 0 || idx >= HOTKEY_COUNT) idx = 0;
    return idx;
}

bool overlay_set_hotkey_index(int index) {
    if (index < 0 || index >= HOTKEY_COUNT) return false;
    char val[16];
    snprintf(val, sizeof(val), "%d", index);
    if (!config_write_key("cheat_hotkey", val)) return false;

    mkdirs(VFS_SD, "/kaihen/config");
    char *t = read_text(VFS_SD, OVERLAY_PLUGIN_INI, 16 * 1024);
    char mask[24];
    snprintf(mask, sizeof(mask), "%u", (unsigned)kHotkeys[index].mask);
    ini_text_set(&t, "key_combo", mask);
    bool ok = t && write_text(VFS_SD, OVERLAY_PLUGIN_INI, t);
    free(t);
    if (!ok) {
        app_log("ERROR cheat overlay: %s not written: %s", OVERLAY_PLUGIN_INI, vfs_last_error());
        return false;
    }
    app_log("cheat overlay: hotkey %s (mask 0x%x)", kHotkeys[index].label, (unsigned)kHotkeys[index].mask);
    return true;
}

void overlay_format_combo(uint32_t mask, char *out, size_t n) {
    if (!out || !n) return;
    out[0] = 0;
    if (!mask) {
        snprintf(out, n, "%s", kHotkeys[0].label);
        return;
    }
    static const struct { uint32_t bit; const char *name; } kB[] = {
        {1u << 6, "L"}, {1u << 7, "R"}, {1u << 8, "ZL"}, {1u << 9, "ZR"},
        {1u << 4, "LS"}, {1u << 5, "RS"}, {1u << 0, "A"}, {1u << 1, "B"},
        {1u << 2, "X"}, {1u << 3, "Y"}, {1u << 10, "+"}, {1u << 11, "-"},
        {1u << 13, "↑"}, {1u << 15, "↓"}, {1u << 12, "←"}, {1u << 14, "→"},
    };
    size_t used = 0;
    for (int i = 0; i < (int)(sizeof(kB) / sizeof(kB[0])) && used + 1 < n; i++) {
        if (mask & kB[i].bit) {
            int w = snprintf(out + used, n - used, "%s%s", used ? " + " : "", kB[i].name);
            if (w > 0) used += (size_t)w;
            if (used >= n) { out[n - 1] = 0; break; }
        }
    }
    if (!out[0]) snprintf(out, n, "%s", kHotkeys[0].label);
}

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

/* The stand-in takes the highest free module slot. The overlay always takes
 * the next free one below it, so a later language/temporary-storage switch
 * can add or move the stand-in without ever colliding with the overlay. */
static int pick_overlay_slot(unsigned used_slots) {
    int top = -1, second = -1;
    for (int s = 9; s >= 0; s--) {
        if (used_slots >> s & 1u) continue;
        if (top < 0) top = s;
        else { second = s; break; }
    }
    return second;
}

void overlay_clear(const char *dir) {
    char old[16], p[224];
    read_mark(dir, OVERLAY_MARK, old, sizeof(old));
    if (old[0]) {
        char stand[16];
        read_mark(dir, STAND_MARK, stand, sizeof(stand));
        if (!stand[0] || strcmp(old, stand))
            delete_module(dir, old);
        snprintf(p, sizeof(p), "%s/%s", dir, OVERLAY_MARK);
        bool d = false;
        if (pvfs_stat(VFS_SD, p, &d, NULL) == 0 && !d) pvfs_delete(VFS_SD, p);
    }
}

bool overlay_apply(const char *dir, unsigned used_slots, bool wide) {
    if (!overlay_enabled()) {
        overlay_clear(dir);
        return false;
    }
    if (!wide) {
        char old[16];
        read_mark(dir, OVERLAY_MARK, old, sizeof(old));
        if (old[0]) app_log("cheat overlay: %s: removed (32-bit game cannot load the 64-bit module)", dir);
        overlay_clear(dir);
        return false;
    }
    const int slot = pick_overlay_slot(used_slots);
    if (slot < 0) {
        overlay_clear(dir);
        app_log("cheat overlay: %s: no free module slot left (stand-in keeps the last one)", dir);
        return false;
    }

    char want[16], old[16], stand[16], folder[192], path[224], mark[224];
    snprintf(want, sizeof(want), "subsdk%d", slot);
    read_mark(dir, OVERLAY_MARK, old, sizeof(old));
    read_mark(dir, STAND_MARK, stand, sizeof(stand));
    snprintf(folder, sizeof(folder), "%s/exefs", dir);
    snprintf(path, sizeof(path), "%s/%s", folder, want);
    snprintf(mark, sizeof(mark), "%s/%s", dir, OVERLAY_MARK);

    /* Move our own old slot out of the way unless the stand-in reused it. */
    if (old[0] && strcmp(old, want)) {
        if (!stand[0] || strcmp(old, stand))
            delete_module(dir, old);
        bool d = false;
        if (pvfs_stat(VFS_SD, mark, &d, NULL) == 0 && !d) pvfs_delete(VFS_SD, mark);
    }

    const uint8_t *blob = seedfusion_overlay_nso;
    const size_t n = (size_t)(seedfusion_overlay_nso_end - blob);
    bool d = false;
    bool same = pvfs_stat(VFS_SD, path, &d, NULL) == 0 && !d && same_bytes(path, blob, n);
    bool ok = mkdirs(VFS_SD, folder);
    if (ok && !same) {
        if (pvfs_stat(VFS_SD, path, &d, NULL) == 0 && !d) pvfs_delete(VFS_SD, path);
        PVfsFile *f = pvfs_create(VFS_SD, path, (int64_t)n) == 0 ? pvfs_open(VFS_SD, path, true) : NULL;
        ok = f && pvfs_write(f, 0, blob, n) == 0 && pvfs_flush(f) == 0;
        if (f) pvfs_close(f);
    }
    char text[48];
    snprintf(text, sizeof(text), "module=%s\n", want);
    if (ok) ok = write_text(VFS_SD, mark, text);
    if (!ok) {
        if (pvfs_stat(VFS_SD, path, &d, NULL) == 0 && !d) pvfs_delete(VFS_SD, path);
        if (pvfs_stat(VFS_SD, mark, &d, NULL) == 0 && !d) pvfs_delete(VFS_SD, mark);
        app_log("ERROR cheat overlay: %s could not be written: %s", path, pvfs_last_error());
        return false;
    }
    if (!same)
        app_log("cheat overlay: %s installed (libinject + Cheat Engine, %u bytes)", path, (unsigned)n);
    return true;
}