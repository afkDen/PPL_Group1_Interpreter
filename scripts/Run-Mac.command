#!/bin/sh
set -eu
caller_pwd=$PWD
cd "$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
case "$(uname -m)" in
  arm64) target=macos-arm64 ;;
  x86_64) target=macos-x64 ;;
  *) echo 'Supported Macs: Apple Silicon (arm64) or Intel (x86_64).' >&2; exit 2 ;;
esac
mkdir -p demo-output
bin="./bin/$target/ternfold"

if [ "$#" -eq 0 ] || [ "${1-}" = "--demo" ] || [ "${1-}" = "--batch" ]; then
  samp_dir="samples"
  [ -f "$samp_dir/complete.tfd" ] || samp_dir="source/examples/interpreter"
  rm -f demo-output/exec.tfdtrace demo-output/exec.tfdtrace.origins
  printf '=== Step 1: Complete Showcase (Modules, I/O, Machine, Trace & Replay) ===\n'
  "$bin" run "$samp_dir/complete.tfd" --stdin-file "$samp_dir/complete.stdin.txt" --trace demo-output/exec.tfdtrace > demo-output/run-output.txt 2> demo-output/run-diagnostics.txt
  "$bin" replay demo-output/exec.tfdtrace > demo-output/exec-replay.txt 2> demo-output/replay-diagnostics.txt

  printf '=== Step 2: Visual Stage Traversals (DFA, AST Tree, Semantic DAG, Core IR) ===\n'
  "$bin" tokens "$samp_dir/complete.tfd" --trace-dfa > demo-output/tokens.txt 2> demo-output/dfa-trace.txt || :
  "$bin" ast "$samp_dir/complete.tfd" --tree > demo-output/ast-tree.txt 2> demo-output/ast-diagnostics.txt || :
  "$bin" semantic "$samp_dir/complete.tfd" --semantic-table demo-output --trace-semantic > demo-output/semantic-trace.txt 2> demo-output/semantic-diagnostics.txt || :
  "$bin" core "$samp_dir/complete.tfd" > demo-output/core-ir.txt 2> demo-output/core-diagnostics.txt || :

  printf '=== Step 3: Multi-File Modules & Clean Fault Rollback (R002) ===\n'
  "$bin" run "$samp_dir/modules/main.tfd" > demo-output/modules-output.txt 2> demo-output/modules-diagnostics.txt
  "$bin" run "$samp_dir/runtime-faults.tfd" > demo-output/fault-stdout.txt 2> demo-output/fault-diagnostics.txt || :

  printf 'Done. Outputs written to "%s/demo-output/"\n' "$PWD"
  if [ "$#" -eq 0 ] && [ -t 0 ]; then
    printf 'Press Return to close.\n'
    read -r unused || :
  fi
  exit 0
fi

case "$1" in
  /*) input_file="$1" ;;
  *) input_file="$caller_pwd/$1" ;;
esac
stdin_file=""
if [ "${2-}" != "" ] && [ "${2-}" != "--batch" ]; then
  case "$2" in
    /*) stdin_file="$2" ;;
    *) stdin_file="$caller_pwd/$2" ;;
  esac
fi

rm -f demo-output/exec.tfdtrace demo-output/exec.tfdtrace.origins
printf '=== Running Custom Program (%s) ===\n' "$input_file"
rc=0
if [ -n "$stdin_file" ]; then
  "$bin" run "$input_file" --stdin-file "$stdin_file" --trace demo-output/exec.tfdtrace > demo-output/run-output.txt 2> demo-output/run-diagnostics.txt || rc=$?
else
  "$bin" run "$input_file" --trace demo-output/exec.tfdtrace > demo-output/run-output.txt 2> demo-output/run-diagnostics.txt || rc=$?
fi
"$bin" tokens "$input_file" --trace-dfa > demo-output/tokens.txt 2> demo-output/dfa-trace.txt || :
"$bin" ast "$input_file" --tree > demo-output/ast-tree.txt 2> demo-output/ast-diagnostics.txt || :
"$bin" semantic "$input_file" --trace-semantic > demo-output/semantic-trace.txt 2> demo-output/semantic-diagnostics.txt || :
"$bin" core "$input_file" > demo-output/core-ir.txt 2> demo-output/core-diagnostics.txt || :
if [ -f demo-output/exec.tfdtrace ]; then
  "$bin" replay demo-output/exec.tfdtrace > demo-output/exec-replay.txt 2> demo-output/replay-diagnostics.txt || :
fi
printf 'Done. Outputs written to "%s/demo-output/"\n' "$PWD"
exit "$rc"
