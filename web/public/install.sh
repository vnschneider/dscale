#!/bin/sh
# Install the upstream DScale v0.1.0 package using Deepin's APT adapter.
set -eu
if [ ! -r /etc/os-release ]; then
    echo 'DScale requires Deepin 25 amd64.' >&2
    exit 1
fi
. /etc/os-release
if [ "${ID:-}" != deepin ] || [ "${VERSION_ID:-}" != 25 ] || [ "$(dpkg --print-architecture)" != amd64 ]; then
    echo 'This installer supports Deepin 25 amd64 only.' >&2
    exit 1
fi
file=dscale_0.1.0-1_amd64.deb
tmp=$(mktemp -d)
trap 'rm -f "$tmp/$file"; rmdir "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
curl --fail --location --silent --show-error --proto '=https' --proto-redir '=https' \
    "https://github.com/vnschneider/dscale/releases/download/v0.1.0/$file" -o "$tmp/$file"
printf '%s  %s\n' 'e10e681aac35f1311978111c687073e516dff232b0cd9650e11236755702e892' "$tmp/$file" | sha256sum -c -
if [ "$(id -u)" -eq 0 ]; then
    apt install "$tmp/$file"
else
    sudo apt install "$tmp/$file"
fi
