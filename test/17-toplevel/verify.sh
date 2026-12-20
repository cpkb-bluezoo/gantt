#!/bin/sh
set -e
cd "$(dirname "$0")"
[ "$(cat build/early.txt)" = "early 1.2.3" ]
[ "$(cat build/env.txt)" = "true" ]
actual=$(cat build/log.txt)
if [ "$actual" != '1.2.3 found 1.2.3 ${absent} 4.5 z' ]; then
    echo "actual: $actual"
    exit 1
fi
if gantt -f failing.xml >/dev/null 2>&1; then
    echo "a failing project-level task should fail the build"
    exit 1
fi
echo "All project-level task tests passed"
