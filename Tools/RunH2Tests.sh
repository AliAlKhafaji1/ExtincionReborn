#!/usr/bin/env bash
set -euo pipefail
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
for source in Tools/H2*Tests.cpp; do
    echo "$(basename "$source")"
    "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined "$source" -o "$tmp/test"
    "$tmp/test"
done
