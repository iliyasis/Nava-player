// Only the window thread touches this queue. Never scan a folder in a window callback.
#define COBJMACROS
#include <windows.h>
#include <shobjidl.h>
#include <commctrl.h>
#include <shellapi.h>
#include <stdint.h>
#include <stdlib.h>

void *ui_win_hwnd_for_host(uint64_t host);

// Drain the Windows selection one path at a time without a fixed batch size.
static IShellItemArray *selection;
static DWORD selected, total;
static HRESULT picker_com;
static int next_path(uint8_t *out, size_t capacity) {
    if (!selection) return 0;
    IShellItem *file = NULL;
    PWSTR path = NULL;
    int result = -1;
    if (SUCCEEDED(IShellItemArray_GetItemAt(selection, selected++, &file)) &&
        SUCCEEDED(IShellItem_GetDisplayName(file, SIGDN_FILESYSPATH, &path)))
        result = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, path, -1, (char *)out, (int)capacity, NULL, NULL) - 1;
    CoTaskMemFree(path);
    if (file) IShellItem_Release(file);
    if (selected >= total || result <= 0) {
        IShellItemArray_Release(selection);
        selection = NULL;
        if (SUCCEEDED(picker_com)) CoUninitialize();
    }
    return result;
}

int32_t nv_pick(uint64_t host, int32_t mode, uint8_t *out, size_t capacity) {
    if (mode == 4) return next_path(out, capacity);
    HWND owner = ui_win_hwnd_for_host(host);
    if (!owner || !capacity) return -1;
    HRESULT init = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(init) && init != RPC_E_CHANGED_MODE) return -1;
    IFileOpenDialog *dlg = NULL;
    IShellItem *item = NULL;
    PWSTR path = NULL;
    int result = -1;
    FILEOPENDIALOGOPTIONS options;
    const COMDLG_FILTERSPEC types[] = {
        { L"Audio", L"*.mp3;*.wav;*.flac;*.m4a;*.aac;*.ogg;*.opus;*.aif;*.aiff;*.wma" },
        { L"*.*", L"*.*" }
    };
    if (FAILED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER,
                                 &IID_IFileOpenDialog, (void **)&dlg))) goto done;
    if (FAILED(IFileOpenDialog_GetOptions(dlg,&options))) goto done;
    options |= FOS_FORCEFILESYSTEM | FOS_DONTADDTORECENT | FOS_PATHMUSTEXIST;
    if (mode == 1) {
        options |= FOS_FILEMUSTEXIST | FOS_ALLOWMULTISELECT;
        IFileOpenDialog_SetFileTypes(dlg,2,types);
    } else options |= FOS_PICKFOLDERS;
    if (FAILED(IFileOpenDialog_SetOptions(dlg,options))) goto done;
    HRESULT status = IFileOpenDialog_Show(dlg,owner);
    if (status == HRESULT_FROM_WIN32(ERROR_CANCELLED)) result = 0;
    if (SUCCEEDED(status) && mode == 1) {
        if (FAILED(IFileOpenDialog_GetResults(dlg, &selection))) goto done;
        selected = 0;
        total = 0;
        IShellItemArray_GetCount(selection, &total);
        picker_com = init;
        IFileOpenDialog_Release(dlg);
        return next_path(out, capacity);
    }
    if (FAILED(status) || FAILED(IFileOpenDialog_GetResult(dlg,&item))) goto done;
    if (FAILED(IShellItem_GetDisplayName(item,SIGDN_FILESYSPATH,&path))) goto done;
    result = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, path, -1, (char *)out, (int)capacity, NULL, NULL) - 1;
done:
    CoTaskMemFree(path);
    if (item) IShellItem_Release(item);
    if (dlg) IFileOpenDialog_Release(dlg);
    if (SUCCEEDED(init)) CoUninitialize();
    return result;
}
typedef struct event {
    struct event *next;
    HDROP drop;
    UINT index, count;
    int command;
} event;
static event *head, *tail;
static HWND attached;

static void pop(void) {
    event *e = head;
    head = e->next;
    if (!head) tail = NULL;
    if (e->drop) DragFinish(e->drop);
    free(e);
}

static LRESULT CALLBACK receive(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR context) {
    (void)context;
    int command = 0;
    if (msg == WM_APPCOMMAND) {
        switch (GET_APPCOMMAND_LPARAM(l)) {
            case APPCOMMAND_MEDIA_PLAY_PAUSE: command = 1; break;
            case APPCOMMAND_MEDIA_PREVIOUSTRACK: command = 2; break;
            case APPCOMMAND_MEDIA_NEXTTRACK: command = 3; break;
            case APPCOMMAND_MEDIA_PLAY: command = 4; break;
            case APPCOMMAND_MEDIA_PAUSE: command = 5; break;
        }
    }
    if (msg == WM_DROPFILES || command) {
        event *e = calloc(1, sizeof *e);
        if (e) {
            e->command = command;
            if (msg == WM_DROPFILES) {
                e->drop = (HDROP)w;
                e->count = DragQueryFileW(e->drop, 0xFFFFFFFF, NULL, 0);
            }
            if (tail) tail->next = e; else head = e;
            tail = e;
        } else if (msg == WM_DROPFILES) DragFinish((HDROP)w);
        return command ? TRUE : 0;
    }
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, receive, id);
        attached = NULL;
        while (head) pop();
    }
    return DefSubclassProc(hwnd, msg, w, l);
}

int32_t nv_input(uint64_t host, uint8_t *out, size_t size) {
    if (!attached && host) {
        HWND hwnd = ui_win_hwnd_for_host(host);
        if (hwnd && SetWindowSubclass(hwnd, receive, 1, 0)) {
            attached = hwnd;
            DragAcceptFiles(hwnd, TRUE);
        }
    }
    while (head) {
        if (head->command) {
            int code = head->command;
            pop();
            return -code;
        }
        if (head->index >= head->count) { pop(); continue; }
        wchar_t path[32768];
        UINT n = DragQueryFileW(head->drop, head->index++, path, 32768);
        if (!n || n >= 32768) continue;
        int len = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, path, n, (char *)out, (int)size, NULL, NULL);
        if (len > 0) return len;
    }
    return 0;
}

int nv_fixed_drive(uint64_t i) {
    WCHAR root[] = L"A:\\";
    if (i >= 26 || !(GetLogicalDrives() & (1u << i))) return 0;
    root[0] += (WCHAR)i;
    return GetDriveTypeW(root) == DRIVE_FIXED;
}

// Avoid junction loops and fetching cloud placeholders while walking local disks.
int nv_resident(const uint8_t *path, size_t n) {
    if (!n || n > 131072) return 0;
    int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)path, (int)n, NULL, 0);
    if (!len || len >= 32767) return 0;
    WCHAR *wide = calloc((size_t)len + 1, sizeof(WCHAR));
    if (!wide) return 0;
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)path, (int)n, wide, len);
    DWORD attrs = GetFileAttributesW(wide);
    free(wide);
    return attrs != INVALID_FILE_ATTRIBUTES &&
        !(attrs & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_OFFLINE |
                   FILE_ATTRIBUTE_RECALL_ON_OPEN | FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS));
}
