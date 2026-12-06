#!/bin/bash
# V.O.I.D Link AI — Dependency Installation Script
# Run with: sudo ./scripts/install_deps.sh

set -e

echo "Installing V.O.I.D Link AI dependencies..."

# System packages
dnf install -y \
    cmake \
    gcc-c++ \
    python3-devel \
    alsa-lib-devel \
    vosk-devel \
    pkgconfig

# Python packages
pip3 install -r requirements.txt
pip3 install pyserial crcmod

echo "Dependencies installed successfully!"
echo ""
echo "To build:"
echo "  mkdir -p build && cd build"
echo "  cmake .."
echo "  make -j\$(nproc)"