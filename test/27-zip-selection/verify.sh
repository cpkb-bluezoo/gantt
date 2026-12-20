#!/bin/sh
set -e
cd "$(dirname "$0")"
entries() {
    unzip -Z1 "build/$1" | grep -v '/$' | LC_ALL=C sort | tr '\n' ';'
}
check() {
    if [ "$(entries "$1")" != "$2" ]; then
        echo "build/$1: expected '$2', got '$(entries "$1")'"
        exit 1
    fi
}
check attributes.zip 'keep/a.txt;keep/sub dir/b c.txt;'
check nested.zip 'keep/a.txt;keep/sub dir/b c.txt;'
check sets.zip 'a.log;a.txt;o.txt;sub dir/b c.txt;'
check sequential.zip 'top.txt;'
check fresh.zip 'top.txt;'
unzip -Z1 build/attributes.zip | grep -qx 'keep/sub dir/' || { echo "no directory entries"; exit 1; }
echo "All zip selection tests passed"
