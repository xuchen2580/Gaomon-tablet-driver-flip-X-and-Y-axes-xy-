#include <windows.h>

#include "yaxis_common.h"
#include "yaxis_subclass.h"

static const WCHAR kWindowClass[] = L"ZMainFrame";
static const WCHAR kWindowTitle[] = L"GaomonTablet";
static const WCHAR kFontName[] = L"Microsoft YaHei UI";
static const WCHAR kSubclassProperty[] = L"GaomonYAxisNativeSubclass";

static HANDLE stop_event;
static HANDLE monitor_thread;
static HANDLE instance_mutex;
static HWND host_window;
static WNDPROC original_wndproc;
static HFONT ui_font;
static bool toggle_x;
static bool toggle_y;
static bool owner;
static int hot_axis;
static int pressed_axis;

#define GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#define GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))

static bool read_axis_file(const WCHAR *file_name) {
    WCHAR path[MAX_PATH];
    const DWORD length = GetEnvironmentVariableW(
        L"APPDATA", path, (DWORD)(sizeof(path) / sizeof(path[0])));
    if (length == 0 || length >= (DWORD)(sizeof(path) / sizeof(path[0])) - 32) {
        return false;
    }
    lstrcatW(path, L"\\GAOMON\\data\\");
    lstrcatW(path, file_name);

    HANDLE file = CreateFileW(
        path,
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }
    char value = '0';
    DWORD read = 0;
    const bool result =
        ReadFile(file, &value, 1, &read, NULL) && read == 1 && value == '1';
    CloseHandle(file);
    return result;
}

static void save_axis_state(bool x_axis, bool enabled) {
    WCHAR path[MAX_PATH];
    const DWORD length = GetEnvironmentVariableW(
        L"APPDATA", path, (DWORD)(sizeof(path) / sizeof(path[0])));
    if (length == 0 || length >= (DWORD)(sizeof(path) / sizeof(path[0])) - 32) {
        return;
    }
    lstrcatW(path, L"\\GAOMON\\data\\");
    lstrcatW(path, x_axis ? L"XAxisMapInvert.cfg" : L"YAxisMapInvert.cfg");

    HANDLE file = CreateFileW(
        path,
        GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return;
    }
    const char value = enabled ? '1' : '0';
    DWORD written = 0;
    WriteFile(file, &value, 1, &written, NULL);
    CloseHandle(file);
}

