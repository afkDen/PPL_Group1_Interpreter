#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#endif
#endif

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <direct.h>
#include <process.h>
#define MKDIR(p) _mkdir(p)
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#define MKDIR(p) mkdir(p, 0700)
#endif

static size_t checks = 0;
static char work_dir[256];

static void check(bool ok, const char *expr, int line) {
    ++checks;
    if (!ok) {
        (void)fprintf(stderr, "test_interpreter_coursework.c:%d: failed: %s\n", line, expr);
        exit(1);
    }
}
#define CHECK(x) check((x), #x, __LINE__)

static void setup_dir(void) {
#ifdef _WIN32
    unsigned long pid = (unsigned long)_getpid();
#else
    unsigned long pid = (unsigned long)getpid();
#endif
    CHECK(MKDIR("build") == 0 || errno == EEXIST);
    for (unsigned i = 0; i < 256u; ++i) {
        CHECK(snprintf(work_dir, sizeof work_dir, "build/interp-test-%lu-%u", pid, i) > 0);
        if (MKDIR(work_dir) == 0) return;
        CHECK(errno == EEXIST);
    }
    CHECK(false);
}

static char *read_stream_all(FILE *f) {
    long len;
    char *buf;
    CHECK(fflush(f) == 0);
    CHECK(fseek(f, 0, SEEK_END) == 0);
    len = ftell(f);
    CHECK(len >= 0 && (size_t)len < (size_t)4194304);
    buf = malloc((size_t)len + 1);
    CHECK(buf != NULL);
    CHECK(fseek(f, 0, SEEK_SET) == 0);
    CHECK(fread(buf, 1, (size_t)len, f) == (size_t)len);
    buf[len] = '\0';
    return buf;
}

static char *read_file_all(const char *path) {
    FILE *f = fopen(path, "rb");
    char *buf;
    CHECK(f != NULL);
    buf = read_stream_all(f);
    CHECK(fclose(f) == 0);
    return buf;
}

