#!/bin/zsh
# Builds foo_nowbar.component for macOS 15+.
#   ./scripts/build_macos.sh                # downloads the SDK, builds everything
#   SDK_VERSION=2026-10-01 ./scripts/build_macos.sh
#   SDK_ROOT=/path/to/extracted/sdk ./scripts/build_macos.sh   # use an existing SDK
set -euo pipefail

root=${0:a:h:h}
sdk_version=${SDK_VERSION:-2026-10-01}
sdk_url="https://www.foobar2000.org/downloads/SDK-${sdk_version}.7z"
sdk_root=${SDK_ROOT:-"$root/third_party/foobar2000-sdk"}
arch=$(uname -m)   # arm64 or x86_64; set ARCH=... to override
arch=${ARCH:-$arch}

if [[ ! -f "$sdk_root/foobar2000/SDK/foobar2000.h" ]]; then
    if command -v 7zz >/dev/null 2>&1; then seven=7zz
    elif command -v 7z >/dev/null 2>&1; then seven=7z
    else echo "7-Zip required: brew install sevenzip" >&2; exit 1; fi
    mkdir -p "$root/third_party"
    curl -fL "$sdk_url" -o "$root/third_party/sdk.7z"
    "$seven" x -y "$root/third_party/sdk.7z" "-o$sdk_root" >/dev/null
fi

build_sdk() {  # <xcodeproj> <name>
    echo "==> building SDK part: $2"
    # -alltargets can't be combined with -derivedDataPath, so redirect outputs with SYMROOT/OBJROOT.
    xcodebuild -project "$1" -alltargets -configuration Release \
        SYMROOT="$root/build-sdk/$2/products" OBJROOT="$root/build-sdk/$2/obj" \
        ARCHS="$arch" ONLY_ACTIVE_ARCH=NO MACOSX_DEPLOYMENT_TARGET=15.0 \
        CODE_SIGNING_ALLOWED=NO -quiet build
}
build_sdk "$sdk_root/pfc/pfc.xcodeproj" pfc
build_sdk "$sdk_root/foobar2000/SDK/foobar2000_SDK.xcodeproj" sdk
build_sdk "$sdk_root/foobar2000/shared/shared.xcodeproj" shared
build_sdk "$sdk_root/foobar2000/foobar2000_component_client/foobar2000_component_client.xcodeproj" client

find_lib() { find "$root/build-sdk/$1" -name "$2" -path '*Release*' -not -path '*iphone*' | head -n 1; }
libs="$(find_lib sdk 'libfoobar2000_SDK.a');$(find_lib client 'libfoobar2000_component_client.a');$(find_lib shared 'libshared.a');$(find_lib pfc 'libpfc*.a')"
echo "SDK libraries: $libs"
if [[ "$libs" == *";;"* || "$libs" == ";"* || "$libs" == *";" ]]; then
    echo "Could not locate every SDK library under $root/build-sdk" >&2; exit 1
fi

cmake -S "$root" -B "$root/build-mac" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 -DCMAKE_OSX_ARCHITECTURES="$arch" \
    -DFOOBAR2000_SDK_ROOT="$sdk_root" -DFOOBAR2000_SDK_LIBRARIES="$libs"
cmake --build "$root/build-mac" --parallel

echo "Built: $root/build-mac/foo_nowbar.component"
