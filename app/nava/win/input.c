// Only the window thread touches this queue. Never scan a folder in a window callback.
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <stdint.h>
#include <stdlib.h>

void *ui_win_hwnd_for_host(uint64_t host);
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
