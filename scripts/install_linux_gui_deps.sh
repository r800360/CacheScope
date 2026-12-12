#!/usr/bin/env bash
set -euo pipefail

# Use the distribution archive over HTTPS when this runner has an Azure mirror list.
if [[ -f /etc/apt/sources.list.d/ubuntu.sources ]]; then
    sudo sed -i 's|mirror+file:/etc/apt/apt-mirrors.txt|https://archive.ubuntu.com/ubuntu|g' \
        /etc/apt/sources.list.d/ubuntu.sources
fi
apt_options=(-o Acquire::Retries=3 -o Acquire::http::Timeout=30 -o Acquire::https::Timeout=30)
sudo apt-get "${apt_options[@]}" update
sudo apt-get "${apt_options[@]}" install -y --no-install-recommends \
    autoconf autoconf-archive automake build-essential libltdl-dev libtool pkg-config \
    libgl1-mesa-dev libglu1-mesa-dev libx11-dev libxext-dev libxft-dev libxrandr-dev \
    libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxtst-dev libwayland-dev \
    libxkbcommon-dev wayland-protocols libegl1-mesa-dev libibus-1.0-dev \
    libasound2-dev libpulse-dev libudev-dev xvfb xauth libgl1-mesa-dri
