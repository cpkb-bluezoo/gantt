#!/bin/sh
set -e
cd "$(dirname "$0")"
entries() {
    jar tf "$1" | grep -v -e '/$' -e '^META-INF/' | LC_ALL=C sort -u | tr '\n' ' '
}
check() {
    if [ "$(entries "$1")" != "$2" ]; then
        echo "$1: expected '$2', got '$(entries "$1")'"
        exit 1
    fi
}
check build/sets.jar 'p/A$1.txt p/A.txt q/B.txt '
check build/base.jar 'p/A$1.txt p/A.txt p/skip.txt '
check build/patterns.jar 'pkg/root.properties pkg/sub/deep/low.properties pkg/sub/mid.properties '
check build/middle.jar 'pkg/sub/deep/low.properties pkg/sub/deep/other.txt pkg/sub/mid.properties '
check build/defaults.jar 'pkg/root.properties pkg/sub/deep/low.properties pkg/sub/deep/other.txt pkg/sub/mid.properties '
check build/everything.jar 'pkg/.DS_Store pkg/backup~ pkg/root.properties pkg/sub/deep/low.properties pkg/sub/deep/other.txt pkg/sub/mid.properties '
# what a reader of the archive sees: the later file, unless preserving
[ "$(unzip -p build/sets.jar p/A.txt | tail -n 1)" = "duplicate" ]
[ "$(unzip -p build/first.jar p/A.txt | head -n 1)" = "a" ]
version=$(unzip -p build/base.jar META-INF/MANIFEST.MF | tr -d '\r' | grep '^Implementation-Version')
if [ "$version" != "Implementation-Version: 1.2" ]; then
    echo "manifest: $version"
    exit 1
fi
echo "All jar fileset tests passed"
