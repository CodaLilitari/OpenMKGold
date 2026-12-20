/* MinGW: gcc -std=c11 -Wall -Wextra -Werror tests/test_setup_python_win.c -o test-python.exe
 * Synthetic registry and directories only. No interpreter is started.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include <windows.h>
#include <assert.h>
#include <wchar.h>

static const struct { const wchar_t *tag, *explicit_path, *directory; } installs[] = {
    {L"3.13", NULL, L"C:\\User\\Python313\\"},
    {L"3.15", L"C:\\User\\Jos\u00e9\\python.exe", L"C:\\User\\Fallback"},
    {L"3.13-32", L"c:\\user\\python313\\python.exe", NULL},
    {L"3.14", L"C:\\missing.exe", L"C:\\System\\Python314"},
    {L"3.11-32", L"python.exe", L"C:\\System32bit\\Python311"}
};
static unsigned group, entry, views;

static LONG open_key(HKEY key, LPCWSTR name, REGSAM mode, PHKEY out) {
    REGSAM view = mode & (KEY_WOW64_32KEY | KEY_WOW64_64KEY);
    assert(view == KEY_WOW64_32KEY || view == KEY_WOW64_64KEY);
    assert(key == HKEY_CURRENT_USER || key == HKEY_LOCAL_MACHINE);
    unsigned g = (key == HKEY_LOCAL_MACHINE ? 2 : 0) + (view == KEY_WOW64_32KEY);
    if (!wcscmp(name, L"Software\\Python\\PythonCore")) {
        views |= 1u << g;
        group = g;
    } else {
        assert(group == g);
        assert(!wcsncmp(name, installs[entry].tag, wcslen(installs[entry].tag)));
        assert(!wcscmp(name + wcslen(installs[entry].tag), L"\\InstallPath"));
    }
    *out = key;
    return ERROR_SUCCESS;
}
static LONG enum_key(DWORD index, LPWSTR tag, LPDWORD size) {
    if (index >= (group ? 1u : 2u)) return ERROR_NO_MORE_ITEMS;
    entry = group ? group + 1 : index;
    assert(wcslen(installs[entry].tag) < *size);
    wcscpy(tag, installs[entry].tag);
    return ERROR_SUCCESS;
}
static LONG get_value(LPCWSTR name, LPWSTR buf, LPDWORD bytes) {
    assert(!name || !wcscmp(name, L"ExecutablePath"));
    const wchar_t *value = name ? installs[entry].explicit_path : installs[entry].directory;
    if (!value) return ERROR_FILE_NOT_FOUND;
    assert((wcslen(value) + 1) * sizeof(wchar_t) <= *bytes);
    wcscpy(buf, value);
    return ERROR_SUCCESS;
}
static DWORD get_root(LPCWSTR name, LPWSTR root, DWORD count) {
    const wchar_t *dir = !wcscmp(name, L"LOCALAPPDATA") ? L"C:\\Local" : L"C:\\Program Files";
    assert(wcslen(dir) < count);
    wcscpy(root, dir);
    return (DWORD)wcslen(dir);
}
static HANDLE first_file(LPCWSTR pattern, WIN32_FIND_DATAW *f) {
    if (!wcscmp(pattern, L"C:\\Local\\Programs\\Python\\Python3*")) wcscpy(f->cFileName, L"Python313");
    else if (!wcscmp(pattern, L"C:\\Local\\Python\\pythoncore-3*")) wcscpy(f->cFileName, L"pythoncore-3.14-64");
    else if (!wcscmp(pattern, L"C:\\Program Files\\Python3*")) wcscpy(f->cFileName, L"Python312");
    else return INVALID_HANDLE_VALUE;
    f->dwFileAttributes = FILE_ATTRIBUTE_DIRECTORY;
    return (HANDLE)1;
}
#define RegOpenKeyExW(k, s, unused, mode, out) open_key(k, s, mode, out)
#define RegEnumKeyExW(k, i, s, n, ...) enum_key(i, s, n)
#define RegGetValueW(k, sub, name, flags, type, s, n) get_value(name, s, n)
#define RegCloseKey(k) ((void)(k))
#define GetEnvironmentVariableW get_root
#define FindFirstFileW first_file
#define FindNextFileW(h, data) FALSE
#define FindClose(h) ((void)(h))
#define GetFileAttributesW(path) (!wcscmp(path, L"C:\\missing.exe") ? INVALID_FILE_ATTRIBUTES : FILE_ATTRIBUTE_NORMAL)
#include "../launcher/setup_python_win.h"

static const char *expected[] = {
    "C:\\User\\Jos\xc3\xa9\\python.exe", "C:\\User\\Fallback\\python.exe",
    "C:\\User\\Python313\\python.exe", "C:\\System\\Python314\\python.exe",
    "C:\\System32bit\\Python311\\python.exe", "C:\\Local\\Python\\pythoncore-3.14-64\\python.exe",
    "C:\\Local\\Programs\\Python\\Python313\\python.exe", "C:\\Program Files\\Python312\\python.exe"
};
static void check(const char *path, void *context) {
    size_t *index = context;
    assert(*index < ARRAYSIZE(expected));
    assert(!strcmp(path, expected[(*index)++]));
}
int main(void) {
    size_t count = 0;
    windows_python_candidates(check, &count);
    assert(views == 15 && count == ARRAYSIZE(expected));
    return 0;
}
