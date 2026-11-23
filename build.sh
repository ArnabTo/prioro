#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
g++ -std=c++17 -O2 -DCURL_STATICLIB -static src/main.cpp $(pkg-config --static --libs libcurl) -o build/prioro
echo "OK: build/prioro"
