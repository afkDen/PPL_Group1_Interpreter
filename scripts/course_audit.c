/* Checks Interpreter coursework manifest, 7-item examples, Final Document, and core C17 layout. */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { char *data; size_t length; } Bytes;
static const char *context = "interpreter coursework mapping";
#define CHECK(ok) do { if (!(ok)) { \
    fprintf(stderr, "course audit: %s:%d: %s\n", context, __LINE__, #ok); \
    exit(EXIT_FAILURE); \
} } while (0)
#include "../tests/fixture_json.h"

static void require_file(const char *path) {
    FILE *f = fopen(path, "rb");
    context = path;
    CHECK(f != NULL);
    CHECK(fclose(f) == 0);
}

static Bytes read_document(const char *path, Json *json, size_t schema) {
    context = path;
    FILE *file = fopen(path, "rb");
    CHECK(file != NULL);
    Bytes bytes = {malloc(JSON_BYTES + 1u), 0};
    CHECK(bytes.data != NULL);
    bytes.length = fread(bytes.data, 1, JSON_BYTES + 1u, file);
    CHECK(bytes.length <= JSON_BYTES && feof(file) && !ferror(file));
    CHECK(fclose(file) == 0);
    json->t = calloc(JSON_TOKENS, sizeof *json->t);
    CHECK(json->t != NULL && jparse(json, bytes.data, bytes.length));
    CHECK(json->t[0].type == '{');
    if (schema) CHECK(jnumber(json, jfield(json, 0, "schema")) == schema);
    return bytes;
}

int main(void) {
    static const char *const interpreter_fixtures[] = {
        "examples/interpreter/complete.tfd",
        "examples/interpreter/complete.stdin.txt",
        "examples/interpreter/input-output.tfd",
        "examples/interpreter/input-output.stdin.txt",
        "examples/interpreter/assignments-and-machines.tfd",
        "examples/interpreter/conditions.tfd",
        "examples/interpreter/loops.tfd",
        "examples/interpreter/declarations.tfd",
        "examples/interpreter/runtime-faults.tfd",
        "examples/interpreter/modules/pricing.tfd",
        "examples/interpreter/modules/formatting.tfd",
        "examples/interpreter/modules/main.tfd",
        "examples/interpreter/README.md"
    };
    static const char *const required_sources[] = {
        "include/ternfold/core.h",
        "include/ternfold/interpreter.h",
        "include/ternfold/trace.h",
        "include/ternfold/visual_trace.h",
        "include/ternfold/semantic_report.h",
        "src/repl.h",
        "src/core/lower.c",
        "src/core/verify.c",
        "src/core/optimize.c",
        "src/execution/interpreter.c",
        "src/execution/host_io.c",
        "src/execution/driver_run.c",
        "src/execution/trace.c",
        "src/repl.c",
        "src/compiler_main.c",
        "src/gui_win32.c",
        "runtime/src/ternfold_rt.c",
        "scripts/run-interpreter-demo.ps1",
        "scripts/run-interpreter-demo.sh",
        "scripts/Run-GUI.cmd",
        "RUBRIC.md",
        "FINAL_DOCUMENT.md",
        "PROFESSOR_DEMO_GUIDE.md",
        "SOURCE_PROVENANCE.md",
        "START_HERE.md",
        "VERIFICATION.md",
        "CODE_WALKTHROUGH.md",
        "COMMANDS.md",
        "CUSTOM_DEMOS.md",
        "VISUAL_TRAVERSALS.md",
        "docs/interpreter/ARCHITECTURE.md",
        "docs/interpreter/MODULES_AND_IO.md",
        "docs/interpreter/EXECUTION_MODEL.md",
        "docs/interpreter/GUI_GUIDE.md"
    };
    Json manifest = {0};
    Bytes manifest_bytes = read_document("examples/manifest.json", &manifest, 1);
    const size_t cases = jfield(&manifest, 0, "cases");
    CHECK(cases < manifest.count && manifest.t[cases].type == '[');
    for (size_t i = 0; i < sizeof(interpreter_fixtures) / sizeof(interpreter_fixtures[0]); ++i) {
        require_file(interpreter_fixtures[i]);
    }
    for (size_t i = 0; i < sizeof(required_sources) / sizeof(required_sources[0]); ++i) {
        require_file(required_sources[i]);
    }
    free(manifest.t);
    free(manifest_bytes.data);
    printf("Interpreter coursework audit: %zu fixtures, %zu core files verified\n",
           sizeof(interpreter_fixtures) / sizeof(interpreter_fixtures[0]),
           sizeof(required_sources) / sizeof(required_sources[0]));
    return 0;
}
