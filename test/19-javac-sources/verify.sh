#!/bin/sh
set -e
cd "$(dirname "$0")"
classes() {
    (cd "build/$1" && find . -name '*.class' | sort | tr '\n' ' ')
}
check() {
    if [ "$(classes "$1")" != "$2" ]; then
        echo "build/$1: expected '$2', got '$(classes "$1")'"
        exit 1
    fi
}
check added './p/A.class ./p/Later.class '
check included './p/A.class '
check excluded './p/A.class ./r/C.class '
check both './p/A.class '
[ -f build/copied/p/L10N.properties ]
[ ! -f build/copied/p/A.java ]
if gantt empty-sourcepath >/dev/null 2>&1; then
    echo "empty sourcepath was ignored"
    exit 1
fi
echo "All javac source selection tests passed"
