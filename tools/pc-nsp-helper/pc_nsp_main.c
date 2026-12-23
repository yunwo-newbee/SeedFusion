// PC helper: convert an encrypted NS1 dump (.nsp/.nsz/.xci/.xcz) into a SeedFusion games/<id> folder.
// Reuses SeedSwap's own C conversion pipeline (convert.c / pkg.c / ncz.c / fixes.c ...).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

#include "platform.h"
#include "util.h"
#include "convert.h"
#include "model.h"
#include "nsp.h"
#include "nup.h"
#include "fixes.h"
#include "dumpcheck.h"
#include "klfs.h"


int64_t version_code_from_text(const char *text) {
    const char *last = strrchr(text, ' ');
    if (last) text = last + 1;
    if (*text == 'v' || *text == 'V') text++;
    if (!*text) return -1;
    int64_t value = 0;
    for (const char *p = text; *p; p++) {
        if (*p < '0' || *p > '9' || value > INT64_MAX / 16) return -1;
        value = value * 10 + (*p - '0');
    }
    return value;
}
DlcVerdict dlc_judge(const DlcPack *pack, const DlcPack *others, int n, char *msg, size_t msgn) {
    (void)pack; (void)others; (void)n;
    if (msg && msgn) msg[0] = 0;
    return DLC_OK;
}
bool npdm_acid_signed(const uint8_t *npdm, size_t n) { (void)npdm; (void)n; return 0; }
unsigned npdm_acid_key_bits(const uint8_t *npdm, size_t n) { (void)npdm; (void)n; return 0; }
bool klfs_split(const char *path) { (void)path; return false; }
void vfs_stream_keep(const char *path) { (void)path; }
bool lib_name_ok(const char *s) {
    if (!s || !s[0]) return false;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        if (*p < 0x20 || *p == 0x7f) return false;
    return true;
}
const char *lib_console_name(uint64_t id) { (void)id; return ""; }
VersionRelation lib_version_relation(const Game *g, int64_t candidate) {
    (void)g; (void)candidate; return VER_UNKNOWN;
}
const Host *lib_host(const Library *L) {
    (void)L;
    static Host h;
    static bool init;
    if (!init) { snprintf(h.name, sizeof(h.name), "%s", "宿主"); init = true; }
    return &h;
}
const Host *lib_game_host(const Library *L, const Game *g) { (void)L; (void)g; return NULL; }
uint64_t lib_host_program(const Library *L) { (void)L; return 0; }
void mods_forget(const char *gdir) { (void)gdir; }
bool saves_backup_now(Library *L, const char *why, ProgressFn cb, char *err, size_t errn) {
    (void)L; (void)why; (void)cb; (void)err; (void)errn; return true;
}
bool compat_patcher_present(void) { return false; }
bool compat_run(const char *exefs, const char *gdir, uint64_t tid, bool allow, CompatInfo *info, ProgressFn cb,
                char *err, size_t errn) {
    (void)exefs; (void)gdir; (void)tid; (void)allow; (void)info; (void)cb;
    if (err && errn) snprintf(err, errn, "not available on PC");
    return false;
}

static char *utf8(wchar_t *w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    if (n <= 0) return NULL;
    char *s = malloc((size_t)n);
    if (s) WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL);
    return s;
}

static bool ensure_dir(const char *path) {
    int n = MultiByteToWideChar(CP_UTF8, 0, path, -1, NULL, 0);
    if (n <= 0) return false;
    wchar_t *buf = malloc((size_t)n * sizeof(wchar_t));
    if (!buf) return false;
    MultiByteToWideChar(CP_UTF8, 0, path, -1, buf, n);
    for (wchar_t *p = buf; *p; p++) {
        if (*p != L'/' && *p != L'\\') continue;
        wchar_t save = *p; *p = 0;
        if (buf[0] && !(wcslen(buf) == 2 && buf[1] == L':')) CreateDirectoryW(buf, NULL);
        *p = save;
    }
    BOOL ok = CreateDirectoryW(buf, NULL) || GetLastError() == ERROR_ALREADY_EXISTS;
    free(buf);
    return ok != 0;
}

