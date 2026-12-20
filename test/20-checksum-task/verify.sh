#!/bin/sh
set -e
cd "$(dirname "$0")"
md5=900150983cd24fb0d6963f7d28e17f72
sha1=a9993e364706816aba3e25717850c26c9cd0d89d
sha256=ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad
check() {
    if [ "$(cat "$1")" != "$2" ]; then
        echo "$1: expected '$2', got '$(cat "$1")'"
        exit 1
    fi
}
check build/abc.txt.MD5 $md5
check build/sums/abc.txt.digest $sha1
check build/abc.txt.SHA-256 $sha256
check build/empty.txt.SHA-256 e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855
check build/log.txt "$sha256 $sha1 true false true"
if gantt missing >/dev/null 2>&1; then
    echo "a missing file should fail"
    exit 1
fi
echo "All checksum task tests passed"