static int run_cli_io(const char *const *args, const char *in_path, const char *out_path,
                      const char *err_path) {
#ifdef _WIN32
    char cmd[8192];
    size_t at = 0;
    STARTUPINFOA si = {0};
    PROCESS_INFORMATION pi = {0};
    SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
    HANDLE hin = INVALID_HANDLE_VALUE, hout, herr;
    DWORD exit_code = 255;

    for (size_t i = 0; args[i] != NULL; ++i) {
        if (i != 0) cmd[at++] = ' ';
        cmd[at++] = '"';
        for (const char *p = args[i]; *p != '\0'; ++p) {
            if (*p == '"') cmd[at++] = '\\';
            cmd[at++] = *p;
            CHECK(at + 8 < sizeof cmd);
        }
        cmd[at++] = '"';
    }
    cmd[at] = '\0';

    if (in_path != NULL) {
        hin = CreateFileA(in_path, GENERIC_READ, FILE_SHARE_READ, &sa, OPEN_EXISTING,
                          FILE_ATTRIBUTE_NORMAL, NULL);
        CHECK(hin != INVALID_HANDLE_VALUE);
    }
    hout = CreateFileA(out_path, GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    herr = CreateFileA(err_path, GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    CHECK(hout != INVALID_HANDLE_VALUE && herr != INVALID_HANDLE_VALUE);
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = in_path != NULL ? hin : GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = hout;
    si.hStdError = herr;
    CHECK(CreateProcessA(args[0], cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi) != 0);
    if (hin != INVALID_HANDLE_VALUE) CHECK(CloseHandle(hin) != 0);
    CHECK(CloseHandle(hout) != 0 && CloseHandle(herr) != 0);
    CHECK(WaitForSingleObject(pi.hProcess, 30000) == WAIT_OBJECT_0);
    CHECK(GetExitCodeProcess(pi.hProcess, &exit_code) != 0);
    CHECK(CloseHandle(pi.hProcess) != 0 && CloseHandle(pi.hThread) != 0);
    return (int)exit_code;
#else
    int in_fd = in_path != NULL ? open(in_path, O_RDONLY) : -1;
    int out_fd = open(out_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    int err_fd = open(err_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    pid_t pid;
    int status = 0;
    CHECK(in_path == NULL || in_fd >= 0);
    CHECK(out_fd >= 0 && err_fd >= 0);
    CHECK(fflush(NULL) == 0);
    pid = fork();
    CHECK(pid >= 0);
    if (pid == 0) {
        if ((in_fd >= 0 && dup2(in_fd, STDIN_FILENO) < 0) ||
            dup2(out_fd, STDOUT_FILENO) < 0 || dup2(err_fd, STDERR_FILENO) < 0) {
            _exit(126);
        }
        if (in_fd >= 0) close(in_fd);
        close(out_fd);
        close(err_fd);
        execv(args[0], (char *const *)args);
        _exit(127);
    }
    if (in_fd >= 0) close(in_fd);
    close(out_fd);
    close(err_fd);
    while (waitpid(pid, &status, 0) < 0) CHECK(errno == EINTR);
    CHECK(WIFEXITED(status));
    return WEXITSTATUS(status);
#endif
}

static void write_file_str(const char *path, const char *text) {
    FILE *f = fopen(path, "wb");
    size_t n = strlen(text);
    CHECK(f != NULL);
    CHECK(fwrite(text, 1, n, f) == n);
    CHECK(fclose(f) == 0);
}

int main(int argc, char **argv) {
    const char *exe = argc > 1 ? argv[1] : NULL;
    const char *gui_exe = argc > 2 ? argv[2] : NULL;
    char out_path[512], err_path[512], trace_path[512], repl_in[512], sem_dir[512];
    char *out_txt, *err_txt;

    CHECK(exe != NULL && *exe != '\0');
    setup_dir();
    CHECK(snprintf(out_path, sizeof out_path, "%s/out.txt", work_dir) > 0);
    CHECK(snprintf(err_path, sizeof err_path, "%s/err.txt", work_dir) > 0);
    CHECK(snprintf(trace_path, sizeof trace_path, "%s/run.tfdtrace", work_dir) > 0);
    CHECK(snprintf(repl_in, sizeof repl_in, "%s/repl.in", work_dir) > 0);
    CHECK(snprintf(sem_dir, sizeof sem_dir, "%s/sem", work_dir) > 0);
    CHECK(MKDIR(sem_dir) == 0 || errno == EEXIST);

    /* 1. Complete multi-module showcase + execution trace + replay */
    (void)remove(trace_path);
    {
        const char *args[] = {exe, "run", "examples/interpreter/complete.tfd", "--stdin-file",
                              "examples/interpreter/complete.stdin.txt", "--trace", trace_path,
                              NULL};
        CHECK(run_cli_io(args, NULL, out_path, err_path) == 0);
        out_txt = read_file_all(out_path);
        err_txt = read_file_all(err_path);
        CHECK(strcmp(out_txt,
                     "=== Ternfold Interpreter ===\nAda: 29\nadjusted=48:2\nAda: 29\nadjusted=48:2\n") ==
              0);
        CHECK(strcmp(err_txt, "") == 0);
        free(out_txt);
        free(err_txt);
    }
    {
        const char *args[] = {exe, "replay", trace_path, NULL};
        CHECK(run_cli_io(args, NULL, out_path, err_path) == 0);
        out_txt = read_file_all(out_path);
        CHECK(strstr(out_txt, "Trace: 7 events, 1 invocations, complete") != NULL);
        CHECK(strstr(out_txt, "writer") != NULL);
        CHECK(strstr(out_txt, "private-emission") != NULL);
        CHECK(strstr(out_txt, "accept") != NULL);
        free(out_txt);
    }

    /* 2. Core IR, visual AST tree, DFA trace, and visual semantic trace */
    {
        const char *core_args[] = {exe, "core", "examples/interpreter/complete.tfd", NULL};
        CHECK(run_cli_io(core_args, NULL, out_path, err_path) == 0);
        out_txt = read_file_all(out_path);
        CHECK(strstr(out_txt, "Core entry=") != NULL);
        free(out_txt);

        const char *dfa_args[] = {exe, "tokens", "examples/interpreter/complete.tfd", "--trace-dfa",
                                  NULL};
        CHECK(run_cli_io(dfa_args, NULL, out_path, err_path) == 0);
        out_txt = read_file_all(out_path);
        err_txt = read_file_all(err_path);
        CHECK(strstr(err_txt, "DFA ") != NULL);
        free(out_txt);
        free(err_txt);

        const char *ast_args[] = {exe, "ast", "examples/interpreter/complete.tfd", "--tree", NULL};
        CHECK(run_cli_io(ast_args, NULL, out_path, err_path) == 0);
        out_txt = read_file_all(out_path);
        CHECK(strstr(out_txt, "AST Visual Tree") != NULL);
        free(out_txt);

        const char *sem_args[] = {exe, "semantic", "examples/interpreter/complete.tfd",
                                  "--semantic-table", sem_dir, "--trace-semantic", NULL};
        CHECK(run_cli_io(sem_args, NULL, out_path, err_path) == 0);
        out_txt = read_file_all(out_path);
        CHECK(strstr(out_txt, "Edge: next.base -> adjusted") != NULL);
        CHECK(strstr(out_txt, "ASCII Ready Schedule: base -> adjusted") != NULL);
        free(out_txt);
    }

    /* 3. Rubric fixtures 1..7 and clean rollback on runtime fault (exit 3) */
    {
        static const struct {
            const char *tfd;
            const char *stdin_file;
            const char *expected_substr;
            int code;
        } cases[] = {
            {"examples/interpreter/input-output.tfd", "examples/interpreter/input-output.stdin.txt",
             "Hello, Ada Lovelace (BSCS 3-2 Group 1)", 0},
            {"examples/interpreter/assignments-and-machines.tfd", NULL, "prev=15,current=22,emits1=2", 0},
            {"examples/interpreter/conditions.tfd", NULL, "slow", 0},
            {"examples/interpreter/loops.tfd", NULL, "20", 0},
            {"examples/interpreter/declarations.tfd", NULL, "120", 0},
            {"examples/interpreter/modules/main.tfd", NULL, "module_total=85", 0},
            {"examples/interpreter/runtime-faults.tfd", NULL, "", 3}
        };
        for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
            const char *args[6] = {exe, "run", cases[i].tfd, NULL, NULL, NULL};
            if (cases[i].stdin_file != NULL) {
                args[3] = "--stdin-file";
                args[4] = cases[i].stdin_file;
            }
            CHECK(run_cli_io(args, NULL, out_path, err_path) == cases[i].code);
            out_txt = read_file_all(out_path);
            err_txt = read_file_all(err_path);
            if (cases[i].code == 0) {
                CHECK(strstr(out_txt, cases[i].expected_substr) != NULL);
                CHECK(strcmp(err_txt, "") == 0);
            } else {
                CHECK(strcmp(out_txt, "") == 0);
                CHECK(strstr(err_txt, "error[R002]") != NULL);
            }
            free(out_txt);
            free(err_txt);
        }
    }

    /* 4. Interactive REPL mode */
    write_file_str(repl_in, "let v = 21 * 2;\nv\n:quit\n");
    {
        const char *args[] = {exe, "repl", NULL};
        CHECK(run_cli_io(args, repl_in, out_path, err_path) == 0);
        out_txt = read_file_all(out_path);
        CHECK(strstr(out_txt, "42") != NULL);
        free(out_txt);
    }

#ifdef _WIN32
    /* 5. Native Win32 GUI self-test */
    if (gui_exe != NULL && *gui_exe != '\0') {
        const char *gargs[] = {gui_exe, "--self-test", NULL};
        CHECK(run_cli_io(gargs, NULL, out_path, err_path) == 0);
    }
#else
    (void)gui_exe;
#endif

    printf("interpreter_coursework: %zu checks passed\n", checks);
    return 0;
}