static bool chdir_utf8(const char *path) {
    int n = MultiByteToWideChar(CP_UTF8, 0, path, -1, NULL, 0);
    if (n <= 0) return false;
    wchar_t *buf = malloc((size_t)n * sizeof(wchar_t));
    if (!buf) return false;
    MultiByteToWideChar(CP_UTF8, 0, path, -1, buf, n);
    BOOL ok = SetCurrentDirectoryW(buf);
    free(buf);
    return ok != 0;
}

static bool progress(float frac, const char *text) {
    printf("PROGRESS %d %s\n", frac < 0 ? -1 : (int)(frac * 100.0f + 0.5f), text ? text : "");
    fflush(stdout);
    return true;
}

int wmain(int argc, wchar_t **argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: SeedFusion-NSP-Tool.exe <dump.nsp|nsz|xci|xcz> <out_root> <prod.keys> [program_index|--list]\n");
        return 2;
    }
    char *dump = utf8(argv[1]);
    char *out_root = utf8(argv[2]);
    char *keys = utf8(argv[3]);
    if (!dump || !out_root || !keys) { fprintf(stderr, "cannot decode arguments\n"); return 2; }
    bool list_only = argc >= 5 && !wcscmp(argv[4], L"--list");
    int want = 0;
    if (argc >= 5 && !list_only) want = _wtoi(argv[4]);

    size_t rl = strlen(out_root);
    while (rl > 1 && (out_root[rl - 1] == '/' || out_root[rl - 1] == '\\')) out_root[--rl] = 0;
    ss_paths_set(out_root, out_root);
    char games_dir[1024];
    snprintf(games_dir, sizeof(games_dir), "%s/games", out_root);
    if (!list_only && !ensure_dir(games_dir)) { fprintf(stderr, "cannot create %s\n", games_dir); return 2; }
    chdir_utf8(out_root);

    Library L;
    memset(&L, 0, sizeof(L));
    convert_set_dst(VFS_SD);
    ConvertPlan plan;
    char err[800] = "";
    if (!convert_plan(&L, dump, "", keys, &plan, err, sizeof(err))) {
        printf("CONVERT_ERR %s\n", err[0] ? err : "cannot read the dump");
        fflush(stdout);
        return 1;
    }
    for (int i = 0; i < plan.count; i++) {
        ConvertProgram *c = &plan.programs[i];
        printf("PROGRAM %d %016llx %u %s\\n", i, (unsigned long long)c->program_id, c->with_update ? plan.update_version : plan.base_version, c->name);
    }
    if (plan.has_update) printf("UPDATE v%u\n", plan.update_version);
    fflush(stdout);
    if (list_only) return 0;
    if (want < 0 || want >= plan.count) {
        printf("CONVERT_ERR program index %d out of range (%d programs)\n", want, plan.count);
        return 1;
    }
    ConvertResult res;
    bool ok = convert_run(&L, &plan, want, true, keys, progress, &res, err, sizeof(err));
    if (!ok) {
        printf("CONVERT_ERR %s\n", err[0] ? err : "conversion failed");
        fflush(stdout);
        free(dump); free(out_root); free(keys);
        return 1;
    }
    printf("CONVERT_OK\t%s\t%s\t%s\t%lld\t%llu\t%d\t%d\t%s\t%s\n", res.id, res.name, res.version,
           (long long)res.version_code, (unsigned long long)res.romfs_size, res.fixes_applied, res.fixes_failed,
           res.warnings, res.fixes);
    if (res.warnings[0]) printf("WARNINGS %s\n", res.warnings);
    if (res.fixes[0]) printf("FIXES %s\n", res.fixes);
    fflush(stdout);
    free(dump); free(out_root); free(keys);
    return 0;
}




