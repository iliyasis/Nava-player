// WinHTTP transport only. Blood chooses the endpoint, parses responses and owns all files.
#include <windows.h>
#include <winhttp.h>
#include <shellapi.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct {
    HINTERNET session, connection, request;
    ULONGLONG deadline;
} nv_http;

static wchar_t *wide(const uint8_t *p, size_t n) {
    if (!n || n > 32767 || memchr(p, 0, n)) return NULL;
    wchar_t *w = calloc(n + 1, sizeof *w);
    if (w && MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)p, (int)n, w, (int)n)) return w;
    free(w);
    return NULL;
}

void nv_http_close(uint64_t handle) {
    nv_http *h = (nv_http *)(uintptr_t)handle;
    if (!h) return;
    if (h->request) WinHttpCloseHandle(h->request);
    if (h->connection) WinHttpCloseHandle(h->connection);
    if (h->session) WinHttpCloseHandle(h->session);
    free(h);
}

int32_t nv_http_open(const uint8_t *host, size_t hn, const uint8_t *path, size_t pn,
                     const uint8_t *auth, size_t an, const uint8_t *form, size_t fn,
                     uint64_t *out, uint64_t *length) {
    *out = *length = 0;
    wchar_t *server = wide(host, hn), *target = wide(path, pn), *header = wide(auth, an);
    nv_http *h = calloc(1, sizeof *h);
    DWORD status = 0, size = sizeof status, flags = WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES;
    if (!server || !target || !h || target[0] != L'/' ||
        (an && (!header || wcspbrk(header, L"\r\n")))) goto done;
    h->session = WinHttpOpen(L"Nava/0.1 (https://github.com/iliyasis/Nava-player)",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0);
    if (!h->session || !WinHttpSetTimeouts(h->session, 4000, 5000, 5000, 8000)) goto done;
    h->connection = WinHttpConnect(h->session, server, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!h->connection) goto done;
    if (fn > 32768) goto done;
    h->request = WinHttpOpenRequest(h->connection, fn ? L"POST" : L"GET", target, NULL, NULL, NULL, WINHTTP_FLAG_SECURE);
    if (!h->request || !WinHttpSetOption(h->request, WINHTTP_OPTION_DISABLE_FEATURE, &flags, sizeof flags)) goto done;
    if (!WinHttpSendRequest(h->request, header, header ? (DWORD)-1 : 0, fn ? (void *)form : NULL, (DWORD)fn, (DWORD)fn, 0) ||
        !WinHttpReceiveResponse(h->request, NULL) ||
        !WinHttpQueryHeaders(h->request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             NULL, &status, &size, NULL) || status != 200) goto done;
    DWORD bytes = 0;
    size = sizeof bytes;
    if (WinHttpQueryHeaders(h->request, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER,
                            NULL, &bytes, &size, NULL)) *length = bytes;
    h->deadline = GetTickCount64() + 120000;
    *out = (uint64_t)(uintptr_t)h;
    h = NULL;
done:
    if (header) SecureZeroMemory(header, (an + 1) * sizeof *header);
    free(header);
    free(server);
    free(target);
    nv_http_close((uint64_t)(uintptr_t)h);
    return (int32_t)status;
}

int32_t nv_http_read(uint64_t handle, uint8_t *data, size_t n) {
    nv_http *h = (nv_http *)(uintptr_t)handle;
    DWORD got = 0;
    if (!h || n > 65536 || GetTickCount64() > h->deadline ||
        !WinHttpReadData(h->request, data, (DWORD)n, &got)) return -1;
    return (int32_t)got;
}

int32_t nv_visit(const uint8_t *url, size_t n) {
    wchar_t *link = wide(url, n);
    if (!link || wcsncmp(link, L"https://", 8)) { free(link); return 0; }
    INT_PTR result = (INT_PTR)ShellExecuteW(NULL, L"open", link, NULL, NULL, SW_SHOWNORMAL);
    free(link);
    return result > 32;
}
