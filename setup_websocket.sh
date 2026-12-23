#!/bin/bash
set -e

echo "=== AILLE Framework WebSocket Setup ==="
repo_root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
mkdir -p external

WEBSOCKETPP_VERSION="0.8.2"
ASIO_VERSION="asio-1-28-0"

cleanup() {
    rm -rf external/.websocketpp.tmp external/.asio.tmp
}
trap cleanup EXIT

# Download websocketpp
echo "Downloading websocketpp..."
if [ ! -f "external/websocketpp/websocketpp/config/asio_no_tls.hpp" ]; then
    rm -rf external/websocketpp external/.websocketpp.tmp
    git clone --depth 1 --branch "$WEBSOCKETPP_VERSION" \
        https://github.com/zaphoyd/websocketpp.git external/.websocketpp.tmp
    mv external/.websocketpp.tmp external/websocketpp
else
    echo "websocketpp ${WEBSOCKETPP_VERSION} already exists."
fi

# WebSocket++ 0.8.2 spells several template constructors with template-ids,
# which GCC rejects in C++20. Apply the compatibility patch idempotently.
websocketpp_dir="$repo_root/external/websocketpp"
compat_patch="$repo_root/patches/websocketpp-cxx20.patch"
if git -C "$websocketpp_dir" apply --reverse --check "$compat_patch" >/dev/null 2>&1; then
    echo "WebSocket++ C++20 compatibility patch already applied."
elif git -C "$websocketpp_dir" apply --check "$compat_patch" >/dev/null 2>&1; then
    git -C "$websocketpp_dir" apply "$compat_patch"
    echo "Applied WebSocket++ C++20 compatibility patch."
else
    echo "Unable to apply WebSocket++ C++20 compatibility patch." >&2
    exit 1
fi

# Download standalone ASIO (websocketpp can use it instead of boost)
echo "Downloading standalone ASIO..."
if [ ! -f "external/asio/asio/include/asio.hpp" ]; then
    rm -rf external/asio external/.asio.tmp
    git clone --depth 1 --branch "$ASIO_VERSION" \
        https://github.com/chriskohlhoff/asio.git external/.asio.tmp
    mv external/.asio.tmp external/asio
else
    echo "ASIO ${ASIO_VERSION} already exists."
fi

echo "=== Setup Complete ==="
