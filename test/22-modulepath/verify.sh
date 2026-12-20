#!/bin/sh
set -e
cd "$(dirname "$0")"
[ -f build/nested/module-info.class ]
[ -f build/reference/module-info.class ]
[ -f build/attribute/module-info.class ]
[ -f build/all/module-info.class ]
echo "All module path tests passed"
