#!/bin/sh
set -e
cd "$(dirname "$0")"
check() {
    actual=$(od -An -c "build/$1" | tr -s ' \n' ' ')
    expected=$(printf "$2" | od -An -c | tr -s ' \n' ' ')
    if [ "$actual" != "$expected" ]; then
        echo "build/$1: expected '$expected', got '$actual'"
        exit 1
    fi
}
check inplace/sub/run.bat 'one\r\ntwo\r\n'
check inplace/mixed.txt 'one\ntwo\r\nthree\rfour'
check unix/mixed.txt 'one\ntwo\nthree\nfour\n'
check unix/dos.old 'last\n'
check unix/empty.txt '\n'
check asis/mixed.txt 'one\r\ntwo\r\nthree\r\nfour'
check single/mixed.txt 'one\rtwo\rthree\rfour\r'
[ ! -e build/unix/sub/run.bat ]
[ "$(od -An -c data/mixed.txt | tr -d ' \n')" = 'one\ntwo\r\nthree\rfour' ]
echo "All fixcrlf tests passed"
