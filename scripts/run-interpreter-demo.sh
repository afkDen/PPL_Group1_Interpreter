#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
input_file=${1:-examples/interpreter/complete.tfd}
out_dir=${2:-demo-output}
stdin_file=${3:-examples/interpreter/complete.stdin.txt}

sh scripts/build.sh build
mkdir -p "$out_dir"
rm -f "$out_dir/exec.tfdtrace" "$out_dir/exec.tfdtrace.origins"

rc=0
if [ -n "$stdin_file" ] && [ -f "$stdin_file" ]; then
  ./build/ternfold run "$input_file" --stdin-file "$stdin_file" --trace "$out_dir/exec.tfdtrace" > "$out_dir/run-output.txt" 2> "$out_dir/run-diagnostics.txt" || rc=$?
else
  ./build/ternfold run "$input_file" --trace "$out_dir/exec.tfdtrace" > "$out_dir/run-output.txt" 2> "$out_dir/run-diagnostics.txt" || rc=$?
fi
if [ -f "$out_dir/exec.tfdtrace" ]; then
  ./build/ternfold replay "$out_dir/exec.tfdtrace" > "$out_dir/exec-replay.txt" 2> "$out_dir/replay-diagnostics.txt" || :
fi

./build/ternfold tokens "$input_file" --trace-dfa > "$out_dir/tokens.txt" 2> "$out_dir/dfa-trace.txt" || :
./build/ternfold ast "$input_file" --tree > "$out_dir/ast-tree.txt" 2> "$out_dir/ast-diagnostics.txt" || :
./build/ternfold semantic "$input_file" --semantic-table "$out_dir" --trace-semantic > "$out_dir/semantic-trace.txt" 2> "$out_dir/semantic-diagnostics.txt" || :
./build/ternfold core "$input_file" > "$out_dir/core-ir.txt" 2> "$out_dir/core-diagnostics.txt" || :

./build/ternfold run examples/interpreter/modules/main.tfd > "$out_dir/modules-output.txt" 2> "$out_dir/modules-diagnostics.txt"
./build/ternfold run examples/interpreter/runtime-faults.tfd > "$out_dir/fault-stdout.txt" 2> "$out_dir/fault-diagnostics.txt" || fault_rc=$?
test "${fault_rc:-0}" = 3

printf 'Demo complete. Outputs written to %s\n' "$out_dir"
exit "$rc"
