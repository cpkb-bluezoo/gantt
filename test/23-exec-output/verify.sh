#!/bin/sh
cd "$(dirname "$0")"
if ! timeout 60 gantt noisy >noisy.log 2>&1; then
    echo "a command writing much to stderr failed or hung"
    exit 1
fi
grep -q finished noisy.log || { echo "stdout was lost"; exit 1; }
echo "All process output tests passed"
