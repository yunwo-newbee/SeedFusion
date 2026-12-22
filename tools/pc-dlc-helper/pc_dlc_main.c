// PC helper: append bundled .nup add-on content into a SeedFusion PC-converted game folder.
// Built with -municode so Windows paths (including Chinese ones) arrive as UTF-16 in wmain.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "platform.h"
#include "util.h"
#include "dlc_game.h"
#include "dumpcheck.h"
#include "nup.h"
#include "nsofile.h"

DlcVerdict dlc_judge(const DlcPack *pack, const DlcPack *others, int n, char *msg, size_t msgn) {
    (void)pack; (void)others; (void)n;
    if (msg && msgn) msg[0] = 0;
    return DLC_OK;
}

int npdm_acid_signed(const uint8_t *npdm, size_t n) { (void)npdm; (void)n; return 0; }
int npdm_acid_key_bits(const uint8_t *npdm, size_t n) { (void)npdm; (void)n; return 0; }

static int nca_stub(const uint8_t *data, size_t size, int64_t off, void *buf, size_t n) {
    (void)data; (void)size; (void)off; (void)buf; (void)n; return -1;
}

static bool progress(float frac, const char *text) {
    printf("PROGRESS %d %s\n", (int)(frac * 100.0f + 0.5f), text ? text : "");
    fflush(stdout);
    return true;
}

static char *utf8(wchar_t *w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    if (n <= 0) return NULL;
    char *s = malloc((size_t)n);
    if (s) WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL);
    return s;
}

int wmain(int argc, wchar_t **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: SeedFusion-DLC-Tool.exe <game_dir> <file.nup>\n");
        return 2;
    }
    char *game_dir = utf8(argv[1]);
    char *nup_path = utf8(argv[2]);
    if (!game_dir || !nup_path) {
        fprintf(stderr, "cannot decode the path arguments\n");
        free(game_dir); free(nup_path);
        return 2;
    }
    char ini_path[4096];
    snprintf(ini_path, sizeof(ini_path), "%s/game.ini", game_dir);
    char *ini = read_text(VFS_SD, ini_path, GAME_INI_MAX);
    if (!ini) {
        fprintf(stderr, "cannot read %s\n", ini_path);
        return 2;
    }
    char tid_hex[64] = "", ver_text[64] = "";
    if (!ini_get(ini, "title_id", tid_hex, sizeof(tid_hex)) || !tid_hex[0]) {
        fprintf(stderr, "game.ini has no title_id\n");
        free(ini);
        return 2;
    }
    uint64_t program_id = strtoull(tid_hex, NULL, 16);
    ini_get(ini, "version_code", ver_text, sizeof(ver_text));
    int64_t version_code = ver_text[0] ? strtoll(ver_text, NULL, 10) : -1;
    free(ini);

    VfsFile *nf = vfs_open(VFS_SD, nup_path, false);
    if (!nf) {
        fprintf(stderr, "cannot open %s\n", nup_path);
        return 2;
    }
    vfs_close(nf);

    DlcResult res;
    char err[600] = "";
    const char *nup_list[1] = { nup_path };
    bool ok = dlc_add_many(nup_list, 1, "", game_dir, game_dir, program_id, version_code, NULL, 0,
                           progress, &res, err, sizeof(err));
    if (!ok) {
        fprintf(stderr, "DLC_ERR %s\n", err[0] ? err : "unknown error");
        return 1;
    }
    printf("DLC_OK %s %s %d %lld %d %s\n", res.title_id, res.name, res.index, (long long)res.tail_bytes,
           res.changed, res.mount_name);
    fflush(stdout);
    return 0;
}