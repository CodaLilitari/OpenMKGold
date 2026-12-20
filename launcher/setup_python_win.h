/* CPython fallbacks for the Windows launcher. Discovery never runs a candidate.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_SETUP_PYTHON_WIN_H
#define MKG_SETUP_PYTHON_WIN_H
#ifdef _WIN32

#include <wchar.h>

enum { PY_PATH_CHARS = 4096, PY_MAX_LOCATIONS = 64 };
typedef struct {
    struct { wchar_t *path; unsigned rank; } items[PY_MAX_LOCATIONS];
    size_t count;
} win_py_list;

/* Tags such as 3.15, 3.14-32 and directory names such as Python313 are
 * ordering hints only. The launcher checks the actual interpreter version. */
static unsigned win_py_rank(const wchar_t *tag, unsigned group) {
    unsigned minor = 0;
    if (*tag == L'3') {
        tag++;
        if (*tag == L'.') tag++;
        while (*tag >= L'0' && *tag <= L'9' && minor < 100)
            minor = 10 * minor + (unsigned)(*tag++ - L'0');
    }
    return group * 1000 + minor;
}

static void win_py_add(win_py_list *list, const wchar_t *path, unsigned rank) {
    /* Only absolute local executable paths, never a command line or shortcut. */
    size_t len = wcslen(path);
    if (len < 8 || path[1] != L':' || (path[2] != L'\\' && path[2] != L'/') ||
        _wcsicmp(path + len - 4, L".exe") || list->count == PY_MAX_LOCATIONS) return;
    DWORD attrs = GetFileAttributesW(path);
    if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_DIRECTORY)) return;
    for (size_t i = 0; i < list->count; i++)
        if (CompareStringOrdinal(path, -1, list->items[i].path, -1, TRUE) == CSTR_EQUAL) return;
    wchar_t *copy = _wcsdup(path);
    if (!copy) return;
    size_t i = list->count++;
    while (i && list->items[i - 1].rank < rank) {
        list->items[i] = list->items[i - 1];
        i--;
    }
    list->items[i].path = copy;
    list->items[i].rank = rank;
}

/* PEP 514. Open InstallPath in the same view as its parent, preferring
 * ExecutablePath to the default directory's python.exe for each tag. */
static void win_py_registry(win_py_list *list, HKEY hive, REGSAM view, unsigned group) {
    HKEY base;
    if (RegOpenKeyExW(hive, L"Software\\Python\\PythonCore", 0, KEY_READ | view, &base)) return;
    for (DWORD i = 0; i < 256; i++) {
        wchar_t tag[256], key[272], path[PY_PATH_CHARS];
        DWORD n = ARRAYSIZE(tag);
        if (RegEnumKeyExW(base, i, tag, &n, NULL, NULL, NULL, NULL)) break;
        swprintf(key, ARRAYSIZE(key), L"%ls\\InstallPath", tag);
        HKEY install;
        if (RegOpenKeyExW(base, key, 0, KEY_QUERY_VALUE | view, &install)) continue;
        unsigned rank = win_py_rank(tag, group);
        DWORD bytes = sizeof path;
        if (!RegGetValueW(install, NULL, L"ExecutablePath", RRF_RT_REG_SZ, NULL, path, &bytes))
            win_py_add(list, path, rank);
        bytes = sizeof path;
        if (!RegGetValueW(install, NULL, NULL, RRF_RT_REG_SZ, NULL, path, &bytes)) {
            size_t len = wcslen(path);
            while (len && (path[len - 1] == L'\\' || path[len - 1] == L'/')) len--;
            if (len + ARRAYSIZE(L"\\python.exe") <= ARRAYSIZE(path)) {
                wcscpy(path + len, L"\\python.exe");
                win_py_add(list, path, rank);
            }
        }
        RegCloseKey(install);
    }
    RegCloseKey(base);
}

static void win_py_folder(win_py_list *list, const wchar_t *env, const wchar_t *subdir,
                          const wchar_t *prefix, unsigned group) {
    wchar_t root[PY_PATH_CHARS], path[PY_PATH_CHARS];
    DWORD len = GetEnvironmentVariableW(env, root, ARRAYSIZE(root));
    if (len < 3 || len >= ARRAYSIZE(root) || root[1] != L':' || root[2] != L'\\') return;
    if (len + wcslen(subdir) + MAX_PATH + ARRAYSIZE(L"\\python.exe") > ARRAYSIZE(path)) return;
    swprintf(path, ARRAYSIZE(path), L"%ls%ls%ls3*", root, subdir, prefix);
    WIN32_FIND_DATAW f;
    HANDLE search = FindFirstFileW(path, &f);
    if (search == INVALID_HANDLE_VALUE) return;
    do {
        if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
        swprintf(path, ARRAYSIZE(path), L"%ls%ls%ls\\python.exe", root, subdir, f.cFileName);
        win_py_add(list, path, win_py_rank(f.cFileName + wcslen(prefix), group));
    } while (FindNextFileW(search, &f));
    FindClose(search);
}

/* The offer callback must copy the UTF-8 path if it needs to retain it. */
static void windows_python_candidates(void (*offer)(const char *utf8, void *context), void *context) {
    win_py_list list = {0};
    win_py_registry(&list, HKEY_CURRENT_USER, KEY_WOW64_64KEY, 4);
    win_py_registry(&list, HKEY_CURRENT_USER, KEY_WOW64_32KEY, 4);
    win_py_registry(&list, HKEY_LOCAL_MACHINE, KEY_WOW64_64KEY, 3);
    win_py_registry(&list, HKEY_LOCAL_MACHINE, KEY_WOW64_32KEY, 3);
    win_py_folder(&list, L"LOCALAPPDATA", L"\\Programs\\Python\\", L"Python", 2);
    win_py_folder(&list, L"LOCALAPPDATA", L"\\Python\\", L"pythoncore-", 2);
    win_py_folder(&list, L"ProgramW6432", L"\\", L"Python", 1);
    win_py_folder(&list, L"ProgramFiles", L"\\", L"Python", 1);
    win_py_folder(&list, L"ProgramFiles(x86)", L"\\", L"Python", 1);
    for (size_t i = 0; i < list.count; i++) {
        char utf8[PY_PATH_CHARS * 3];
        if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, list.items[i].path, -1,
                                utf8, sizeof utf8, NULL, NULL)) offer(utf8, context);
        free(list.items[i].path);
    }
}
#endif
#endif
