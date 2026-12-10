/* Ternfold 0.2 native Win32 C17 desktop workbench (ternfold-gui.exe).
 * Invokes adjacent ternfold.exe strictly via CreateProcessW quoted argv with
 * no shell command construction, and supports --self-test for automated CI.
 */
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <commdlg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    ID_BTN_OPEN = 101,
    ID_COMBO_DEMO = 102,
    ID_BTN_RUN = 103,
    ID_BTN_DFA = 104,
    ID_BTN_AST = 105,
    ID_BTN_SEMANTIC = 106,
    ID_BTN_CORE = 107,
    ID_BTN_TRACE = 108,
    ID_BTN_SAVE = 109,
    ID_EDIT_SOURCE = 201,
    ID_EDIT_STDIN = 202,
    ID_EDIT_OUTPUT = 203
};

typedef enum {
    STATUS_NEUTRAL = 0,
    STATUS_OK = 1,
    STATUS_ERROR = 2
} StatusTone;

typedef struct {
    const wchar_t *label;
    const wchar_t *rel_tfd;
    const wchar_t *rel_stdin;
} DemoEntry;

static const DemoEntry DEMO_LIST[] = {
    {L"Complete Showcase (complete.tfd)", L"examples\\interpreter\\complete.tfd",
     L"examples\\interpreter\\complete.stdin.txt"},
    {L"Multi-File Modules (modules/main.tfd)", L"examples\\interpreter\\modules\\main.tfd", NULL},
    {L"1. Input & Output Statements", L"examples\\interpreter\\input-output.tfd",
     L"examples\\interpreter\\input-output.stdin.txt"},
    {L"3. Assignment & Machine State", L"examples\\interpreter\\assignments-and-machines.tfd",
     NULL},
    {L"4. Conditional Branching & Match", L"examples\\interpreter\\conditions.tfd", NULL},
    {L"5. Iterative For Comprehensions", L"examples\\interpreter\\loops.tfd", NULL},
    {L"6. Declarations & Closures", L"examples\\interpreter\\declarations.tfd", NULL},
    {L"Runtime Fault Handling (R001/R002)", L"examples\\interpreter\\runtime-faults.tfd", NULL}
};

static const DemoEntry BUNDLE_DEMO_LIST[] = {
    {L"Complete Showcase (complete.tfd)", L"samples\\complete.tfd", L"samples\\complete.stdin.txt"},
    {L"Multi-File Modules (modules/main.tfd)", L"samples\\modules\\main.tfd", NULL},
    {L"1. Input & Output Statements", L"samples\\input-output.tfd",
     L"samples\\input-output.stdin.txt"},
    {L"3. Assignment & Machine State", L"samples\\assignments-and-machines.tfd", NULL},
    {L"4. Conditional Branching & Match", L"samples\\conditions.tfd", NULL},
    {L"5. Iterative For Comprehensions", L"samples\\loops.tfd", NULL},
    {L"6. Declarations & Closures", L"samples\\declarations.tfd", NULL},
    {L"Runtime Fault Handling (R001/R002)", L"samples\\runtime-faults.tfd", NULL}
};

typedef struct {
    HWND hwnd_main;
    HWND hwnd_title;
    HWND hwnd_btn_open;
    HWND hwnd_combo_demo;
    HWND hwnd_btn_run;
    HWND hwnd_btn_dfa;
    HWND hwnd_btn_ast;
    HWND hwnd_btn_semantic;
    HWND hwnd_btn_core;
    HWND hwnd_btn_trace;
    HWND hwnd_btn_save;
    HWND hwnd_lbl_src;
    HWND hwnd_edit_src;
    HWND hwnd_lbl_stdin;
    HWND hwnd_edit_stdin;
    HWND hwnd_lbl_out;
    HWND hwnd_edit_out;
    HWND hwnd_status;

    HFONT font_ui;
    HFONT font_ui_bold;
    HFONT font_mono;
    HBRUSH brush_bg;
    HBRUSH brush_surface;
    HBRUSH brush_status_ok;
    HBRUSH brush_status_err;

    StatusTone status_tone;
    bool source_dirty;
    bool suppress_dirty;
    bool using_bundle_layout;
    wchar_t base_dir[MAX_PATH];
    wchar_t ternfold_exe[MAX_PATH];
    wchar_t current_path[MAX_PATH];
    wchar_t status_text[512];
} AppState;

static AppState g_app;

