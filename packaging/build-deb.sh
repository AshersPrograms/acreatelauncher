#!/usr/bin/env bash
set -euo pipefail
umask 022

if (( $# > 1 )); then
    printf 'Usage: %s [output-directory]\n' "$0" >&2
    exit 2
fi

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
output=${1:-"$root/build"}
mkdir -p -- "$output"
output=$(cd -- "$output" && pwd)
stage=$(mktemp -d -- "$output/.acreatelauncher-package.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT
chmod 755 -- "$stage"

install -Dm644 -- "$root/packaging/DEBIAN/control" "$stage/DEBIAN/control"

mkdir -p -- "$stage/usr/bin" "$stage/usr/share/pixmaps"
for program in acreatelauncher acreatelauncher_qt5; do
    install -m755 -- "$root/packaging/bin/$program" "$stage/usr/bin/$program"
done
install -m755 -- "$root/bash/acreatelauncher" "$stage/usr/bin/acreatelauncher.sh"
install -m755 -- "$root/atoggle/python/atoggle" "$stage/usr/bin/atoggle"

install -Dm644 -- "$root/common/desktop/acreatelauncher.desktop" \
    "$stage/usr/share/applications/acreatelauncher.desktop"
gzip -n -9 -c -- "$root/man/man1/atoggle.1" |
    install -Dm644 -- /dev/stdin "$stage/usr/share/man/man1/atoggle.1.gz"
install -m644 -- "$root/common/pixmaps/"*.png "$stage/usr/share/pixmaps/"

for directory in "$root/common/icons/"[0-9]*x[0-9]* "$root/common/icons/HighContrast/"*; do
    [[ -d $directory ]] || continue
    theme=hicolor
    if [[ $directory == "$root/common/icons/HighContrast/"* ]]; then
        theme=HighContrast
    fi
    destination=$stage/usr/share/icons/$theme/${directory##*/}/apps
    mkdir -p -- "$destination"
    install -m644 -- "$directory/"* "$destination/"
done

dpkg-deb --root-owner-group --build "$stage" "$output"