static void apply_axis_mapping(bool x_enabled, bool y_enabled) {
    WCHAR process_path[MAX_PATH];
    if (GetModuleFileNameW(NULL, process_path, MAX_PATH) == 0) {
        return;
    }
    WCHAR *slash = wcsrchr(process_path, L'\\');
    if (slash == NULL) {
        return;
    }
    lstrcpyW(slash + 1, L"AxisApply.ps1");
    if (GetFileAttributesW(process_path) == INVALID_FILE_ATTRIBUTES) {
        return;
    }

    WCHAR command[2048];
    wsprintfW(
        command,
        L"powershell.exe -NoLogo -NoProfile -WindowStyle Hidden "
        L"-ExecutionPolicy Bypass -File \"%ls\" -X %d -Y %d",
        process_path,
        x_enabled ? 1 : 0,
        y_enabled ? 1 : 0);
    STARTUPINFOW startup;
    PROCESS_INFORMATION process;
    ZeroMemory(&startup, sizeof(startup));
    ZeroMemory(&process, sizeof(process));
    startup.cb = sizeof(startup);
    if (CreateProcessW(
            NULL, command, NULL, NULL, FALSE,
            CREATE_NO_WINDOW, NULL, NULL, &startup, &process)) {
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
}

static void load_axis_states(void) {
    toggle_x = read_axis_file(L"XAxisMapInvert.cfg");
    toggle_y = read_axis_file(L"YAxisMapInvert.cfg");
}

static void dialog_origin(HWND window, int *left, int *top) {
    RECT client;
    GetClientRect(window, &client);
    *left = client.right / 2 - 145;
    *top = (client.bottom - 359) / 2 + 35;
}

static bool advanced_dialog_open(HWND window) {
    int left;
    int top;
    dialog_origin(window, &left, &top);
    HDC dc = GetDC(window);
    if (dc == NULL) {
        return false;
    }
    const COLORREF header = GetPixel(dc, left + 145, top + 17);
    const COLORREF body = GetPixel(dc, left + 45, top + 77);
    ReleaseDC(window, dc);
    return GetRValue(header) < 100 &&
        GetGValue(header) < 100 &&
        GetBValue(header) < 100 &&
        GetRValue(body) > 240 &&
        GetGValue(body) > 240 &&
        GetBValue(body) > 240;
}

static RECT axis_rect(HWND window, int axis) {
    int left;
    int top;
    dialog_origin(window, &left, &top);
    RECT result;
    result.left = left + (axis == 1 ? 120 : 224);
    result.top = top + 10;
    result.right = result.left + 96;
    result.bottom = result.top + 38;
    return result;
}

static bool point_in_rect(POINT point, const RECT *rect) {
    return point.x >= rect->left && point.x < rect->right &&
        point.y >= rect->top && point.y < rect->bottom;
}

static void draw_track(
    HDC dc, int left, int top, bool enabled, bool hovered) {
    const int width = 28;
    const int height = 14;
    const COLORREF track = enabled ? RGB(255, 105, 30) : RGB(94, 94, 94);
    const COLORREF edge = hovered ? RGB(255, 180, 140) : track;

    HBRUSH track_brush = CreateSolidBrush(track);
    HPEN track_pen = CreatePen(PS_SOLID, 1, edge);
    HGDIOBJ old_brush = SelectObject(dc, track_brush);
    HGDIOBJ old_pen = SelectObject(dc, track_pen);
    RoundRect(dc, left, top, left + width, top + height, height, height);
    SelectObject(dc, old_pen);
    SelectObject(dc, old_brush);
    DeleteObject(track_pen);
    DeleteObject(track_brush);

    const int knob_x = enabled ? left + width - height + 1 : left + 1;
    HBRUSH knob = CreateSolidBrush(RGB(255, 255, 255));
    HPEN knob_pen = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
    old_brush = SelectObject(dc, knob);
    old_pen = SelectObject(dc, knob_pen);
    Ellipse(dc, knob_x, top + 1, knob_x + height - 2, top + height - 1);
    SelectObject(dc, old_pen);
    SelectObject(dc, old_brush);
    DeleteObject(knob_pen);
    DeleteObject(knob);
}

static void draw_one_axis(HWND window, HDC dc, int axis, bool enabled) {
    RECT bounds = axis_rect(window, axis);
    HBRUSH background = CreateSolidBrush(RGB(43, 43, 43));
    FillRect(dc, &bounds, background);
    DeleteObject(background);

    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, ui_font);
    SetTextColor(dc, RGB(245, 245, 245));
    RECT text = {
        bounds.left + 3, bounds.top + 1,
        bounds.left + 62, bounds.bottom
    };
    DrawTextW(
        dc, axis == 1 ? L"反转 X" : L"反转 Y", -1, &text,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    draw_track(
        dc,
        bounds.left + 64,
        bounds.top + 13,
        enabled,
        hot_axis == axis);
}

static void draw_axes(HWND window) {
    if (!advanced_dialog_open(window)) {
        return;
    }
    HDC dc = GetDC(window);
    if (dc == NULL) {
        return;
    }
    draw_one_axis(window, dc, 1, toggle_x);
    draw_one_axis(window, dc, 2, toggle_y);
    ReleaseDC(window, dc);
}

static LRESULT CALLBACK toggle_subclass(
    HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
        case WM_NCHITTEST: {
            if (advanced_dialog_open(window)) {
                POINT point = {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
                ScreenToClient(window, &point);
                RECT x_bounds = axis_rect(window, 1);
                RECT y_bounds = axis_rect(window, 2);
                if (point_in_rect(point, &x_bounds) ||
                    point_in_rect(point, &y_bounds)) {
                    return HTCLIENT;
                }
            }
            break;
        }

        case WM_PAINT: {
            const LRESULT result = CallWindowProcW(
                original_wndproc, window, message, wparam, lparam);
            draw_axes(window);
            return result;
        }

        case WM_LBUTTONDOWN: {
            if (!advanced_dialog_open(window)) {
                break;
            }
            POINT point = {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
            RECT x_bounds = axis_rect(window, 1);
            RECT y_bounds = axis_rect(window, 2);
            pressed_axis = point_in_rect(point, &x_bounds) ? 1 :
                point_in_rect(point, &y_bounds) ? 2 : 0;
            if (pressed_axis != 0) {
                SetCapture(window);
                return 0;
            }
            break;
        }

        case WM_LBUTTONUP: {
            if (pressed_axis == 0) {
                break;
            }
            const int axis = pressed_axis;
            pressed_axis = 0;
            ReleaseCapture();
            POINT point = {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
            RECT bounds = axis_rect(window, axis);
            if (point_in_rect(point, &bounds)) {
                if (axis == 1) {
                    toggle_x = !toggle_x;
                    save_axis_state(true, toggle_x);
                } else {
                    toggle_y = !toggle_y;
                    save_axis_state(false, toggle_y);
                }
                apply_axis_mapping(toggle_x, toggle_y);
                InvalidateRect(window, NULL, FALSE);
            }
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (!advanced_dialog_open(window)) {
                if (hot_axis != 0) {
                    hot_axis = 0;
                    InvalidateRect(window, NULL, FALSE);
                }
                break;
            }
            POINT point = {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
            RECT x_bounds = axis_rect(window, 1);
            RECT y_bounds = axis_rect(window, 2);
            const int next_hot = point_in_rect(point, &x_bounds) ? 1 :
                point_in_rect(point, &y_bounds) ? 2 : 0;
            if (next_hot != hot_axis) {
                hot_axis = next_hot;
                InvalidateRect(window, NULL, FALSE);
            }
            break;
        }

        case WM_SETCURSOR: {
            POINT point;
            GetCursorPos(&point);
            ScreenToClient(window, &point);
            RECT x_bounds = axis_rect(window, 1);
            RECT y_bounds = axis_rect(window, 2);
            if (advanced_dialog_open(window) &&
                (point_in_rect(point, &x_bounds) ||
                 point_in_rect(point, &y_bounds))) {
                SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_HAND));
                return TRUE;
            }
            break;
        }

        case WM_NCDESTROY:
            if (original_wndproc != NULL) {
                SetWindowLongPtrW(
                    window, GWLP_WNDPROC, (LONG_PTR)original_wndproc);
            }
            if (host_window == window) {
                host_window = NULL;
            }
            RemovePropW(window, kSubclassProperty);
            break;
    }
    return CallWindowProcW(
        original_wndproc, window, message, wparam, lparam);
}

static DWORD WINAPI monitor_proc(LPVOID parameter) {
    (void)parameter;
    bool attached = false;
    while (WaitForSingleObject(stop_event, 300) == WAIT_TIMEOUT) {
        HWND window = FindWindowW(kWindowClass, kWindowTitle);
        if (!attached && window != NULL && IsWindowVisible(window)) {
            if (GetPropW(window, kSubclassProperty) == NULL &&
                SetPropW(window, kSubclassProperty, (HANDLE)1)) {
                original_wndproc = (WNDPROC)SetWindowLongPtrW(
                    window, GWLP_WNDPROC, (LONG_PTR)toggle_subclass);
                if (original_wndproc != NULL) {
                    host_window = window;
                    attached = true;
                    load_axis_states();
                    apply_axis_mapping(toggle_x, toggle_y);
                    InvalidateRect(window, NULL, FALSE);
                } else {
                    RemovePropW(window, kSubclassProperty);
                }
            }
        } else if (attached) {
            if (!IsWindow(host_window) || !IsWindowVisible(host_window)) {
                attached = false;
                host_window = NULL;
            } else {
                    const bool current_x =
                        read_axis_file(L"XAxisMapInvert.cfg");
                    const bool current_y =
                        read_axis_file(L"YAxisMapInvert.cfg");
                if (current_x != toggle_x || current_y != toggle_y) {
                    toggle_x = current_x;
                    toggle_y = current_y;
                    InvalidateRect(host_window, NULL, FALSE);
                }
                draw_axes(host_window);
            }
        }
    }
    if (attached && IsWindow(host_window) && original_wndproc != NULL) {
        SetWindowLongPtrW(
            host_window, GWLP_WNDPROC, (LONG_PTR)original_wndproc);
        RemovePropW(host_window, kSubclassProperty);
    }
    host_window = NULL;
    return 0;
}

BOOL yaxis_subclass_init(HINSTANCE instance) {
    (void)instance;
    WCHAR process_path[MAX_PATH];
    if (GetModuleFileNameW(NULL, process_path, MAX_PATH) == 0) {
        return FALSE;
    }
    const WCHAR *process_name = wcsrchr(process_path, L'\\');
    process_name = process_name == NULL ? process_path : process_name + 1;
    if (lstrcmpiW(process_name, L"GaomonTablet.exe") != 0) {
        return TRUE;
    }

    WCHAR mutex_name[80];
    wsprintfW(
        mutex_name,
        L"Local\\GaomonYAxisNativeSubclass_%lu",
        (unsigned long)GetCurrentProcessId());
    instance_mutex = CreateMutexW(NULL, FALSE, mutex_name);
    if (instance_mutex == NULL) {
        return FALSE;
    }
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(instance_mutex);
        instance_mutex = NULL;
        return TRUE;
    }
    owner = true;
    ui_font = CreateFontW(
        -16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH, kFontName);
    stop_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (stop_event == NULL) {
        return FALSE;
    }
    monitor_thread = CreateThread(NULL, 0, monitor_proc, NULL, 0, NULL);
    if (monitor_thread == NULL) {
        CloseHandle(stop_event);
        stop_event = NULL;
        return FALSE;
    }
    return TRUE;
}

void yaxis_subclass_shutdown(void) {
    if (!owner || stop_event == NULL) {
        return;
    }
    SetEvent(stop_event);
    WaitForSingleObject(monitor_thread, 2000);
    CloseHandle(monitor_thread);
    CloseHandle(stop_event);
    monitor_thread = NULL;
    stop_event = NULL;
    if (ui_font != NULL) {
        DeleteObject(ui_font);
        ui_font = NULL;
    }
    if (instance_mutex != NULL) {
        CloseHandle(instance_mutex);
        instance_mutex = NULL;
    }
    owner = false;
}