static bool file_exists_w(const wchar_t *path) {
    DWORD attrs = GetFileAttributesW(path);
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

static bool dir_exists_w(const wchar_t *path) {
    DWORD attrs = GetFileAttributesW(path);
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

static bool path_join_w(wchar_t *out, size_t cap, const wchar_t *a, const wchar_t *b) {
    int n = _snwprintf(out, cap, L"%ls\\%ls", a, b);
    return n > 0 && (size_t)n < cap;
}

static void resolve_runtime_paths(AppState *app) {
    wchar_t exe_dir[MAX_PATH];
    wchar_t candidate[MAX_PATH];
    DWORD len = GetModuleFileNameW(NULL, exe_dir, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        GetCurrentDirectoryW(MAX_PATH, exe_dir);
    } else {
        wchar_t *slash = wcsrchr(exe_dir, L'\\');
        if (slash != NULL) *slash = L'\0';
    }

    /* Check local build layout first, then USB/All-In-One layout. */
    if (path_join_w(candidate, MAX_PATH, exe_dir, L"ternfold.exe") && file_exists_w(candidate)) {
        wcsncpy(app->ternfold_exe, candidate, MAX_PATH - 1);
        app->ternfold_exe[MAX_PATH - 1] = L'\0';
    } else if (path_join_w(candidate, MAX_PATH, exe_dir, L"bin\\windows-x64\\ternfold.exe") &&
               file_exists_w(candidate)) {
        wcsncpy(app->ternfold_exe, candidate, MAX_PATH - 1);
        app->ternfold_exe[MAX_PATH - 1] = L'\0';
    } else {
        wcsncpy(app->ternfold_exe, L"ternfold.exe", MAX_PATH - 1);
        app->ternfold_exe[MAX_PATH - 1] = L'\0';
    }

    /* Determine repository or bundle root by looking for examples\interpreter or samples. */
    wcsncpy(app->base_dir, exe_dir, MAX_PATH - 1);
    app->base_dir[MAX_PATH - 1] = L'\0';
    app->using_bundle_layout = false;

    for (int up = 0; up < 3; ++up) {
        if (path_join_w(candidate, MAX_PATH, app->base_dir, L"samples\\complete.tfd") &&
            file_exists_w(candidate)) {
            app->using_bundle_layout = true;
            break;
        }
        if (path_join_w(candidate, MAX_PATH, app->base_dir, L"examples\\interpreter\\complete.tfd") &&
            file_exists_w(candidate)) {
            app->using_bundle_layout = false;
            break;
        }
        wchar_t *slash = wcsrchr(app->base_dir, L'\\');
        if (slash == NULL) break;
        *slash = L'\0';
    }

    if (!dir_exists_w(app->base_dir)) {
        GetCurrentDirectoryW(MAX_PATH, app->base_dir);
    }
}

typedef struct {
    wchar_t *data;
    size_t len;
    size_t cap;
} WBuf;

static bool wbuf_push(WBuf *b, wchar_t ch) {
    if (b->len + 2 > b->cap) {
        size_t next = b->cap ? b->cap * 2 : 256;
        while (next < b->len + 2) next *= 2;
        wchar_t *grown = realloc(b->data, next * sizeof(wchar_t));
        if (grown == NULL) return false;
        b->data = grown;
        b->cap = next;
    }
    b->data[b->len++] = ch;
    b->data[b->len] = L'\0';
    return true;
}

static bool wbuf_append_quoted_arg(WBuf *b, const wchar_t *arg) {
    bool needs_quotes = (arg[0] == L'\0');
    for (const wchar_t *p = arg; *p != L'\0'; ++p) {
        if (*p == L' ' || *p == L'\t' || *p == L'\n' || *p == L'\v' || *p == L'"') {
            needs_quotes = true;
            break;
        }
    }
    if (b->len > 0 && !wbuf_push(b, L' ')) return false;
    if (!needs_quotes) {
        for (const wchar_t *p = arg; *p != L'\0'; ++p) {
            if (!wbuf_push(b, *p)) return false;
        }
        return true;
    }
    if (!wbuf_push(b, L'"')) return false;
    for (const wchar_t *p = arg; *p != L'\0';) {
        size_t backslashes = 0;
        while (*p == L'\\') {
            ++backslashes;
            ++p;
        }
        if (*p == L'\0') {
            for (size_t i = 0; i < backslashes * 2; ++i) {
                if (!wbuf_push(b, L'\\')) return false;
            }
            break;
        } else if (*p == L'"') {
            for (size_t i = 0; i < backslashes * 2 + 1; ++i) {
                if (!wbuf_push(b, L'\\')) return false;
            }
            if (!wbuf_push(b, L'"')) return false;
            ++p;
        } else {
            for (size_t i = 0; i < backslashes; ++i) {
                if (!wbuf_push(b, L'\\')) return false;
            }
            if (!wbuf_push(b, *p)) return false;
            ++p;
        }
    }
    return wbuf_push(b, L'"');
}

static bool build_command_line_w(const wchar_t *const *argv, wchar_t **out_cmd) {
    WBuf buf = {0};
    *out_cmd = NULL;
    for (size_t i = 0; argv[i] != NULL; ++i) {
        if (!wbuf_append_quoted_arg(&buf, argv[i])) {
            free(buf.data);
            return false;
        }
    }
    *out_cmd = buf.data;
    return buf.data != NULL;
}

static char *normalize_crlf_utf8(const char *bytes, size_t len, size_t *out_len) {
    size_t extra = 0;
    for (size_t i = 0; i < len; ++i) {
        if (bytes[i] == '\n' && (i == 0 || bytes[i - 1] != '\r')) ++extra;
    }
    char *out = malloc(len + extra + 1);
    if (out == NULL) return NULL;
    size_t pos = 0;
    for (size_t i = 0; i < len; ++i) {
        if (bytes[i] == '\n' && (i == 0 || bytes[i - 1] != '\r')) out[pos++] = '\r';
        out[pos++] = bytes[i];
    }
    out[pos] = '\0';
    if (out_len != NULL) *out_len = pos;
    return out;
}

static wchar_t *utf8_to_wide_crlf(const char *bytes, size_t len) {
    size_t crlf_len = 0;
    char *crlf = normalize_crlf_utf8(bytes, len, &crlf_len);
    if (crlf == NULL) return NULL;
    if (crlf_len == 0) {
        free(crlf);
        wchar_t *empty = calloc(1, sizeof(wchar_t));
        return empty;
    }
    int needed = MultiByteToWideChar(CP_UTF8, 0, crlf, (int)crlf_len, NULL, 0);
    if (needed <= 0) {
        needed = MultiByteToWideChar(CP_ACP, 0, crlf, (int)crlf_len, NULL, 0);
        if (needed <= 0) {
            free(crlf);
            return NULL;
        }
        wchar_t *w = malloc((size_t)(needed + 1) * sizeof(wchar_t));
        if (w != NULL) {
            MultiByteToWideChar(CP_ACP, 0, crlf, (int)crlf_len, w, needed);
            w[needed] = L'\0';
        }
        free(crlf);
        return w;
    }
    wchar_t *w = malloc((size_t)(needed + 1) * sizeof(wchar_t));
    if (w != NULL) {
        MultiByteToWideChar(CP_UTF8, 0, crlf, (int)crlf_len, w, needed);
        w[needed] = L'\0';
    }
    free(crlf);
    return w;
}

static char *edit_to_utf8_lf(HWND hwnd_edit, size_t *out_len) {
    int wlen = GetWindowTextLengthW(hwnd_edit);
    if (wlen < 0) wlen = 0;
    wchar_t *wbuf = malloc((size_t)(wlen + 1) * sizeof(wchar_t));
    if (wbuf == NULL) return NULL;
    GetWindowTextW(hwnd_edit, wbuf, wlen + 1);
    int bytes_needed = WideCharToMultiByte(CP_UTF8, 0, wbuf, wlen, NULL, 0, NULL, NULL);
    if (bytes_needed < 0) {
        free(wbuf);
        return NULL;
    }
    char *raw = malloc((size_t)bytes_needed + 1);
    if (raw == NULL) {
        free(wbuf);
        return NULL;
    }
    if (bytes_needed > 0) {
        WideCharToMultiByte(CP_UTF8, 0, wbuf, wlen, raw, bytes_needed, NULL, NULL);
    }
    raw[bytes_needed] = '\0';
    free(wbuf);

    size_t pos = 0;
    for (int i = 0; i < bytes_needed; ++i) {
        if (raw[i] == '\r' && i + 1 < bytes_needed && raw[i + 1] == '\n') continue;
        raw[pos++] = raw[i];
    }
    raw[pos] = '\0';
    if (out_len != NULL) *out_len = pos;
    return raw;
}

static bool write_all_file_w(const wchar_t *path, const char *bytes, size_t len) {
    FILE *f = _wfopen(path, L"wb");
    if (f == NULL) return false;
    bool ok = (len == 0 || fwrite(bytes, 1, len, f) == len);
    if (fclose(f) != 0) ok = false;
    return ok;
}

static bool read_all_file_w(const wchar_t *path, char **out_bytes, size_t *out_len) {
    FILE *f = _wfopen(path, L"rb");
    *out_bytes = NULL;
    *out_len = 0;
    if (f == NULL) return false;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return false;
    }
    long sz = ftell(f);
    if (sz < 0 || sz > 16 * 1024 * 1024 || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return false;
    }
    size_t n = (size_t)sz;
    char *buf = malloc(n + 1);
    if (buf == NULL) {
        fclose(f);
        return false;
    }
    size_t got = n > 0 ? fread(buf, 1, n, f) : 0;
    int err = ferror(f);
    fclose(f);
    if (got != n || err != 0) {
        free(buf);
        return false;
    }
    buf[n] = '\0';
    *out_bytes = buf;
    *out_len = n;
    return true;
}

static bool run_ternfold_captured(const wchar_t *const *argv, char **out_text, size_t *out_len,
                                  DWORD *out_exit) {
    wchar_t *cmd = NULL;
    *out_text = NULL;
    *out_len = 0;
    *out_exit = 255;
    if (!build_command_line_w(argv, &cmd)) return false;

    SECURITY_ATTRIBUTES sa = {sizeof(SECURITY_ATTRIBUTES), NULL, TRUE};
    HANDLE read_pipe = NULL;
    HANDLE write_pipe = NULL;
    if (!CreatePipe(&read_pipe, &write_pipe, &sa, 0)) {
        free(cmd);
        return false;
    }
    (void)SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi = {0};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = write_pipe;
    si.hStdError = write_pipe;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    BOOL ok = CreateProcessW(argv[0], cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    CloseHandle(write_pipe);
    free(cmd);
    if (!ok) {
        CloseHandle(read_pipe);
        return false;
    }

    size_t cap = 4096;
    size_t used = 0;
    char *acc = malloc(cap);
    if (acc != NULL) {
        for (;;) {
            DWORD avail = 0;
            if (used + 2048 > cap) {
                size_t next = cap * 2;
                if (next > 8 * 1024 * 1024) break;
                char *grown = realloc(acc, next);
                if (grown == NULL) break;
                acc = grown;
                cap = next;
            }
            if (!ReadFile(read_pipe, acc + used, (DWORD)(cap - used - 1), &avail, NULL) ||
                avail == 0) {
                break;
            }
            used += avail;
        }
        acc[used] = '\0';
    }

    CloseHandle(read_pipe);
    (void)WaitForSingleObject(pi.hProcess, 30000);
    DWORD exit_code = 255;
    (void)GetExitCodeProcess(pi.hProcess, &exit_code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    *out_text = acc;
    *out_len = used;
    *out_exit = exit_code;
    return acc != NULL;
}

static void set_status(AppState *app, StatusTone tone, const wchar_t *msg) {
    app->status_tone = tone;
    wcsncpy(app->status_text, msg, (sizeof(app->status_text) / sizeof(app->status_text[0])) - 1);
    app->status_text[(sizeof(app->status_text) / sizeof(app->status_text[0])) - 1] = L'\0';
    SetWindowTextW(app->hwnd_status, app->status_text);
    InvalidateRect(app->hwnd_status, NULL, TRUE);
}

static void load_file_into_editor(AppState *app, const wchar_t *tfd_path,
                                  const wchar_t *stdin_path) {
    char *bytes = NULL;
    size_t len = 0;
    if (!read_all_file_w(tfd_path, &bytes, &len)) {
        set_status(app, STATUS_ERROR, L"Failed to read selected .tfd source file.");
        return;
    }
    wchar_t *wide_src = utf8_to_wide_crlf(bytes, len);
    free(bytes);
    if (wide_src == NULL) {
        set_status(app, STATUS_ERROR, L"Failed to decode UTF-8 source text.");
        return;
    }

    app->suppress_dirty = true;
    SetWindowTextW(app->hwnd_edit_src, wide_src);
    free(wide_src);
    wcsncpy(app->current_path, tfd_path, MAX_PATH - 1);
    app->current_path[MAX_PATH - 1] = L'\0';
    app->source_dirty = false;

    if (stdin_path != NULL && file_exists_w(stdin_path)) {
        char *sbytes = NULL;
        size_t slen = 0;
        if (read_all_file_w(stdin_path, &sbytes, &slen)) {
            wchar_t *wstdin = utf8_to_wide_crlf(sbytes, slen);
            free(sbytes);
            if (wstdin != NULL) {
                SetWindowTextW(app->hwnd_edit_stdin, wstdin);
                free(wstdin);
            }
        }
    } else {
        SetWindowTextW(app->hwnd_edit_stdin, L"");
    }
    app->suppress_dirty = false;

    wchar_t msg[512];
    _snwprintf(msg, 512, L"Loaded: %ls", tfd_path);
    msg[511] = L'\0';
    set_status(app, STATUS_OK, msg);
}

static void load_selected_demo(AppState *app) {
    LRESULT idx = SendMessageW(app->hwnd_combo_demo, CB_GETCURSEL, 0, 0);
    if (idx == CB_ERR) return;
    const DemoEntry *table = app->using_bundle_layout ? BUNDLE_DEMO_LIST : DEMO_LIST;
    size_t count = app->using_bundle_layout ? sizeof(BUNDLE_DEMO_LIST) / sizeof(BUNDLE_DEMO_LIST[0])
                                            : sizeof(DEMO_LIST) / sizeof(DEMO_LIST[0]);
    if ((size_t)idx >= count) return;
    wchar_t tfd_full[MAX_PATH];
    wchar_t stdin_full[MAX_PATH];
    if (!path_join_w(tfd_full, MAX_PATH, app->base_dir, table[idx].rel_tfd)) return;
    const wchar_t *stdin_ptr = NULL;
    if (table[idx].rel_stdin != NULL &&
        path_join_w(stdin_full, MAX_PATH, app->base_dir, table[idx].rel_stdin)) {
        stdin_ptr = stdin_full;
    }
    load_file_into_editor(app, tfd_full, stdin_ptr);
}

static bool make_temp_file_w(const wchar_t *prefix, wchar_t *out_path, size_t cap) {
    wchar_t tmp_dir[MAX_PATH];
    if (GetTempPathW(MAX_PATH, tmp_dir) == 0) return false;
    return GetTempFileNameW(tmp_dir, prefix, 0, out_path) != 0 && wcslen(out_path) < cap;
}

static void execute_action(AppState *app, int btn_id) {
    wchar_t src_tmp[MAX_PATH] = {0};
    wchar_t stdin_tmp[MAX_PATH] = {0};
    wchar_t trace_tmp[MAX_PATH] = {0};
    const wchar_t *target_src = NULL;
    bool delete_src_tmp = false;

    if (!app->source_dirty && app->current_path[0] != L'\0' && file_exists_w(app->current_path)) {
        target_src = app->current_path;
    } else {
        size_t slen = 0;
        char *src_utf8 = edit_to_utf8_lf(app->hwnd_edit_src, &slen);
        if (src_utf8 == NULL || !make_temp_file_w(L"tfsrc", src_tmp, MAX_PATH) ||
            !write_all_file_w(src_tmp, src_utf8, slen)) {
            free(src_utf8);
            set_status(app, STATUS_ERROR, L"Failed to stage editor buffer to temp file.");
            return;
        }
        free(src_utf8);
        target_src = src_tmp;
        delete_src_tmp = true;
    }

    bool use_stdin = (btn_id == ID_BTN_RUN || btn_id == ID_BTN_TRACE);
    if (use_stdin) {
        size_t in_len = 0;
        char *in_utf8 = edit_to_utf8_lf(app->hwnd_edit_stdin, &in_len);
        if (in_utf8 == NULL || !make_temp_file_w(L"tfin", stdin_tmp, MAX_PATH) ||
            !write_all_file_w(stdin_tmp, in_utf8, in_len)) {
            free(in_utf8);
            if (delete_src_tmp) DeleteFileW(src_tmp);
            set_status(app, STATUS_ERROR, L"Failed to write temporary stdin file.");
            return;
        }
        free(in_utf8);
    }

    if (btn_id == ID_BTN_TRACE) {
        if (!make_temp_file_w(L"tftr", trace_tmp, MAX_PATH)) {
            if (use_stdin) DeleteFileW(stdin_tmp);
            if (delete_src_tmp) DeleteFileW(src_tmp);
            set_status(app, STATUS_ERROR, L"Failed to allocate trace output file.");
            return;
        }
        DeleteFileW(trace_tmp); /* ternfold run --trace requires NEW_FILE */
    }

    const wchar_t *argv[10] = {NULL};
    size_t n = 0;
    argv[n++] = app->ternfold_exe;
    if (btn_id == ID_BTN_RUN) {
        argv[n++] = L"run";
        argv[n++] = target_src;
        argv[n++] = L"--stdin-file";
        argv[n++] = stdin_tmp;
    } else if (btn_id == ID_BTN_DFA) {
        argv[n++] = L"tokens";
        argv[n++] = target_src;
        argv[n++] = L"--trace-dfa";
    } else if (btn_id == ID_BTN_AST) {
        argv[n++] = L"ast";
        argv[n++] = target_src;
        argv[n++] = L"--tree";
    } else if (btn_id == ID_BTN_SEMANTIC) {
        argv[n++] = L"semantic";
        argv[n++] = target_src;
        argv[n++] = L"--trace-semantic";
    } else if (btn_id == ID_BTN_CORE) {
        argv[n++] = L"core";
        argv[n++] = target_src;
    } else if (btn_id == ID_BTN_TRACE) {
        argv[n++] = L"run";
        argv[n++] = target_src;
        argv[n++] = L"--stdin-file";
        argv[n++] = stdin_tmp;
        argv[n++] = L"--trace";
        argv[n++] = trace_tmp;
    }
    argv[n] = NULL;

    char *raw_out = NULL;
    size_t raw_len = 0;
    DWORD exit_code = 255;
    bool launched = run_ternfold_captured(argv, &raw_out, &raw_len, &exit_code);

    char *combined = raw_out;
    size_t combined_len = raw_len;
    if (launched && btn_id == ID_BTN_TRACE && file_exists_w(trace_tmp)) {
        const wchar_t *rargv[] = {app->ternfold_exe, L"replay", trace_tmp, NULL};
        char *rep_out = NULL;
        size_t rep_len = 0;
        DWORD rep_code = 255;
        if (run_ternfold_captured(rargv, &rep_out, &rep_len, &rep_code)) {
            static const char sep[] = "\n=== Chronological Execution Trace (ternfold replay) ===\n";
            size_t total = raw_len + (sizeof(sep) - 1) + rep_len;
            char *merged = malloc(total + 1);
            if (merged != NULL) {
                memcpy(merged, raw_out, raw_len);
                memcpy(merged + raw_len, sep, sizeof(sep) - 1);
                memcpy(merged + raw_len + (sizeof(sep) - 1), rep_out, rep_len);
                merged[total] = '\0';
                free(raw_out);
                combined = merged;
                combined_len = total;
            }
            free(rep_out);
        }
        DeleteFileW(trace_tmp);
        {
            wchar_t origins_tmp[MAX_PATH];
            if (_snwprintf(origins_tmp, MAX_PATH, L"%ls.origins", trace_tmp) > 0) {
                origins_tmp[MAX_PATH - 1] = L'\0';
                DeleteFileW(origins_tmp);
            }
        }
    }

    if (use_stdin) DeleteFileW(stdin_tmp);
    if (delete_src_tmp) DeleteFileW(src_tmp);

    if (!launched) {
        free(combined);
        SetWindowTextW(app->hwnd_edit_out, L"Unable to launch ternfold.exe.");
        set_status(app, STATUS_ERROR, L"Failed to launch adjacent ternfold.exe.");
        return;
    }

    wchar_t *wout = utf8_to_wide_crlf(combined, combined_len);
    free(combined);
    if (wout != NULL) {
        SetWindowTextW(app->hwnd_edit_out,
                       wout[0] ? wout : L"(completed with empty stdout/stderr output)");
        free(wout);
    }

    wchar_t status_msg[512];
    if (exit_code == 0) {
        _snwprintf(status_msg, 512, L"Completed (exit code 0) | Source: %ls",
                   app->source_dirty ? L"<modified editor buffer>" : target_src);
        status_msg[511] = L'\0';
        set_status(app, STATUS_OK, status_msg);
    } else {
        _snwprintf(status_msg, 512, L"Exited with code %lu (diagnostic / runtime fault)",
                   (unsigned long)exit_code);
        status_msg[511] = L'\0';
        set_status(app, STATUS_ERROR, status_msg);
    }
}

static void open_source_dialog(AppState *app) {
    wchar_t file_buf[MAX_PATH] = {0};
    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = app->hwnd_main;
    ofn.lpstrFilter = L"Ternfold Files (*.tfd)\0*.tfd\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = file_buf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrInitialDir = app->base_dir;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        load_file_into_editor(app, file_buf, NULL);
    }
}

static void save_output_dialog(AppState *app) {
    wchar_t file_buf[MAX_PATH] = L"ternfold-output.txt";
    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = app->hwnd_main;
    ofn.lpstrFilter = L"Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = file_buf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"txt";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (GetSaveFileNameW(&ofn)) {
        size_t len = 0;
        char *bytes = edit_to_utf8_lf(app->hwnd_edit_out, &len);
        if (bytes != NULL && write_all_file_w(file_buf, bytes, len)) {
            set_status(app, STATUS_OK, L"Saved output/trace pane to disk.");
        } else {
            set_status(app, STATUS_ERROR, L"Failed to save output file.");
        }
        free(bytes);
    }
}

static void layout_controls(AppState *app, int w, int h) {
    const int pad = 12;
    const int top_y = 10;
    const int row2_y = 40;
    const int btn_h = 28;
    const int status_h = 26;
    const int hdr_h = 20;
    int split_x;
    int body_y = row2_y + btn_h + 10;
    int body_h = h - body_y - status_h - pad;
    int left_w;
    int right_x;
    int right_w;
    int stdin_h = 100;
    int src_h;

    if (w < 480) w = 480;
    if (h < 400) h = 400;
    body_h = h - body_y - status_h - pad;
    if (body_h < 220) body_h = 220;

    MoveWindow(app->hwnd_title, pad, top_y, 340, 24, TRUE);
    MoveWindow(app->hwnd_combo_demo, w - pad - 340, top_y - 2, 340, 240, TRUE);

    {
        const HWND btns[] = {app->hwnd_btn_open, app->hwnd_btn_run,  app->hwnd_btn_dfa,
                             app->hwnd_btn_ast,  app->hwnd_btn_semantic, app->hwnd_btn_core,
                             app->hwnd_btn_trace, app->hwnd_btn_save};
        const int widths[] = {84, 72, 92, 86, 86, 80, 96, 96};
        int x = pad;
        for (size_t i = 0; i < sizeof(btns) / sizeof(btns[0]); ++i) {
            MoveWindow(btns[i], x, row2_y, widths[i], btn_h, TRUE);
            x += widths[i] + 6;
        }
    }

    split_x = (w * 46) / 100;
    left_w = split_x - pad - 6;
    right_x = split_x + 6;
    right_w = w - right_x - pad;
    src_h = body_h - stdin_h - (hdr_h * 2) - 10;
    if (src_h < 90) src_h = 90;

    MoveWindow(app->hwnd_lbl_src, pad, body_y, left_w, hdr_h, TRUE);
    MoveWindow(app->hwnd_edit_src, pad, body_y + hdr_h + 2, left_w, src_h, TRUE);
    MoveWindow(app->hwnd_lbl_stdin, pad, body_y + hdr_h + src_h + 8, left_w, hdr_h, TRUE);
    MoveWindow(app->hwnd_edit_stdin, pad, body_y + (hdr_h * 2) + src_h + 10, left_w, stdin_h, TRUE);

    MoveWindow(app->hwnd_lbl_out, right_x, body_y, right_w, hdr_h, TRUE);
    MoveWindow(app->hwnd_edit_out, right_x, body_y + hdr_h + 2, right_w, body_h - hdr_h - 2, TRUE);

    MoveWindow(app->hwnd_status, pad, h - status_h - 4, w - (pad * 2), status_h, TRUE);
}

static void create_ui_controls(HWND hwnd, AppState *app) {
    HINSTANCE inst = GetModuleHandleW(NULL);
    app->hwnd_main = hwnd;

    app->font_ui = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                               OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                               DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    app->font_ui_bold = CreateFontW(-16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                    OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                    DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    app->font_mono = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 FIXED_PITCH | FF_MODERN, L"Consolas");

    app->brush_bg = CreateSolidBrush(RGB(0xF6, 0xF7, 0xF9));
    app->brush_surface = CreateSolidBrush(RGB(0xFF, 0xFF, 0xFF));
    app->brush_status_ok = CreateSolidBrush(RGB(0xE8, 0xF5, 0xF2));
    app->brush_status_err = CreateSolidBrush(RGB(0xFD, 0xED, 0xEC));

    app->hwnd_title = CreateWindowW(L"STATIC", L"Ternfold 0.2 IDE & Visual Traversal Workbench",
                                    WS_CHILD | WS_VISIBLE, 0, 0, 100, 24, hwnd, NULL, inst, NULL);
    app->hwnd_combo_demo = CreateWindowW(L"COMBOBOX", L"",
                                         WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                                         0, 0, 100, 200, hwnd, (HMENU)(UINT_PTR)ID_COMBO_DEMO, inst, NULL);

    app->hwnd_btn_open = CreateWindowW(L"BUTTON", L"Open .tfd", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                       0, 0, 80, 28, hwnd, (HMENU)(UINT_PTR)ID_BTN_OPEN, inst, NULL);
    app->hwnd_btn_run = CreateWindowW(L"BUTTON", L"Run",
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                      0, 0, 80, 28, hwnd, (HMENU)(UINT_PTR)ID_BTN_RUN, inst, NULL);
    app->hwnd_btn_dfa = CreateWindowW(L"BUTTON", L"DFA Trace", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                      0, 0, 80, 28, hwnd, (HMENU)(UINT_PTR)ID_BTN_DFA, inst, NULL);
    app->hwnd_btn_ast = CreateWindowW(L"BUTTON", L"AST Tree", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                      0, 0, 80, 28, hwnd, (HMENU)(UINT_PTR)ID_BTN_AST, inst, NULL);
    app->hwnd_btn_semantic = CreateWindowW(L"BUTTON", L"Semantic", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                           0, 0, 80, 28, hwnd, (HMENU)(UINT_PTR)ID_BTN_SEMANTIC, inst, NULL);
    app->hwnd_btn_core = CreateWindowW(L"BUTTON", L"Core IR", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                       0, 0, 80, 28, hwnd, (HMENU)(UINT_PTR)ID_BTN_CORE, inst, NULL);
    app->hwnd_btn_trace = CreateWindowW(L"BUTTON", L"Exec Trace", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                        0, 0, 80, 28, hwnd, (HMENU)(UINT_PTR)ID_BTN_TRACE, inst, NULL);
    app->hwnd_btn_save = CreateWindowW(L"BUTTON", L"Save Output", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                       0, 0, 80, 28, hwnd, (HMENU)(UINT_PTR)ID_BTN_SAVE, inst, NULL);

    app->hwnd_lbl_src = CreateWindowW(L"STATIC", L"Source Program (.tfd)", WS_CHILD | WS_VISIBLE,
                                      0, 0, 100, 20, hwnd, NULL, inst, NULL);
    app->hwnd_edit_src = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                         WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL |
                                         ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN,
                                         0, 0, 100, 100, hwnd, (HMENU)(UINT_PTR)ID_EDIT_SOURCE, inst, NULL);
    app->hwnd_lbl_stdin = CreateWindowW(L"STATIC", L"Standard Input (stdin)", WS_CHILD | WS_VISIBLE,
                                        0, 0, 100, 20, hwnd, NULL, inst, NULL);
    app->hwnd_edit_stdin = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                           WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
                                           ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
                                           0, 0, 100, 80, hwnd, (HMENU)(UINT_PTR)ID_EDIT_STDIN, inst, NULL);
    app->hwnd_lbl_out = CreateWindowW(L"STATIC", L"Execution Output & Visual Traversals",
                                      WS_CHILD | WS_VISIBLE, 0, 0, 100, 20, hwnd, NULL, inst, NULL);
    app->hwnd_edit_out = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                         WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL |
                                         ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
                                         0, 0, 100, 100, hwnd, (HMENU)(UINT_PTR)ID_EDIT_OUTPUT, inst, NULL);
    app->hwnd_status = CreateWindowW(L"STATIC", L"Ready.", WS_CHILD | WS_VISIBLE | SS_LEFTNOWORDWRAP,
                                     0, 0, 100, 24, hwnd, NULL, inst, NULL);

    {
        const HWND ui_ctrls[] = {app->hwnd_combo_demo, app->hwnd_btn_open, app->hwnd_btn_run,
                                 app->hwnd_btn_dfa,    app->hwnd_btn_ast,  app->hwnd_btn_semantic,
                                 app->hwnd_btn_core,   app->hwnd_btn_trace, app->hwnd_btn_save,
                                 app->hwnd_lbl_src,    app->hwnd_lbl_stdin, app->hwnd_lbl_out,
                                 app->hwnd_status};
        for (size_t i = 0; i < sizeof(ui_ctrls) / sizeof(ui_ctrls[0]); ++i) {
            SendMessageW(ui_ctrls[i], WM_SETFONT, (WPARAM)app->font_ui, TRUE);
        }
    }
    SendMessageW(app->hwnd_title, WM_SETFONT, (WPARAM)app->font_ui_bold, TRUE);
    SendMessageW(app->hwnd_edit_src, WM_SETFONT, (WPARAM)app->font_mono, TRUE);
    SendMessageW(app->hwnd_edit_stdin, WM_SETFONT, (WPARAM)app->font_mono, TRUE);
    SendMessageW(app->hwnd_edit_out, WM_SETFONT, (WPARAM)app->font_mono, TRUE);
    SendMessageW(app->hwnd_edit_src, EM_LIMITTEXT, (WPARAM)1048576, 0);
    SendMessageW(app->hwnd_edit_out, EM_LIMITTEXT, (WPARAM)4194304, 0);

    {
        const DemoEntry *table = app->using_bundle_layout ? BUNDLE_DEMO_LIST : DEMO_LIST;
        size_t count = app->using_bundle_layout ? sizeof(BUNDLE_DEMO_LIST) / sizeof(BUNDLE_DEMO_LIST[0])
                                                : sizeof(DEMO_LIST) / sizeof(DEMO_LIST[0]);
        for (size_t i = 0; i < count; ++i) {
            SendMessageW(app->hwnd_combo_demo, CB_ADDSTRING, 0, (LPARAM)table[i].label);
        }
        SendMessageW(app->hwnd_combo_demo, CB_SETCURSEL, 0, 0);
        load_selected_demo(app);
    }
}

