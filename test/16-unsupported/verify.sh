#!/bin/sh
cd "$(dirname "$0")"
output=$(gantt 2>&1) || exit 1
case "$output" in
    *"unsupported top-level element <nosuchthing>"*) ;;
    *) echo "no warning for <nosuchthing>"; exit 1 ;;
esac
case "$output" in
    *"<description>"*) echo "<description> must not be reported"; exit 1 ;;
esac
echo "All unsupported element tests passed"
