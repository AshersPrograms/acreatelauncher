# atoggle in C++ with Qt 6

Open the `CMakeLists.txt` in this directory from **File → Open File or Project** in Qt Creator. Select a Linux Desktop kit with Qt 6.2 or newer and a C++17 compiler, then choose **Configure Project** and **Build Project**.

The build produces an executable named `atoggle`. For a quick check, set the run arguments to `--help` under **Projects → Run**, then click **Run**. To check for an existing application without starting or stopping it, use `--status -p <executable>`.

The program uses Qt Core. Window placement and closing use `wmctrl` on X11, and minimization uses `xdotool`. Flatpak window matching uses the X11 and X-Resource runtime libraries. Stopping a verified background process requires Linux PID file descriptor support.

Building from Qt Creator leaves the packaged Python executable in place. The new binary accepts the same command name and flags and reads the same launch state under `$XDG_STATE_HOME/atoggle` or `~/.local/state/atoggle`.

To run the existing command-line tests against the new binary, run this from the repository root with the path to your build output.

```sh
ATOGGLE_TEST_BINARY=/path/to/build/atoggle python3 -m unittest discover -s tests -v
```
