#!/bin/sh
set -e
cd "$(dirname "$0")"
[ -f build/tree/keep.txt ]
[ ! -f build/tree/sub/a.class ]
echo "All delete fileset tests passed"
