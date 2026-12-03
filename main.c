/* quick-report: a tiny sales summary tool (demo program, harmless).
 *
 * What it does
 *   1. adds up twelve monthly sales figures that are written in this file,
 *   2. saves the summary as sales_report.txt,
 *   3. shows the saved file in a small window of its own.
 *
 * Where it saves
 *   report.exe <folder>   -> that folder
 *   report.exe            -> the Output folder of an isolated runtime
 *                            (C:\RunnerWorkspace\Sessions\...\output), if there is one.
 *   When neither exists it only prints the summary and writes nothing.
 *
 * It reads no other file, uses no network and changes no setting.
 * Build: gcc -O2 -static main.c -o report.exe
 */
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>
#include <shellapi.h>

#define MONTHS 12
static const int SALES[MONTHS] = { 1240, 1310, 1195, 1420, 1580, 1630, 1710, 1905, 1840, 2010, 2190, 2330 };

/* ---- the window that shows the saved file ("report.exe --show <file>") ------------------------- */

#define ID_TEXT 101
#define ID_NOTE 102
#define CLASS_BUTTON 0x0080
#define CLASS_EDIT 0x0081
#define CLASS_STATIC 0x0082

static wchar_t view_text[8192];
static wchar_t view_note[MAX_PATH + 32];

