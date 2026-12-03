/* quick-report: a tiny sales summary tool (demo program, harmless).
 *
 * What it does
 *   1. adds up twelve monthly sales figures that are written in this file,
 *   2. saves the summary as sales_report.txt,
 *   3. opens the saved file in Notepad so you can see it.
 *
 * Where it saves
 *   report.exe <folder>   -> that folder
 *   report.exe            -> the Output folder of an isolated runtime
 *                            (C:\RunnerWorkspace\Sessions\...\output), if there is one.
 *   When neither exists it only prints the summary and writes nothing.
 *
 * It reads no other file, uses no network and changes no setting.
 * Build: gcc -O2 -static report.c -o report.exe
 */
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>
#include <shellapi.h>

#define MONTHS 12
static const int SALES[MONTHS] = { 1240, 1310, 1195, 1420, 1580, 1630, 1710, 1905, 1840, 2010, 2190, 2330 };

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

int main(int argc, char **argv) {
    wchar_t dir[MAX_PATH] = L"", path[MAX_PATH], quoted[MAX_PATH + 2];
    int total = 0, best = 0, i, have;
    FILE *f;

    for (i = 0; i < MONTHS; i++) {
        total += SALES[i];
        if (SALES[i] > SALES[best]) best = i;
    }
    printf("quick-report: %d months, total %d, average %d, best month %d (%d)\n",
           MONTHS, total, total / MONTHS, best + 1, SALES[best]);

    if (argc > 1) {
        MultiByteToWideChar(CP_ACP, 0, argv[1], -1, dir, MAX_PATH);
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
    fputs("\xEF\xBB\xBF", f);                       /* UTF-8 mark, so Notepad shows the Korean text */
    fputs("월별 매출 요약 보고서\r\n", f);
    fputs("========================================\r\n", f);
    for (i = 0; i < MONTHS; i++)
        fprintf(f, "%2d월   %5d%s\r\n", i + 1, SALES[i], i == best ? "   <- 최고" : "");
    fputs("----------------------------------------\r\n", f);
    fprintf(f, "합계   %5d\r\n", total);
    fprintf(f, "평균   %5d\r\n", total / MONTHS);
    fprintf(f, "최고   %d월 (%d)\r\n", best + 1, SALES[best]);
    fputs("========================================\r\n", f);
    fputs("quick-report 로 만든 파일입니다.\r\n", f);
    fclose(f);
    printf("saved sales_report.txt (%ls)\n", path);
    fflush(stdout);

    /* Show the saved file. ShellExecute starts Notepad on its own, so this program ends right away. */
    swprintf(quoted, MAX_PATH + 2, L"\"%ls\"", path);
    ShellExecuteW(NULL, L"open", L"notepad.exe", quoted, NULL, SW_SHOWNORMAL);
    return 0;
}