static LRESULT CALLBACK main_wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        create_ui_controls(hwnd, &g_app);
        return 0;
    case WM_SIZE:
        layout_controls(&g_app, LOWORD(lParam), HIWORD(lParam));
        return 0;
    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        HWND ctrl = (HWND)lParam;
        SetBkMode(hdc, OPAQUE);
        if (ctrl == g_app.hwnd_edit_out) {
            SetTextColor(hdc, RGB(0x1A, 0x22, 0x30));
            SetBkColor(hdc, RGB(0xFF, 0xFF, 0xFF));
            return (LRESULT)g_app.brush_surface;
        }
        if (ctrl == g_app.hwnd_status) {
            if (g_app.status_tone == STATUS_ERROR) {
                SetTextColor(hdc, RGB(0xB4, 0x23, 0x18));
                SetBkColor(hdc, RGB(0xFD, 0xED, 0xEC));
                return (LRESULT)g_app.brush_status_err;
            }
            if (g_app.status_tone == STATUS_OK) {
                SetTextColor(hdc, RGB(0x14, 0x6C, 0x5E));
                SetBkColor(hdc, RGB(0xE8, 0xF5, 0xF2));
                return (LRESULT)g_app.brush_status_ok;
            }
        }
        SetTextColor(hdc, ctrl == g_app.hwnd_title ? RGB(0x1A, 0x22, 0x30)
                                                   : RGB(0x52, 0x60, 0x75));
        SetBkColor(hdc, RGB(0xF6, 0xF7, 0xF9));
        return (LRESULT)g_app.brush_bg;
    }
    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, RGB(0x1A, 0x22, 0x30));
        SetBkColor(hdc, RGB(0xFF, 0xFF, 0xFF));
        return (LRESULT)g_app.brush_surface;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if (id == ID_EDIT_SOURCE && code == EN_CHANGE && !g_app.suppress_dirty) {
            g_app.source_dirty = true;
            return 0;
        }
        if (id == ID_COMBO_DEMO && code == CBN_SELCHANGE) {
            load_selected_demo(&g_app);
            return 0;
        }
        if (id == ID_BTN_OPEN) {
            open_source_dialog(&g_app);
            return 0;
        }
        if (id == ID_BTN_SAVE) {
            save_output_dialog(&g_app);
            return 0;
        }
        if (id >= ID_BTN_RUN && id <= ID_BTN_TRACE) {
            execute_action(&g_app, id);
            return 0;
        }
        break;
    }
    case WM_DESTROY:
        if (g_app.font_ui) DeleteObject(g_app.font_ui);
        if (g_app.font_ui_bold) DeleteObject(g_app.font_ui_bold);
        if (g_app.font_mono) DeleteObject(g_app.font_mono);
        if (g_app.brush_bg) DeleteObject(g_app.brush_bg);
        if (g_app.brush_surface) DeleteObject(g_app.brush_surface);
        if (g_app.brush_status_ok) DeleteObject(g_app.brush_status_ok);
        if (g_app.brush_status_err) DeleteObject(g_app.brush_status_err);
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static bool register_main_class(HINSTANCE inst) {
    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = main_wnd_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(0xF6, 0xF7, 0xF9));
    wc.lpszClassName = L"TernfoldWorkbenchWindow";
    return RegisterClassExW(&wc) != 0;
}

