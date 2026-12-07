#!/usr/bin/env bash
set -e
export PSPDEV=/opt/pspdev PATH=/opt/pspdev/bin:$PATH
cd "$(dirname "$0")/.."; mkdir -p build; cd build; psp-cmake .. >/dev/null; make 2>&1 | grep -E "error|warning|Built" || true; cd ..
scripts/make_iso.sh | tail -1
