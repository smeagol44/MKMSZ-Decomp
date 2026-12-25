#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
/* The few things that packages need from the file system, with the same
 * names on every system. */
#include <byward/soul.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
typedef struct {
    wchar_t text[1200];
} Path;

static bool wide(Path *out, const char *path)
{
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, out->text, 1200)) return false;
    for (wchar_t *p = out->text; *p; ++p)
        if (*p == '/') *p = '\\';
    return true;
}

static FILE *open_file(const char *path, const char *mode)
{
    Path p;
    return wide(&p, path) ? _wfopen(p.text, *mode == 'r' ? L"rb" : L"wb") : NULL;
}

static int kind(const char *path) /* 0 nothing, 1 a file, 2 a folder */
{
    Path p;
    const DWORD a = wide(&p, path) ? GetFileAttributesW(p.text) : INVALID_FILE_ATTRIBUTES;
    return a == INVALID_FILE_ATTRIBUTES ? 0 : a & FILE_ATTRIBUTE_REPARSE_POINT ? 0 : a & FILE_ATTRIBUTE_DIRECTORY ? 2 : 1;
}

static bool make_folder(const char *path)
{
    Path p;
    return wide(&p, path) && CreateDirectoryW(p.text, NULL);
}

static bool delete_one(const char *path, bool folder)
{
    Path p;
    return wide(&p, path) && (folder ? RemoveDirectoryW(p.text) : DeleteFileW(p.text));
}

bool soul_rename(const char *from, const char *to)
{
    Path a, b;
    return wide(&a, from) && wide(&b, to) && MoveFileExW(a.text, b.text, MOVEFILE_REPLACE_EXISTING);
}

typedef struct {
    HANDLE handle;
    WIN32_FIND_DATAW data;
    bool first;
    char name[800];
} Folder;

static bool open_folder(Folder *f, const char *path)
{
    char all[1100];
    Path p;
    if (snprintf(all, sizeof all, "%s/*", path) >= (int)sizeof all || !wide(&p, all)) return false;
    f->handle = FindFirstFileW(p.text, &f->data);
    f->first = true;
    return f->handle != INVALID_HANDLE_VALUE;
}

static const char *next_name(Folder *f)
{
    if (!f->first && !FindNextFileW(f->handle, &f->data)) return NULL;
    f->first = false;
    return WideCharToMultiByte(CP_UTF8, 0, f->data.cFileName, -1, f->name, sizeof f->name, NULL, NULL) ? f->name : "";
}

static void close_folder(Folder *f)
{
    FindClose(f->handle);
}
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

static FILE *open_file(const char *path, const char *mode)
{
    return fopen(path, mode);
}

static int kind(const char *path)
{
    struct stat s;
    return lstat(path, &s) ? 0 : S_ISREG(s.st_mode) ? 1 : S_ISDIR(s.st_mode) ? 2 : 0;
}

static bool make_folder(const char *path)
{
    return !mkdir(path, 0777);
}

static bool delete_one(const char *path, bool folder)
{
    return !(folder ? rmdir(path) : unlink(path));
}

bool soul_rename(const char *from, const char *to)
{
    return !rename(from, to);
}

typedef struct {
    DIR *handle;
} Folder;

static bool open_folder(Folder *f, const char *path)
{
    return (f->handle = opendir(path)) != NULL;
}

static const char *next_name(Folder *f)
{
    const struct dirent *d = readdir(f->handle);
    return d ? d->d_name : NULL;
}

static void close_folder(Folder *f)
{
    closedir(f->handle);
}
#endif

uint8_t *soul_load(const char *path, size_t most, size_t *size)
{
    FILE *f = kind(path) == 1 ? open_file(path, "rb") : NULL;
    uint8_t *data = NULL;
    *size = 0;
    if (!f) return NULL;
    if (!fseek(f, 0, SEEK_END)) {
        const long end = ftell(f);
        if (end >= 0 && (size_t)end <= most && !fseek(f, 0, SEEK_SET) && (data = malloc((size_t)end + 1))) {
            if (fread(data, 1, (size_t)end, f) == (size_t)end) {
                data[end] = 0;
                *size = (size_t)end;
            } else {
                free(data);
                data = NULL;
            }
        }
    }
    fclose(f);
    return data;
}

bool soul_save(const char *path, const void *data, size_t size)
{
    FILE *f = open_file(path, "wb");
    if (!f) return false;
    const bool good = fwrite(data, 1, size, f) == size;
    return !fclose(f) && good;
}

bool soul_folder(const char *path)
{
    char part[1024];
    const size_t size = strlen(path);
    if (!size || size >= sizeof part) return false;
    memcpy(part, path, size + 1);
    for (size_t i = 1; i <= size; ++i) {
        if (part[i] && part[i] != '/' && part[i] != '\\') continue;
        const char old = part[i];
        part[i] = 0;
        if (part[i - 1] != ':' && part[i - 1] != '/' && part[i - 1] != '\\') make_folder(part);
        part[i] = old;
    }
    return kind(path) != 1;
}

static bool walk(const char *root, const char *below, bool deep, SoulVisit visit, void *context, int depth)
{
    char path[1024], name[1024];
    Folder f;
    if (depth > 8 || snprintf(path, sizeof path, "%s%s%s", root, *below ? "/" : "", below) >= (int)sizeof path || !open_folder(&f, path)) return false;
    bool good = true;
    for (const char *n; good && (n = next_name(&f));) {
        if (!strcmp(n, ".") || !strcmp(n, "..")) continue;
        if (snprintf(name, sizeof name, "%s%s%s", below, *below ? "/" : "", n) >= (int)sizeof name ||
            snprintf(path, sizeof path, "%s/%s", root, name) >= (int)sizeof path) {
            good = false;
            break;
        }
        const int what = kind(path);
        if (what == 2 && deep) good = walk(root, name, deep, visit, context, depth + 1);
        if (what && visit) visit(context, name, what == 2);
    }
    close_folder(&f);
    return good;
}

bool soul_list(const char *path, bool deep, SoulVisit visit, void *context)
{
    return walk(path, "", deep, visit, context, 0);
}

typedef struct {
    const char *root;
    bool good;
} Removal;

static void remove_one(void *context, const char *name, bool folder)
{
    Removal *r = context;
    char path[1024];
    if (snprintf(path, sizeof path, "%s/%s", r->root, name) >= (int)sizeof path || !delete_one(path, folder)) r->good = false;
}

/* The listing names what a folder holds before the folder. Links are neither
 * followed nor removed, so a folder with one stays. */
bool soul_remove(const char *path)
{
    char manifest[1024];
    const size_t size = strlen(path), ending = strlen(SOUL_ENDING);
    if (size > ending && !strcmp(path + size - ending, SOUL_ENDING) && kind(path) == 1) return delete_one(path, false);
    if (snprintf(manifest, sizeof manifest, "%s/" SOUL_MANIFEST, path) >= (int)sizeof manifest || kind(manifest) != 1) return false;
    Removal r = {path, true};
    return soul_list(path, true, remove_one, &r) && r.good && delete_one(path, true);
}