static int run_self_test(HINSTANCE inst) {
    const wchar_t *test_argv[] = {
        L"C:\\Program Files\\Ternfold Demo\\bin\\ternfold.exe",
        L"semantic",
        L"path with \"quotes\"\\sample.tfd",
        NULL
    };
    wchar_t *cmd = NULL;
    if (!build_command_line_w(test_argv, &cmd)) return 1;
    if (wcsstr(cmd, L"\\\"quotes\\\"") == NULL) {
        free(cmd);
        return 1;
    }
    free(cmd);

    if (!register_main_class(inst)) return 1;
    HWND hwnd = CreateWindowExW(0, L"TernfoldWorkbenchWindow", L"Ternfold Self Test",
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 900, 620,
                                NULL, NULL, inst, NULL);
    if (hwnd == NULL) return 1;
    DestroyWindow(hwnd);

    /* If adjacent ternfold.exe is present alongside the GUI binary, probe its CLI help. */
    if (file_exists_w(g_app.ternfold_exe)) {
        const wchar_t *probe[] = {g_app.ternfold_exe, L"--help", NULL};
        char *out = NULL;
        size_t out_len = 0;
        DWORD code = 255;
        if (!run_ternfold_captured(probe, &out, &out_len, &code)) {
            free(out);
            return 1;
        }
        free(out);
        if (code != 0) return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    HINSTANCE inst = GetModuleHandleW(NULL);
    resolve_runtime_paths(&g_app);

    if (argc >= 2 && strcmp(argv[1], "--self-test") == 0) {
        return run_self_test(inst);
    }

    if (!register_main_class(inst)) return 1;
    HWND hwnd = CreateWindowExW(0, L"TernfoldWorkbenchWindow",
                                L"Ternfold 0.2 C17 Interpreter & Visual Traversal Workbench",
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1140, 760,
                                NULL, NULL, inst, NULL);
    if (hwnd == NULL) return 1;

    if (argc >= 2 && argv[1][0] != '\0') {
        wchar_t path_w[MAX_PATH] = {0};
        if (MultiByteToWideChar(CP_UTF8, 0, argv[1], -1, path_w, MAX_PATH) > 0 &&
            file_exists_w(path_w)) {
            load_file_into_editor(&g_app, path_w, NULL);
        }
    }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return 0;
}