static INT_PTR CALLBACK view_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_INITDIALOG:
        SetDlgItemTextW(dlg, ID_TEXT, view_text);
        SetDlgItemTextW(dlg, ID_NOTE, view_note);
        SetWindowPos(dlg, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        SetForegroundWindow(dlg);
        SetFocus(GetDlgItem(dlg, IDOK));
        return FALSE;
    case WM_CTLCOLORSTATIC:                      /* white paper for the read-only text */
        if (GetDlgCtrlID((HWND)lp) == ID_TEXT) return (INT_PTR)GetSysColorBrush(COLOR_WINDOW);
        break;
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK || LOWORD(wp) == IDCANCEL) {
            EndDialog(dlg, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static WORD *put_text(WORD *p, const wchar_t *s) {
    do { *p++ = (WORD)*s; } while (*s++);
    return p;
}

/* One control of the window. Every control starts on a 4-byte boundary. */
static WORD *put_item(WORD *p, DWORD style, int x, int y, int cx, int cy, int id, int cls, const wchar_t *text) {
    DLGITEMTEMPLATE *it;
    p = (WORD *)(((ULONG_PTR)p + 3) & ~(ULONG_PTR)3);
    it = (DLGITEMTEMPLATE *)p;
    it->style = style | WS_CHILD | WS_VISIBLE;
    it->dwExtendedStyle = 0;
    it->x = (short)x;
    it->y = (short)y;
    it->cx = (short)cx;
    it->cy = (short)cy;
    it->id = (WORD)id;
    p = (WORD *)(it + 1);
    *p++ = 0xFFFF;
    *p++ = (WORD)cls;
    p = put_text(p, text);
    *p++ = 0;
    return p;
}

static int show(const wchar_t *path) {
    static char raw[8192];
    static DWORD layout[512];
    DLGTEMPLATE *d = (DLGTEMPLATE *)layout;
    const wchar_t *tail = path + wcslen(path);
    WORD *p;
    FILE *f;
    size_t n, skip;
    int len, parts = 0;

    f = _wfopen(path, L"rb");
    if (!f) return 1;
    n = fread(raw, 1, sizeof raw - 1, f);
    fclose(f);
    skip = (n >= 3 && memcmp(raw, "\xEF\xBB\xBF", 3) == 0) ? 3 : 0;
    len = MultiByteToWideChar(CP_UTF8, 0, raw + skip, (int)(n - skip), view_text, 8191);
    view_text[len] = 0;

    while (tail > path && parts < 2)             /* "...\output\sales_report.txt" is enough to read */
        if (*--tail == L'\\') parts++;
    swprintf(view_note, MAX_PATH + 32, L"저장한 파일:  %ls%ls", tail > path ? L"…" : L"", tail);

    d->style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | DS_MODALFRAME | DS_CENTER | DS_SETFONT;
    d->dwExtendedStyle = 0;
    d->cdit = 3;
    d->x = 0;
    d->y = 0;
    d->cx = 230;
    d->cy = 222;
    p = (WORD *)(d + 1);
    *p++ = 0;                                    /* no menu */
    *p++ = 0;                                    /* standard window class */
    p = put_text(p, L"quick-report - sales_report.txt");
    *p++ = 12;                                   /* font size */
    p = put_text(p, L"Malgun Gothic");
    p = put_item(p, ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_BORDER, 8, 8, 214, 180, ID_TEXT, CLASS_EDIT, L"");
    p = put_item(p, SS_LEFT | SS_NOPREFIX, 8, 198, 160, 16, ID_NOTE, CLASS_STATIC, L"");
    p = put_item(p, BS_DEFPUSHBUTTON | WS_TABSTOP, 176, 196, 46, 16, IDOK, CLASS_BUTTON, L"닫기");

    DialogBoxIndirectParamW(GetModuleHandleW(NULL), d, NULL, view_proc, 0);
    return 0;
}

/* Start this program once more, only to show the file. It runs on its own, so the first one can end. */
static void open_viewer(const wchar_t *path) {
    wchar_t self[MAX_PATH], cmd[2 * MAX_PATH + 32];
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;

    if (!GetModuleFileNameW(NULL, self, MAX_PATH)) return;
    swprintf(cmd, 2 * MAX_PATH + 32, L"\"%ls\" --show \"%ls\"", self, path);
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    if (CreateProcessW(self, cmd, NULL, NULL, FALSE, DETACHED_PROCESS, NULL, NULL, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
}

/* ---- finding the folder to save in -------------------------------------------------------------- */

/* Is `path` an existing folder? Its creation time goes to *made. */
static int folder(const wchar_t *path, FILETIME *made) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    if (!GetFileAttributesExW(path, GetFileExInfoStandard, &d)) return 0;
    if (!(d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) return 0;
    if (made) *made = d.ftCreationTime;
    return 1;
}

/* The newest ...\session-*\runtime-*\generation-*\output folder, or 0 when there is none. */
static int find_output(wchar_t *out, size_t cap) {
    const wchar_t *root = L"C:\\RunnerWorkspace\\Sessions";
    wchar_t p1[MAX_PATH], p2[MAX_PATH], p3[MAX_PATH], cand[MAX_PATH];
    WIN32_FIND_DATAW a, b, c;
    FILETIME best = { 0, 0 }, made;
    int found = 0;
    HANDLE ha, hb, hc;

    swprintf(p1, MAX_PATH, L"%ls\\session-*", root);
    ha = FindFirstFileW(p1, &a);
    if (ha == INVALID_HANDLE_VALUE) goto fallback;
    do {
        swprintf(p2, MAX_PATH, L"%ls\\%ls\\runtime-*", root, a.cFileName);
        hb = FindFirstFileW(p2, &b);
        if (hb == INVALID_HANDLE_VALUE) continue;
        do {
            swprintf(p3, MAX_PATH, L"%ls\\%ls\\%ls\\generation-*", root, a.cFileName, b.cFileName);
            hc = FindFirstFileW(p3, &c);
            if (hc == INVALID_HANDLE_VALUE) continue;
            do {
                swprintf(cand, MAX_PATH, L"%ls\\%ls\\%ls\\%ls\\output", root, a.cFileName, b.cFileName, c.cFileName);
                if (folder(cand, &made) && (!found || CompareFileTime(&made, &best) > 0)) {
                    best = made;
                    found = 1;
                    wcsncpy(out, cand, cap - 1);
                    out[cap - 1] = 0;
                }
            } while (FindNextFileW(hc, &c));
            FindClose(hc);
        } while (FindNextFileW(hb, &b));
        FindClose(hb);
    } while (FindNextFileW(ha, &a));
    FindClose(ha);
    if (found) return 1;

fallback:
    if (folder(L"C:\\RunnerWorkspace\\Output", NULL)) {
        wcsncpy(out, L"C:\\RunnerWorkspace\\Output", cap - 1);
        out[cap - 1] = 0;
        return 1;
    }
    return 0;
}

/* ---- the program -------------------------------------------------------------------------------- */

int main(void) {
    wchar_t dir[MAX_PATH] = L"", path[MAX_PATH];
    wchar_t **args;
    int argc = 0, total = 0, best = 0, i, have;
    FILE *f;

    args = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (args && argc == 3 && wcscmp(args[1], L"--show") == 0) return show(args[2]);

    for (i = 0; i < MONTHS; i++) {
        total += SALES[i];
        if (SALES[i] > SALES[best]) best = i;
    }
    printf("quick-report: %d months, total %d, average %d, best month %d (%d)\n",
           MONTHS, total, total / MONTHS, best + 1, SALES[best]);

    if (args && argc > 1) {
        wcsncpy(dir, args[1], MAX_PATH - 1);
        have = folder(dir, NULL);
    } else {
        have = find_output(dir, MAX_PATH);
    }
    if (!have) {
        printf("no folder to save in; nothing was written\n");
        return 0;
    }

    swprintf(path, MAX_PATH, L"%ls\\sales_report.txt", dir);
    f = _wfopen(path, L"wb");
    if (!f) {
        printf("could not create sales_report.txt\n");
        return 1;
    }
    fputs("\xEF\xBB\xBF", f);                       /* UTF-8 mark, so the Korean text reads well anywhere */
    fputs("월별 매출 요약 보고서\r\n", f);
    fputs("==============================\r\n", f);
    for (i = 0; i < MONTHS; i++)
        fprintf(f, "%02d월    %5d%s\r\n", i + 1, SALES[i], i == best ? "    <- 최고" : "");
    fputs("------------------------------\r\n", f);
    fprintf(f, "합계    %5d\r\n", total);
    fprintf(f, "평균    %5d\r\n", total / MONTHS);
    fprintf(f, "최고    %d월 (%d)\r\n", best + 1, SALES[best]);
    fputs("==============================\r\n", f);
    fputs("quick-report 로 만든 파일입니다.\r\n", f);
    fclose(f);
    printf("saved sales_report.txt (%ls)\n", path);
    fflush(stdout);

    open_viewer(path);
    return 0;
}
