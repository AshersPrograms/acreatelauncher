#!/usr/bin/env bash
set -euo pipefail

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

install -Dm644 -- "$root/DEBIAN/control" "$stage/DEBIAN/control"

mkdir -p -- "$stage/usr/bin" "$stage/usr/share/pixmaps"
for program in acreatelauncher acreatelauncher.sh acreatelauncher_qt5 atoggle; do
    install -m755 -- "$root/aCreateLauncher/usr/bin/$program" "$stage/usr/bin/$program"
done

install -Dm644 -- "$root/applications/acreatelauncher.desktop" \
    "$stage/usr/share/applications/acreatelauncher.desktop"
gzip -n -9 -c -- "$root/man/man1/atoggle.1" |
    install -Dm644 -- /dev/stdin "$stage/usr/share/man/man1/atoggle.1.gz"
install -m644 -- "$root/pixmaps/"*.png "$stage/usr/share/pixmaps/"

for directory in "$root/icons/"[0-9]*x[0-9]* "$root/icons/HighContrast/"*; do
    [[ -d $directory ]] || continue
    theme=hicolor
    if [[ $directory == "$root/icons/HighContrast/"* ]]; then
        theme=HighContrast
    fi
    destination=$stage/usr/share/icons/$theme/${directory##*/}/apps
    mkdir -p -- "$destination"
    install -m644 -- "$directory/"* "$destination/"
done

dpkg-deb --root-owner-group --build "$stage" "$output"
