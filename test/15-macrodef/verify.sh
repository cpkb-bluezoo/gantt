#!/bin/sh
set -e
cd "$(dirname "$0")"
expected='one.;resolved?;picked *.txt!;picked *.dat!;in-sequential.;'
actual=$(cat build/log.txt)
if [ "$actual" != "$expected" ]; then
    echo "expected: $expected"
    echo "actual:   $actual"
    exit 1
fi
[ -f build/txt/a.txt ]
[ ! -f build/txt/b.dat ]
[ -f build/dat/b.dat ]
[ ! -f build/dat/a.txt ]
for target in missing-attribute unknown-attribute; do
    if gantt "$target" >/dev/null 2>&1; then
        echo "target $target should have failed"
        exit 1
    fi
done
echo "All macrodef tests passed"
