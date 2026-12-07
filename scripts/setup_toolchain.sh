#!/usr/bin/env bash
# Reproduces the dev environment (Ubuntu). Installs PSPDEV toolchain to /opt/pspdev, xorriso, and builds PPSSPPHeadless.
set -e
if [ ! -x /opt/pspdev/bin/psp-gcc ]; then
  mkdir -p /opt/pspdev-dl && cd /opt/pspdev-dl
  curl -L -o pspdev.tar.gz https://github.com/pspdev/pspdev/releases/latest/download/pspdev-ubuntu-latest-x86_64.tar.gz
  tar -xzf pspdev.tar.gz -C /opt/pspdev-dl && mv /opt/pspdev-dl/pspdev /opt/pspdev
fi
apt-get update && apt-get install -y xorriso cmake ninja-build libsdl2-dev libgl1-mesa-dev libglu1-mesa-dev libpng-dev libzip-dev zlib1g-dev
if [ ! -x /opt/ppsspp/build/PPSSPPHeadless ]; then
  cd /opt; [ -d ppsspp ] || git clone --recursive --depth 1 https://github.com/hrydgard/ppsspp ppsspp
  mkdir -p ppsspp/build && cd ppsspp/build
  cmake -G Ninja -DHEADLESS=ON -DHEADLESS_CROSS=ON -DUSING_QT_UI=OFF -DUSE_FFMPEG=OFF -DCMAKE_BUILD_TYPE=Release ..
  ninja -j"$(nproc)" PPSSPPHeadless
fi
echo "export PSPDEV=/opt/pspdev PATH=/opt/pspdev/bin:\$PATH"
