#!/bin/sh
set -e
cd "$(dirname "$0")"
files() {
    [ -d "build/$1" ] || return 0
    (cd "build/$1" && find . -type f | LC_ALL=C sort | tr '\n' ' ')
}
check() {
    if [ "$(files "$1")" != "$2" ]; then
        echo "build/$1: expected '$2', got '$(files "$1")'"
        exit 1
    fi
}
check copied './a/b/deep.txt ./top.txt '
check two './b/deep.txt ./top.txt '
check flat './deep.txt ./top.txt '
check moved './a/b/deep.txt ./top.txt '
check staging ''
echo "All copy layout tests passed"
