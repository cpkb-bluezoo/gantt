#!/bin/sh
set -e
cd "$(dirname "$0")"
check() {
    actual=$(ls -ld "build/$1" | cut -c2-10)
    if [ "$actual" != "$2" ]; then
        echo "build/$1: expected '$2', got '$actual'"
        exit 1
    fi
}
check a rwxr-xr-x
check b rwx------
check c r--r--r--
check d rw-r--rw-
check e rw-r--r--
check f rwxr-xr-x
check g rw-------
check h rwxr-xr--
check i ---------
check j rwxr-x---
check tree/sub/x rw-r-----
if gantt invalid >/dev/null 2>&1; then
    echo "an invalid mode should fail"
    exit 1
fi
echo "All symbolic chmod tests passed"
