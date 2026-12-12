# A Create Launcher for Qt 6

The standalone application is `acreatelauncher_qt6`. Its menu entry is **A Create Launcher (Qt 6)** under Accessories or Utilities, depending on the desktop. Running it without arguments opens the application launcher form with the user's Desktop as the destination. Name autofill searches installed applications and Flatpak exports. Application launcher toggle and window placement options use `/usr/bin/atoggle`.

## Build and stage for review

The build needs CMake, a C++17 compiler, and Qt 6 Widgets development files, available as `cmake`, `g++`, and `qt6-base-dev` on Debian. The DEB build also uses `dpkg-dev` to calculate runtime dependencies. From the repository root, build and inspect the staged install as an ordinary user.

```sh
project=src/acreatelauncher/acreatelauncherQT6/acreatelauncher
work=$(mktemp -d)
cmake -S "$project" -B "$work/build" -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_TESTING=ON -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "$work/build" --parallel
ctest --test-dir "$work/build" --output-on-failure
DESTDIR="$work/stage" cmake --install "$work/build"
find "$work/stage" -type f -print
```

Build the separate `acreate-launcher-qt6` Debian package with CPack and inspect its contents before installing it.

```sh
cpack --config "$work/build/CPackConfig.cmake" -G DEB -B "$work/packages"
dpkg-deb --info "$work"/packages/acreate-launcher-qt6*.deb
dpkg-deb --contents "$work"/packages/acreate-launcher-qt6*.deb
```

The package installs the Qt 6 binary, a distinct application menu entry and icon, this guide, and the optional XFCE forwarding script in the package documentation directory. The administrator can install the package alongside `exo-utils` and open **A Create Launcher (Qt 6)** from the Applications menu.

## Exercise the XFCE editor interface

Run these examples in a desktop session. They use a temporary directory for the saved entries.

```sh
editor="$work/stage/usr/bin/acreatelauncher_qt6"
mkdir -p "$work/examples"

# Create an application launcher in a folder supplied as a file URI.
"$editor" --create-new --type Application --name 'Terminal test' \
    --command 'x-terminal-emulator' --icon utilities-terminal \
    --print-saved-uri "file://$work/examples"

# Create a URL launcher at an explicit path and open it again for editing.
"$editor" -c -t Link --name 'Xfce documentation' \
    --url https://docs.xfce.org/ "$work/examples/Xfce docs.desktop"
"$editor" --print-saved-uri "$work/examples/Xfce docs.desktop"

# Create an XDG menu directory descriptor.
"$editor" -c -t Directory --name 'Accessories' \
    --icon folder "$work/examples/Accessories.directory"
```

The editor accepts a local file path or `file:///` URI. `--create-new` (`-c`) starts a new entry and `--type` (`-t`) selects `Application`, `Link`, or `Directory`. Pass an existing file to edit it in place, preserving fields and sections outside the edit. The available field presets are `--name`, `--comment`, `--command`, `--url`, and `--icon`. XFCE can pass `--display` and an X11 `--xid` for the parent window. Use `--help` for usage and `--version` (`-V`) for the build version.

After a successful save, `--print-saved-uri` writes one percent-encoded `file:///` URI and a newline to standard output. Cancel exits with standard output empty. XFCE uses this output to locate the saved entry. [Xfdesktop editor invocation](https://raw.githubusercontent.com/xfce-mirror/xfdesktop/xfdesktop-4.20.1/src/xfdesktop-file-utils.c)

For launcher trust, the editor uses the SHA-256 checksum expected by XFCE when writable GVFS metadata is available. It records trust for new launchers and refreshes it when a previously trusted launcher is edited. A saved file can still require XFCE's launcher confirmation if the session cannot write GVFS metadata. [XFCE launcher trust API](https://developer.xfce.org/libxfce4util/libxfce4util-GIO-Extensions.html)

## Optional administrator integration

XFCE 4.20 searches the desktop process's `PATH` for `exo-desktop-item-edit`. The package provides a forwarding script at `/usr/share/doc/acreate-launcher-qt6/examples/exo-desktop-item-edit`. It resolves `acreatelauncher_qt6` on `PATH` and falls back to `/usr/bin/exo-desktop-item-edit` when the Qt editor is unavailable. The script is available for an administrator-controlled test session. [Xfdesktop editor invocation](https://raw.githubusercontent.com/xfce-mirror/xfdesktop/xfdesktop-4.20.1/src/xfdesktop-file-utils.c)

For a pilot, copy the script to a directory dedicated to the test session and place that directory first on the session's `PATH` before XFCE starts. The installed editor remains available from its own menu entry. Verify the desktop's **Create Launcher**, **Edit Launcher**, and **Create URL Link** actions, plus editing a panel launcher. Restore the normal XFCE session `PATH` to return those actions to Exo.
