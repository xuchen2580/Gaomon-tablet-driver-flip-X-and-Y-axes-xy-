#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <windows.h>

static inline bool yaxis_is_enabled(void) {
    static ULONGLONG last_check = 0;
    static bool enabled = false;
    static WCHAR path[MAX_PATH];
    static bool path_ready = false;
    const ULONGLONG now = GetTickCount64();

    if (!path_ready) {
        const DWORD length = GetEnvironmentVariableW(
            L"APPDATA", path, (DWORD)(sizeof(path) / sizeof(path[0])));
        if (length > 0 && length < (DWORD)(sizeof(path) / sizeof(path[0])) - 32) {
            lstrcatW(path, L"\\GAOMON\\data\\YAxisInvert.cfg");
            path_ready = true;
        }
    }

    if (path_ready && (last_check == 0 || now - last_check >= 500)) {
        last_check = now;
        HANDLE file = CreateFileW(
            path,
            GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            NULL,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            NULL);
        enabled = false;
        if (file != INVALID_HANDLE_VALUE) {
            char value = '0';
            DWORD read = 0;
            if (ReadFile(file, &value, 1, &read, NULL) && read == 1) {
                enabled = value == '1';
            }
            CloseHandle(file);
        }
    }

    return enabled;
}

static inline bool yaxis_x_is_enabled(void) {
    static ULONGLONG last_check = 0;
    static bool enabled = false;
    static WCHAR path[MAX_PATH];
    static bool path_ready = false;
    const ULONGLONG now = GetTickCount64();

    if (!path_ready) {
        const DWORD length = GetEnvironmentVariableW(
            L"APPDATA", path, (DWORD)(sizeof(path) / sizeof(path[0])));
        if (length > 0 && length < (DWORD)(sizeof(path) / sizeof(path[0])) - 32) {
            lstrcatW(path, L"\\GAOMON\\data\\XAxisInvert.cfg");
            path_ready = true;
        }
    }

    if (path_ready && (last_check == 0 || now - last_check >= 500)) {
        last_check = now;
        HANDLE file = CreateFileW(
            path,
            GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            NULL,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            NULL);
        enabled = false;
        if (file != INVALID_HANDLE_VALUE) {
            char value = '0';
            DWORD read = 0;
            if (ReadFile(file, &value, 1, &read, NULL) && read == 1) {
                enabled = value == '1';
            }
            CloseHandle(file);
        }
    }

    return enabled;
}

static inline LONG yaxis_flip_interval(LONG origin, LONG extent, LONG value) {
    const LONGLONG flipped = (LONGLONG)origin * 2 + extent - value;
    if (flipped > INT32_MAX) {
        return INT32_MAX;
    }
    if (flipped < INT32_MIN) {
        return INT32_MIN;
    }
    return (LONG)flipped;
}

static inline void yaxis_append_log(const WCHAR *name, const char *message) {
    WCHAR path[MAX_PATH];
    const DWORD length = GetTempPathW(
        (DWORD)(sizeof(path) / sizeof(path[0])), path);
    if (length == 0 || length >= (DWORD)(sizeof(path) / sizeof(path[0])) - 36) {
        return;
    }
    lstrcatW(path, name);
    HANDLE file = CreateFileW(
        path,
        FILE_APPEND_DATA,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return;
    }
    DWORD written = 0;
    WriteFile(file, message, lstrlenA(message), &written, NULL);
    WriteFile(file, "\r\n", 2, &written, NULL);
    CloseHandle(file);
}
