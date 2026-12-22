// Windows-only VFS/platform shim for reusing SeedSwap's dlc_game.c on the PC.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <time.h>

#include "platform.h"
#include "util.h"

struct VfsFile { HANDLE h; };

static char g_err[256] = "";

static void set_err(const char *what) {
    DWORD e = GetLastError();
    snprintf(g_err, sizeof(g_err), "%s (win32 %lu)", what, (unsigned long)e);
}

static wchar_t *wpath(const char *path) {
    int n = MultiByteToWideChar(CP_UTF8, 0, path, -1, NULL, 0);
    if (n <= 0) return NULL;
    wchar_t *w = malloc((size_t)n * sizeof(wchar_t));
    if (w) MultiByteToWideChar(CP_UTF8, 0, path, -1, w, n);
    return w;
}

int vfs_stat(VfsRoot r, const char *path, bool *is_dir, int64_t *size) {
    (void)r;
    wchar_t *w = wpath(path);
    if (!w) return -1;
    WIN32_FILE_ATTRIBUTE_DATA a;
    BOOL ok = GetFileAttributesExW(w, GetFileExInfoStandard, &a);
    if (!ok) { set_err(path); free(w); return -1; }
    if (is_dir) *is_dir = (a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    if (size) *size = ((int64_t)a.nFileSizeHigh << 32) | a.nFileSizeLow;
    free(w);
    return 0;
}

int vfs_list(VfsRoot r, const char *dir, VfsEntry **out, int *count) {
    (void)r;
    if (out) *out = NULL;
    if (count) *count = 0;
    char pat[4096];
    snprintf(pat, sizeof(pat), "%s%s*", dir, (dir[0] && dir[strlen(dir) - 1] != '/' && dir[strlen(dir) - 1] != '\\') ? "\\" : "");
    wchar_t *w = wpath(pat);
    if (!w) return -1;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(w, &fd);
    free(w);
    if (h == INVALID_HANDLE_VALUE) { set_err("list"); return -1; }
    VfsEntry *v = NULL;
    int n = 0, cap = 0;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        if (n == cap) {
            cap = cap ? cap * 2 : 32;
            VfsEntry *nv = realloc(v, (size_t)cap * sizeof(*v));
            if (!nv) { FindClose(h); free(v); return -1; }
            v = nv;
        }
        WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, v[n].name, sizeof(v[n].name), NULL, NULL);
        v[n].is_dir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        v[n].size = ((int64_t)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
        n++;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    if (out) *out = v; else free(v);
    if (count) *count = n;
    return 0;
}

int vfs_create(VfsRoot r, const char *path, int64_t size) {
    (void)r;
    wchar_t *w = wpath(path);
    if (!w) return -1;
    HANDLE h = CreateFileW(w, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    free(w);
    if (h == INVALID_HANDLE_VALUE) { set_err("create"); return -1; }
    if (size > 0) {
        LARGE_INTEGER li; li.QuadPart = size;
        if (!SetFilePointerEx(h, li, NULL, FILE_BEGIN) || !SetEndOfFile(h)) {
            set_err("set size"); CloseHandle(h); return -1;
        }
    }
    CloseHandle(h);
    return 0;
}

VfsFile *vfs_open(VfsRoot r, const char *path, bool write) {
    (void)r;
    wchar_t *w = wpath(path);
    if (!w) return NULL;
    HANDLE h = CreateFileW(w, write ? (GENERIC_READ | GENERIC_WRITE) : GENERIC_READ,
                           FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                           write ? OPEN_ALWAYS : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    free(w);
    if (h == INVALID_HANDLE_VALUE) { set_err(path); return NULL; }
    VfsFile *f = calloc(1, sizeof(*f));
    if (!f) { CloseHandle(h); return NULL; }
    f->h = h;
    return f;
}

int vfs_read(VfsFile *f, int64_t off, void *buf, size_t n, size_t *got) {
    if (got) *got = 0;
    if (!f || off < 0) return -1;
    LARGE_INTEGER li; li.QuadPart = off;
    DWORD done = 0;
    if (!SetFilePointerEx(f->h, li, NULL, FILE_BEGIN) ||
        !ReadFile(f->h, buf, (DWORD)n, &done, NULL)) {
        set_err("read"); return -1;
    }
    if (got) *got = done;
    return done == n ? 0 : (done == 0 ? 1 : 0);
}

int vfs_write(VfsFile *f, int64_t off, const void *buf, size_t n) {
    if (!f || off < 0) return -1;
    LARGE_INTEGER li; li.QuadPart = off;
    DWORD done = 0;
    if (!SetFilePointerEx(f->h, li, NULL, FILE_BEGIN) ||
        !WriteFile(f->h, buf, (DWORD)n, &done, NULL) || done != n) {
        set_err("write"); return -1;
    }
    return 0;
}

int vfs_flush(VfsFile *f) {
    if (!f) return -1;
    return FlushFileBuffers(f->h) ? 0 : -1;
}

int64_t vfs_size(VfsFile *f) {
    if (!f) return -1;
    LARGE_INTEGER li;
    return GetFileSizeEx(f->h, &li) ? li.QuadPart : -1;
}

void vfs_close(VfsFile *f) {
    if (!f) return;
    CloseHandle(f->h);
    free(f);
}

int vfs_mkdir(VfsRoot r, const char *path) {
    (void)r;
    wchar_t *w = wpath(path);
    if (!w) return -1;
    BOOL ok = CreateDirectoryW(w, NULL) || GetLastError() == ERROR_ALREADY_EXISTS;
    free(w);
    return ok ? 0 : -1;
}

int vfs_delete(VfsRoot r, const char *path) {
    (void)r;
    wchar_t *w = wpath(path);
    if (!w) return -1;
    BOOL ok = DeleteFileW(w);
    free(w);
    return ok ? 0 : -1;
}

static int rmtree_w(const wchar_t *w) {
    DWORD a = GetFileAttributesW(w);
    if (a == INVALID_FILE_ATTRIBUTES) return 0;
    if (!(a & FILE_ATTRIBUTE_DIRECTORY)) return DeleteFileW(w) ? 0 : -1;
    size_t len = wcslen(w) + 3;
    wchar_t *pat = calloc(len, sizeof(wchar_t));
    if (!pat) return -1;
    swprintf(pat, len, L"%ls\\*", w);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
            size_t nl = wcslen(w) + wcslen(fd.cFileName) + 2;
            wchar_t *child = calloc(nl, sizeof(wchar_t));
            if (!child) { FindClose(h); free(pat); return -1; }
            swprintf(child, nl, L"%ls\\%ls", w, fd.cFileName);
            rmtree_w(child);
            free(child);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    free(pat);
    return RemoveDirectoryW(w) ? 0 : -1;
}

int vfs_rmtree(VfsRoot r, const char *path) {
    (void)r;
    wchar_t *w = wpath(path);
    if (!w) return -1;
    int rc = rmtree_w(w);
    free(w);
    return rc;
}

int vfs_rename(VfsRoot r, const char *from, const char *to) {
    (void)r;
    wchar_t *a = wpath(from), *b = wpath(to);
    if (!a || !b) { free(a); free(b); return -1; }
    BOOL ok = MoveFileExW(a, b, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!ok) set_err("rename");
    free(a); free(b);
    return ok ? 0 : -1;
}

int64_t vfs_free_space(VfsRoot r) {
    (void)r;
    ULARGE_INTEGER avail, total, freeb;
    if (!GetDiskFreeSpaceExW(L".", &avail, &total, &freeb)) return -1;
    return (int64_t)avail.QuadPart;
}

void plat_set_free_bonus(int64_t bytes) { (void)bytes; }
int64_t plat_real_free_space(void) { return vfs_free_space(VFS_SD); }
const char *vfs_last_error(void) { return g_err; }

uint64_t plat_ms(void) { return (uint64_t)GetTickCount64(); }
void plat_sleep_ms(int ms) { Sleep((DWORD)ms); }

PlatThread *plat_thread_start(void (*fn)(void *), void *arg) { (void)fn; (void)arg; return NULL; }
void plat_thread_join(PlatThread *t) { (void)t; }
PlatSem *plat_sem_new(int count) { (void)count; return NULL; }
void plat_sem_wait(PlatSem *s) { (void)s; }
void plat_sem_post(PlatSem *s) { (void)s; }
void plat_sem_free(PlatSem *s) { (void)s; }

long zbic_decompress(const uint8_t *src, size_t src_size, uint8_t *dst, size_t dst_size) {
    (void)src; (void)src_size; (void)dst; (void)dst_size;
    return -1;
}

void seedmtp_note(const char *fmt, ...) { (void)fmt; }
bool plat_now(char *out, size_t n, bool compact) {
    time_t t = time(NULL);
    struct tm tm;
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    if (out && n) strftime(out, n, compact ? "%Y%m%d %H:%M:%S" : "%Y-%m-%d %H:%M:%S", &tm);
    return true;
}
bool nca_header_signed(const uint8_t *header) { (void)header; return false; }
int stbi_zlib_decode_noheader_buffer(char *obuffer, int olen, const char *ibuffer, int ilen) {
    (void)obuffer; (void)olen; (void)ibuffer; (void)ilen; return -1;
}
int stand_missing(const uint8_t *game, size_t gn, const uint8_t *run, size_t rn, char *names, size_t namesn) {
    (void)game; (void)gn; (void)run; (void)rn; (void)names; (void)namesn; return 0;
}
bool compat_image_key(const char *path, char out[17]) { (void)path; if (out) out[0] = 0; return false; }
void compat_rekey(const char *game_dir, const char *old_key, const char *new_key) {
    (void)game_dir; (void)old_key; (void)new_key;
}