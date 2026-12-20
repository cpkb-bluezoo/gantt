#!/bin/sh
set -e
cd "$(dirname "$0")"
expected='main-prepare;base-compile;main-compile;nested;all yes yes main base;'
actual=$(cat build/log.txt)
if [ "$actual" != "$expected" ]; then
    echo "expected: $expected"
    echo "actual:   $actual"
    exit 1
fi
case "$(cat build/path.txt)" in
    *common/base.xml) ;;
    *) echo "imported path not found"; exit 1 ;;
esac
echo "All import tests passed"
