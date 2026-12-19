#!/usr/bin/env python3
"""
Extensive atoggle regression and integration tests.

Run:
    python3 tests/test_atoggle.py

Explicit executable:
    ATOGGLE_TEST_BINARY=/usr/bin/atoggle python3 tests/test_atoggle.py

Enable real package client tests:
    ATOGGLE_PACKAGE_TESTS=1 python3 tests/test_atoggle.py

Machine-readable results:
    ATOGGLE_JSON=1 python3 tests/test_atoggle.py > results.jsonl

Run individual tests:
    python3 tests/test_atoggle.py -k handoff

Run as an ordinary user, preferably in a disposable test environment.
"""

from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import runpy
import shutil
import signal
import subprocess
import tempfile
import time
import unittest
from unittest.mock import Mock, patch
import shlex
import sys


# ============================================================
# Executable discovery
# ============================================================

HERE = Path(__file__).resolve().parent


def locate():
    override = os.environ.get("ATOGGLE_TEST_BINARY")

    if override:
        return Path(override).expanduser().resolve()

    for p in (
        HERE.parent / "aCreateLauncher/usr/bin/atoggle",
        HERE / "atoggle",
        HERE.parent / "build/atoggle",
        HERE / "build/atoggle",
    ):
        if p.is_file() and os.access(p, os.X_OK):
            return p.resolve()

    return Path("/usr/bin/atoggle")


ATOGGLE = locate()
PYTHON_ATOGGLE = ATOGGLE


# ============================================================
# Disposable application
# ============================================================

APPLICATION = """#!/usr/bin/env python3
import json
import os
from pathlib import Path
import subprocess
import sys
import time

root = Path(os.environ["ATOGGLE_TEST_ROOT"])
name = Path(sys.argv[0]).name

def register(pid, name):
    entry = root / "processes" / f"{pid}.json"
    data = {"pid": pid, "name": name, "args": sys.argv[1:]}
    temporary = entry.with_suffix(".tmp")
    temporary.write_text(json.dumps(data))
    temporary.replace(entry)

register(os.getpid(), name)

child = None

if name in {"examples", "detached-examples"}:
    child = subprocess.Popen([str(root / "bin/yad"), "20"])
    register(child.pid, "yad")

    if name == "detached-examples":
        sys.exit(0)

while root.exists() and (child is None or child.poll() is None):
    time.sleep(0.1)
"""


# ============================================================
# Simulated window manager
# ============================================================

WINDOW_MANAGER = """#!/usr/bin/env python3
import json
import os
from pathlib import Path
import signal
import sys

root = Path(os.environ["ATOGGLE_TEST_ROOT"])
args = sys.argv[1:]

windows = {
    "kate": (
        "0x11000001",
        "kate.kate",
        "examples.sh — Kate",
    ),
    "firefox": (
        "0x11000002",
        "Navigator.firefox",
        os.environ.get(
            "ATOGGLE_TEST_FIREFOX_TITLE",
            "Examples — Firefox"
        ),
    ),
    "yad": (
        "0x11000003",
        "yad.Yad",
        "Examples",
    ),
    "elnisig": (
        "0x11000005",
        "elnisig.Elnisig",
        "Elnisig Game Hub",
    ),
}

rows = []

for entry in sorted((root / "processes").glob("*.json")):
    data = json.loads(entry.read_text())
    pid = data["pid"]

    try:
        state = (
            Path(f"/proc/{pid}/stat")
            .read_text()
            .rsplit(")", 1)[1]
            .split()[0]
        )
    except FileNotFoundError:
        continue

    if state != "Z" and data["name"] in windows:
        wid, cls, title = windows[data["name"]]

        if data["name"] == "elnisig":
            wid = f"0x{pid:08x}"

        rows.append((wid, pid, cls, title, data["name"]))

        if (
            data["name"] == "yad"
            and os.environ.get("ATOGGLE_TEST_EXTRA_YAD_WINDOW")
        ):
            rows.append(
                ("0x11000004", pid, cls, title, data["name"])
            )

if any(arg.startswith("-l") for arg in args):
    for wid, pid, cls, title, _ in rows:
        print(f"{wid} 0 {pid} {cls} localhost {title}")

else:
    with (root / "window-actions.jsonl").open("a") as actions:
        actions.write(json.dumps(args) + "\\n")

    if "-c" in args and not os.environ.get(
        "ATOGGLE_TEST_BLOCK_CLOSE"
    ):
        requested = args[args.index("-c") + 1]

        for wid, pid, _, _, name in rows:
            if wid != requested:
                continue

            fixture = os.fsencode(root / "bin" / name)
            process = Path(f"/proc/{pid}")

            try:
                command = (
                    (process / "cmdline")
                    .read_bytes()
                    .split(b"\\0")
                )

                if (
                    fixture in command
                    or os.readlink(
                        os.fsencode(process / "exe")
                    ) == fixture
                ):
                    os.kill(pid, signal.SIGTERM)

            except (ProcessLookupError, FileNotFoundError):
                pass
"""


# ============================================================
# Python-specific Flatpak window tests
# ============================================================

class FlatpakWindowTest(unittest.TestCase):

    def test_flatpak_windows_use_x11_client_pid_instead_of_sandbox_pid(self):
        if b"python" not in ATOGGLE.read_bytes()[:100].split(b"\n")[0]:
            self.skipTest("Python internal X11 mapping only")

        module = runpy.run_path(str(PYTHON_ATOGGLE))
        list_windows = module["windows"]

        run_tool = Mock(return_value=(
            "0x06c00003 0 2 cashdays.cashdays localhost Cashdays\n"
            "0x06c00004 0 9001 other.Other localhost Other window\n"
        ))

        client_pids = Mock(return_value={
            "0x06c00003": 9001
        })

        with patch.dict(
            list_windows.__globals__,
            run_tool=run_tool,
            x11_client_pids=client_pids,
        ):
            self.assertEqual(
                [window.pid for window in list_windows(flatpak=True)],
                [9001, 0],
            )

            self.assertEqual(
                [window.pid for window in list_windows()],
                [2, 9001],
            )

        client_pids.assert_called_once_with([
            "0x06c00003",
            "0x06c00004",
        ])


# ============================================================
# Main test class
# ============================================================

class AtoggleTest(unittest.TestCase):

    def setUp(self):
        temporary = tempfile.TemporaryDirectory(
            prefix="atoggle-test-"
        )

        self.addCleanup(temporary.cleanup)

        self.root = Path(temporary.name)
        self.bin = self.root / "bin"

        self.bin.mkdir()
        (self.root / "processes").mkdir()

        self.env = {
            **os.environ,
            "ATOGGLE_TEST_ROOT": str(self.root),
            "HOME": str(self.root),
            "XDG_CONFIG_HOME": str(self.root / ".config"),
            "XDG_RUNTIME_DIR": str(self.root / "runtime"),
            "XDG_STATE_HOME": str(self.root / "state"),
            "DISPLAY": ":99",
            "PATH": f"{self.bin}:{os.environ['PATH']}",
        }

        self.env.pop("WAYLAND_DISPLAY", None)
        self.env["XDG_SESSION_TYPE"] = "x11"

        Path(self.env["XDG_RUNTIME_DIR"]).mkdir(mode=0o700)

        self.children = []
        self.calls = []

        self.addCleanup(self.clean_up_processes)

        self.fixture("wmctrl", WINDOW_MANAGER)
        self.fixture("xdotool", WINDOW_MANAGER)
        self.fixture("conky", "#!/bin/sh\nexit 77\n")

    # --------------------------------------------------------
    # Fixture helpers
    # --------------------------------------------------------

    def fixture(self, name, script=APPLICATION):
        path = self.bin / name

        path.write_text(script)
        path.chmod(0o755)

        return path

    def native_fixture(self, name):
        # A private copy gives the program its own executable
        # identity in /proc/PID/exe.
        path = self.bin / name

        shutil.copyfile(shutil.which("sleep"), path)
        path.chmod(0o755)

        return path

    def start_fixture(self, name, *args):
        path = self.fixture(name)

        self.children.append(
            subprocess.Popen(
                [str(path), *args],
                env=self.env,
                start_new_session=True,
            )
        )

        self.wait_until(lambda: self.records(name))

        return self.children[-1]

    def clean_up_processes(self):
        # Only terminate processes registered by this test
        # that still reference one of its private fixtures.

        for entry in self.records():
            pid = entry["pid"]

            fixture = os.fsencode(
                self.bin / entry["name"]
            )

            try:
                process = Path(f"/proc/{pid}")

                command = (
                    (process / "cmdline")
                    .read_bytes()
                    .split(b"\0")
                )

                if (
                    fixture in command
                    or os.readlink(
                        os.fsencode(process / "exe")
                    ) == fixture
                ):
                    os.kill(pid, signal.SIGKILL)

            except (ProcessLookupError, FileNotFoundError):
                pass

        for child in self.children:
            if child.poll() is None:
                child.kill()

            child.wait(timeout=2)

    def records(self, name=None):
        records = [
            json.loads(path.read_text())
            for path in (self.root / "processes").glob("*.json")
        ]

        return [
            record
            for record in records
            if name is None or record["name"] == name
        ]

    @staticmethod
    def alive(pid):
        try:
            state = (
                Path(f"/proc/{pid}/stat")
                .read_text()
                .rsplit(")", 1)[1]
                .split()[0]
            )
        except FileNotFoundError:
            return False

        return state != "Z"

    def wait_until(self, condition):
        deadline = time.monotonic() + 3

        while time.monotonic() < deadline:
            if condition():
                return

            time.sleep(0.02)

        self.fail("Timed out waiting for fixture")

    # --------------------------------------------------------
    # Execute atoggle and collect its complete output
    # --------------------------------------------------------

    def run_toggle(self, *args, expected=0):
        command = [
            str(ATOGGLE),
            *map(str, args),
        ]

        entry = {
            "command": shlex.join(command),
            "expected": expected,
        }

        self.calls.append(entry)

        try:
            result = subprocess.run(
                command,
                env=self.env,
                cwd=self.root,
                stdin=subprocess.DEVNULL,
                capture_output=True,
                text=True,
                errors="replace",
                timeout=12,
            )

        except subprocess.TimeoutExpired as exc:
            entry.update(
                exit="TIMEOUT",
                stdout=(exc.stdout or b"").decode(
                    errors="replace"
                ),
                stderr=(exc.stderr or b"").decode(
                    errors="replace"
                ),
            )

            self.fail("12 second timeout")

        entry.update(
            exit=result.returncode,
            stdout=result.stdout,
            stderr=result.stderr,
        )

        self.assertIn(
            result.returncode,
            (0, 1, 2),
        )

        self.assertNotIn(
            "Traceback (most recent call last)",
            result.stderr,
        )

        if expected is not None:
            self.assertEqual(
                result.returncode,
                expected,
                result.stdout + result.stderr,
            )
        else:
            self.observation = True

        return result

    def window_actions(self):
        log = self.root / "window-actions.jsonl"

        if not log.exists():
            return []

        return [
            json.loads(line)
            for line in log.read_text().splitlines()
        ]

    # ========================================================
    # Original regression tests
    # ========================================================

    def test_yad_toggle_targets_dialog_with_kate_and_firefox_open(self):
        examples = self.fixture("examples")

        self.native_fixture("yad")

        kate = self.start_fixture(
            "kate",
            str(examples),
            str(examples) + ".sh",
        )

        firefox = self.start_fixture(
            "firefox",
            "file:///tmp/examples.html",
        )

        self.run_toggle(
            "-BOF",
            "-p", str(examples),
            "-a", "-Y",
            "-s", "Examples",
        )

        dialog, = self.records("yad")

        self.assertEqual(dialog["args"], ["-Y"])

        actions = self.window_actions()

        states = {
            state
            for action in actions
            for arg in action
            if arg.startswith("add,")
            for state in arg.split(",")[1:]
        }

        self.assertTrue(
            {"above", "fullscreen"} <= states,
            actions,
        )

        self.assertNotIn("below", states)

        self.assertTrue(
            all("0x11000003" in action for action in actions),
            actions,
        )

        self.assertNotIn("0x11000001", str(actions))
        self.assertNotIn("0x11000002", str(actions))

        self.run_toggle(
            "-p", str(examples),
            "-a", "-Y",
            "-s", "Examples",
            expected=1,
        )

        self.wait_until(
            lambda: not self.alive(dialog["pid"])
        )

        self.assertEqual(
            self.window_actions()[len(actions):],
            [["-i", "-c", "0x11000003"]],
        )

        self.assertIsNone(kate.poll())
        self.assertIsNone(firefox.poll())

    def test_graphical_stop_leaves_save_prompt_open(self):
        running = self.start_fixture("firefox")

        self.env["ATOGGLE_TEST_BLOCK_CLOSE"] = "1"

        self.run_toggle(
            "-kp",
            str(self.bin / "firefox"),
            expected=2,
        )

        self.assertEqual(
            self.window_actions(),
            [["-i", "-c", "0x11000002"]],
        )

        self.assertIsNone(running.poll())

    def test_graphical_stop_requires_connection_to_display(self):
        running = self.start_fixture("firefox")

        self.fixture(
            "wmctrl",
            "#!/bin/sh\necho 'cannot open display' >&2\nexit 1\n",
        )

        self.run_toggle(
            "-kp",
            str(self.bin / "firefox"),
            expected=2,
        )

        self.assertIsNone(running.poll())

    def test_synergy_stop_waits_for_backend_with_or_without_frontend(self):
        self.fixture("synergy")

        self.fixture(
            "wmctrl",
            "#!/bin/sh\nexit 1\n",
        )

        server = self.native_fixture("synergys")
        client = self.native_fixture("synergyc")
        unrelated = self.native_fixture("synergys-other")

        for with_frontend in (True, False):
            with self.subTest(with_frontend=with_frontend):
                workers = []

                for binary in (server, client, unrelated):
                    worker = subprocess.Popen(
                        [str(binary), "20"],
                        env=self.env,
                    )

                    self.children.append(worker)
                    workers.append(worker)

                frontend = (
                    self.start_fixture("synergy")
                    if with_frontend else None
                )

                self.run_toggle(
                    "-kp",
                    "synergy",
                    expected=1,
                )

                self.assertFalse(self.alive(workers[0].pid))
                self.assertFalse(self.alive(workers[1].pid))
                self.assertTrue(self.alive(workers[2].pid))

                if frontend:
                    self.assertFalse(
                        self.alive(frontend.pid)
                    )

    def test_legacy_window_title_selector_does_not_change_launch_command(self):
        examples = self.fixture("examples")

        self.native_fixture("yad")

        self.run_toggle(
            "-O",
            "-S", "Examples",
            "-p", str(examples),
        )

        self.assertTrue(
            any(
                "0x11000003" in action
                and "add,above" in action
                for action in self.window_actions()
            )
        )

    def test_launch_and_place_with_a_directory_containing_spaces(self):
        self.fixture("elnisig")

        directory = (
            self.root
            / "5.0 TB Seagate"
            / "games"
            / "Nintendo"
        )

        directory.mkdir(parents=True)

        argument = str(directory) + "/"

        self.run_toggle(
            "-O",
            "-p", "elnisig",
            "-a", argument,
        )

        self.run_toggle(
            "-N",
            "-O",
            "-p", "elnisig",
            "-a", argument,
            "-S", "Elnisig Game Hub",
        )

        records = self.records("elnisig")

        self.assertEqual(
            [record["args"] for record in records],
            [[argument]] * 2,
        )

        self.assertCountEqual(
            self.window_actions(),
            [
                [
                    "-i",
                    "-r",
                    f"0x{record['pid']:08x}",
                    "-b",
                    "add,above",
                ]
                for record in records
            ],
        )

    def test_single_instance_activates_verified_existing_dialog(self):
        examples = self.fixture("examples")

        self.native_fixture("yad")

        self.start_fixture(
            "kate",
            str(examples) + ".sh",
        )

        self.start_fixture(
            "firefox",
            "file:///tmp/examples.html",
        )

        self.env["ATOGGLE_TEST_FIREFOX_TITLE"] = "Examples"

        args = (
            "-p", str(examples),
            "-s", "Examples",
        )

        self.run_toggle(*args)

        self.wait_until(lambda: self.records("yad"))

        before = self.records()

        self.run_toggle("-n", *args)

        self.assertEqual(
            self.window_actions(),
            [["-i", "-a", "0x11000003"]],
        )

        self.assertCountEqual(self.records(), before)

        self.assertTrue(
            all(
                self.alive(record["pid"])
                for record in before
            )
        )

    def test_kill_finds_prior_dialog_after_argument_specific_wrapper_exits(self):
        app = self.fixture("detached-examples")

        self.native_fixture("yad")

        self.run_toggle(
            "-p", str(app),
            "-a", "-Y",
            "-s", "Examples",
        )

        self.wait_until(lambda: self.records("yad"))

        dialog, = self.records("yad")
        parent, = self.records(app.name)

        self.wait_until(
            lambda: not self.alive(parent["pid"])
        )

        self.assertTrue(self.alive(dialog["pid"]))

        self.run_toggle(
            "-kp",
            str(app),
            expected=1,
        )

        self.assertFalse(self.alive(dialog["pid"]))

        self.assertEqual(
            self.window_actions(),
            [["-i", "-c", "0x11000003"]],
        )

    def test_status_reports_absence_and_verified_dialog_without_side_effects(self):
        examples = self.fixture("examples")

        self.native_fixture("yad")

        firefox = self.start_fixture(
            "firefox",
            "file:///tmp/examples.html",
        )

        self.env["ATOGGLE_TEST_FIREFOX_TITLE"] = "Examples"

        args = (
            "-p", str(examples),
            "-s", "Examples",
        )

        absent = self.run_toggle(
            "--status",
            *args,
            expected=1,
        )

        self.assertIn("State: absent", absent.stdout)
        self.assertEqual(self.records("examples"), [])

        self.run_toggle(*args)

        self.wait_until(lambda: self.records("yad"))

        dialog, = self.records("yad")

        before = self.records()

        running = self.run_toggle("--status", *args)

        self.assertIn("State: running", running.stdout)
        self.assertIn(str(examples), running.stdout)

        self.assertRegex(
            running.stdout,
            rf"\b{dialog['pid']}\b",
        )

        self.assertIn("0x11000003", running.stdout)
        self.assertNotIn("0x11000002", running.stdout)

        self.assertEqual(self.window_actions(), [])
        self.assertCountEqual(self.records(), before)

        self.assertIsNone(firefox.poll())
        self.assertTrue(self.alive(dialog["pid"]))

    def test_status_reports_explicit_title_ambiguity(self):
        examples = self.fixture("examples")

        self.native_fixture("yad")

        self.run_toggle("-p", str(examples))

        self.wait_until(lambda: self.records("yad"))

        self.env["ATOGGLE_TEST_EXTRA_YAD_WINDOW"] = "1"

        without_title = self.run_toggle(
            "--status",
            "-p", str(examples),
        )

        self.assertIn("0x11000003", without_title.stdout)
        self.assertIn("0x11000004", without_title.stdout)

        ambiguous = self.run_toggle(
            "--status",
            "-p", str(examples),
            "-s", "Examples",
            expected=2,
        )

        self.assertRegex(
            ambiguous.stderr,
            r"(?i)multiple|ambiguous",
        )

        self.assertEqual(self.window_actions(), [])

    def test_placement_does_not_fall_back_to_preexisting_title(self):
        app = self.fixture("windowless")

        kate = self.start_fixture(
            "kate",
            "examples.sh",
        )

        self.run_toggle(
            "-O",
            "-s", "examples.sh — Kate",
            "-p", str(app),
            expected=2,
        )

        self.assertEqual(self.window_actions(), [])
        self.assertIsNone(kate.poll())

    def test_single_instance_normal_mode_and_quoted_arguments(self):
        app = self.fixture("worker with spaces")

        self.run_toggle(
            "-k",
            "-p", str(app),
        )

        self.assertEqual(self.records(), [])

        self.run_toggle(
            "-p", str(app),
            "-a", '--name "two words" "$HOME"',
        )

        self.wait_until(lambda: self.records(app.name))

        first, = self.records(app.name)

        self.assertEqual(
            first["args"],
            ["--name", "two words", "$HOME"],
        )

        self.run_toggle(
            "-n",
            "-p", str(app),
        )

        self.assertEqual(
            self.records(app.name),
            [first],
        )

        self.run_toggle(
            "-N",
            "-p", f'"{app}" --embedded',
            "-a", "'another value'",
        )

        self.wait_until(
            lambda: len(self.records(app.name)) == 2
        )

        second, = [
            record
            for record in self.records(app.name)
            if record != first
        ]

        self.assertEqual(
            second["args"],
            ["--embedded", "another value"],
        )

    def test_missing_executable_reports_failure(self):
        self.run_toggle(
            "-N",
            "-p", str(self.bin / "does-not-exist"),
            expected=2,
        )

    def test_debug_preserves_stderr_from_early_launch_failure(self):
        marker = "fixture launch failed on stderr"

        app = self.fixture(
            "fail-fast",
            f"#!/bin/sh\necho '{marker}' >&2\nexit 17\n",
        )

        failed = self.run_toggle(
            "-d",
            "-p", str(app),
            expected=2,
        )

        self.assertIn(marker, failed.stderr)

        log_line, = [
            line
            for line in failed.stderr.splitlines()
            if "application stderr log: " in line
        ]

        path = Path(
            log_line.split(
                "application stderr log: ", 1
            )[1]
        )

        self.assertTrue(
            path.is_relative_to(
                self.root / "state" / "atoggle"
            )
        )

        self.assertIn(marker, path.read_text())

    def test_default_conky_toggles_mx_startup_and_updates_autostart(self):
        self.native_fixture("conky")

        startup = (
            self.root
            / ".conky"
            / "conky-startup.sh"
        )

        startup.parent.mkdir()

        startup.write_text(
            'conky 20 &\n'
            'printf \'{"pid": %s, "name": "conky", '
            '"args": ["20"]}\\n\' "$!" '
            '> "$ATOGGLE_TEST_ROOT/processes/conky.json"\n'
        )

        desktop = (
            self.root
            / ".config"
            / "autostart"
            / "conky.desktop"
        )

        desktop.parent.mkdir(parents=True)

        desktop.write_text(
            "[Desktop Entry]\n"
            "Name=Conky\n"
            "Hidden=true\n"
        )

        self.run_toggle()

        conky, = self.records("conky")

        self.assertTrue(self.alive(conky["pid"]))
        self.assertIn("Hidden=false", desktop.read_text())

        self.run_toggle(expected=1)

        self.assertFalse(self.alive(conky["pid"]))
        self.assertIn("Hidden=true", desktop.read_text())

    def test_start_only_and_kill_recognize_script_started_elsewhere(self):
        running = self.start_fixture("standalone.sh")

        app = self.bin / "standalone.sh"

        self.run_toggle("-np", str(app))

        self.assertEqual(
            len(self.records(app.name)),
            1,
        )

        self.run_toggle(
            "-kp",
            str(app),
            expected=1,
        )

        running.wait(timeout=3)

    def test_single_instance_without_display_does_not_start_another_process(self):
        app = self.start_fixture("headless-worker")

        self.env.pop("DISPLAY")

        self.fixture(
            "wmctrl",
            "#!/bin/sh\nexit 1\n",
        )

        self.run_toggle(
            "-np",
            str(self.bin / "headless-worker"),
        )

        self.assertEqual(
            len(self.records("headless-worker")),
            1,
        )

        self.assertIsNone(app.poll())

    def test_concurrent_single_instance_launches_once(self):
        app = self.fixture("concurrent-worker")

        with ThreadPoolExecutor(max_workers=2) as pool:
            results = [
                pool.submit(
                    self.run_toggle,
                    "-np",
                    str(app),
                )
                for _ in range(2)
            ]

            for result in results:
                result.result()

        self.wait_until(lambda: self.records(app.name))

        self.assertEqual(
            len(self.records(app.name)),
            1,
        )

    def test_information_modes(self):
        for option in ["-h", "-e", "-v", "-l", "-o"]:
            with self.subTest(option=option):
                self.assertTrue(
                    self.run_toggle(option).stdout.strip()
                )

        firefox = self.start_fixture(
            "firefox",
            "file:///tmp/examples.html",
        )

        self.assertIn(
            "Examples — Firefox",
            self.run_toggle("-D").stdout,
        )

        self.assertIsNone(firefox.poll())

    # ========================================================
    # Extended launch and lifecycle tests
    # ========================================================

    def check_launch(self, args, want):
        self.run_toggle(*args)

        self.wait_until(lambda: self.records())

        row, = self.records()

        self.notes = [
            f"Delivered argv {row['args']!r}, pid {row['pid']}"
        ]

        self.assertEqual(row["args"], want)

        self.run_toggle("--status", *args)

        self.run_toggle(
            "-k",
            *args,
            expected=1,
        )

        self.assertFalse(self.alive(row["pid"]))

        self.run_toggle(
            "--status",
            *args,
            expected=1,
        )

    def test_sourced_shell_library(self):
        self.fixture("source-worker")

        library = self.root / "source library.sh"

        library.write_text(
            'launch() { exec '
            '"$ATOGGLE_TEST_ROOT/bin/source-worker" "$@"; }\n'
        )

        wrapper = self.fixture(
            "source-loader",
            '#!/bin/bash\n'
            'source "$ATOGGLE_TEST_ROOT/source library.sh"\n'
            'launch "$@"\n',
        )

        self.check_launch(
            ["-p", wrapper, "-a", "'two words'"],
            ["two words"],
        )

    def test_handoff_isolates_snap_aliases_and_arguments(self):
        unrelated = self.start_fixture("payload", "green")
        snap = self.fixture(
            "snap",
            '#!/bin/sh\nexec "$ATOGGLE_TEST_ROOT/bin/payload" "$@"\n',
        )
        first = self.bin / "first.snap"
        second = self.bin / "second.snap"
        first.symlink_to(snap)
        second.symlink_to(snap)

        for alias, argument in [(first, "green"), (first, "blue"), (second, "green")]:
            self.run_toggle("-n", "-p", alias, "-a", argument)

        self.wait_until(lambda: len(self.records("payload")) == 4)
        self.run_toggle("-k", "-p", first, "-a", "green", expected=1)
        self.run_toggle("--status", "-p", first, "-a", "green", expected=1)
        self.run_toggle("--status", "-p", first, "-a", "blue")
        self.run_toggle("--status", "-p", second, "-a", "green")
        self.run_toggle("-k", "-p", first, expected=1)
        self.run_toggle("-k", "-p", second, expected=1)
        self.assertEqual(
            [row["pid"] for row in self.records("payload") if self.alive(row["pid"])],
            [unrelated.pid],
        )

    def test_handoff_places_and_closes_window(self):
        self.fixture("elnisig")
        wrapper = self.fixture(
            "launcher",
            '#!/bin/sh\nexec "$ATOGGLE_TEST_ROOT/bin/elnisig" "$@"\n',
        )
        self.run_toggle("-O", "-p", wrapper)
        row, = self.records("elnisig")
        window = f"0x{row['pid']:08x}"
        self.run_toggle("-n", "-p", wrapper)
        self.run_toggle("-k", "-p", wrapper, expected=1)
        self.assertEqual(self.window_actions(), [
            ["-i", "-r", window, "-b", "add,above"],
            ["-i", "-a", window],
            ["-i", "-c", window],
        ])
        self.assertFalse(self.alive(row["pid"]))

    def test_shell_source_builtin_not_executable(self):
        self.env["PATH"] = str(self.bin)

        self.run_toggle(
            "-p",
            "source script.sh",
            expected=2,
        )

    def test_state_corrupt_json_recovery(self):
        app = self.fixture("state-worker")

        self.run_toggle("-p", app)

        state, = (
            self.root / "state/atoggle"
        ).glob("*.json")

        state.write_text("{bad json")

        self.run_toggle(
            "--status",
            "-p", app,
        )

        self.run_toggle(
            "-kp",
            app,
            expected=1,
        )

    def test_state_parent_is_file(self):
        (self.root / "state").touch()

        self.run_toggle(
            "-p",
            self.fixture("worker"),
            expected=2,
        )

        self.assertFalse(self.records())

    def test_state_directory_symlink(self):
        folder = self.root / "state"

        folder.mkdir()

        (folder / "atoggle").symlink_to(self.bin)

        self.run_toggle(
            "-p",
            self.fixture("worker"),
            expected=2,
        )

        self.assertFalse(self.records())

    def test_same_basename_different_directories(self):
        first = self.start_fixture("unique-worker")

        second = self.root / "unique-worker"

        shutil.copy(
            self.bin / second.name,
            second,
        )

        self.run_toggle("-kp", second)

        self.assertIsNone(first.poll())

    def test_argument_specific_stop(self):
        app = self.fixture("variant")

        for arg in ["red", "blue"]:
            self.run_toggle(
                "-Np", app,
                "-a", arg,
            )

        self.run_toggle(
            "-kp", app,
            "-a", "red",
            expected=1,
        )

        self.assertEqual(
            [
                r["args"]
                for r in self.records()
                if self.alive(r["pid"])
            ],
            [["blue"]],
        )

    def test_package_coreutils_sleep_copy(self):
        app = self.native_fixture("packaged-sleep")

        self.notes = [
            "Private copy of " + shutil.which("sleep")
        ]

        def live():
            pids = []

            for f in Path("/proc").glob("[0-9]*/exe"):
                try:
                    if f.samefile(app):
                        pids.append(int(f.parent.name))
                except OSError:
                    pass

            return pids

        try:
            args = ["-p", app, "-a", "31"]

            self.run_toggle(*args)

            pid, = live()

            self.run_toggle("-n", *args)

            self.assertEqual(live(), [pid])

            self.run_toggle(
                "-k",
                *args,
                expected=1,
            )

            self.assertEqual(live(), [])

        finally:
            for pid in live():
                os.kill(pid, signal.SIGTERM)

    def test_missing_wmctrl(self):
        (self.bin / "wmctrl").unlink()

        self.env["PATH"] = str(self.bin)

        self.run_toggle(
            "-O",
            "-p", self.fixture("worker"),
            expected=2,
        )

        self.assertFalse(self.records())

    def test_broken_wmctrl(self):
        self.fixture(
            "wmctrl",
            "#!/bin/sh\necho no-server >&2\nexit 9\n",
        )

        self.run_toggle("-D", expected=2)

    def test_late_application_failure(self):
        app = self.fixture(
            "late",
            "#!/bin/sh\nsleep 0.6\nexit 27\n",
        )

        self.run_toggle(
            "-dp",
            app,
            expected=None,
        )

        time.sleep(0.8)

        self.run_toggle(
            "--status",
            "-p", app,
            expected=1,
        )

        self.notes = [
            "Child exits 27 after 600 ms. "
            "Startup acknowledgement has a limited "
            "observation period."
        ]

    def test_path_precedence(self):
        app = self.fixture("lookup-worker")

        second = self.root / app.name

        second.write_text(
            "#!/bin/sh\nexit 33\n"
        )

        second.chmod(0o700)

        self.env["PATH"] += ":" + str(self.root)

        self.check_launch(
            ["-p", app.name],
            [],
        )

    def test_status_missing_state_has_no_side_effects(self):
        app = self.fixture("status-only")

        self.run_toggle(
            "--status",
            "-p", app,
            expected=1,
        )

        self.assertFalse(
            (self.root / "state").exists()
        )

        self.assertFalse(self.records())

    def test_flatpak_mock_ps_fails(self):
        self.fixture(
            "flatpak",
            "#!/bin/sh\n"
            "echo flatpak-unavailable >&2\n"
            "exit 19\n",
        )

        self.run_toggle(
            "--status",
            "-p", "flatpak run org.test.App",
            expected=2,
        )

    def test_flatpak_mock_malformed_ps(self):
        self.fixture(
            "flatpak",
            "#!/bin/sh\n"
            "echo 'org.test.App wrong-pid'\n",
        )

        self.run_toggle(
            "--status",
            "-p", "flatpak run org.test.App",
            expected=1,
        )

    def test_snap_mock_missing_package(self):
        self.fixture(
            "snap",
            "#!/bin/sh\n"
            "echo 'snap unavailable' >&2\n"
            "exit 23\n",
        )

        self.run_toggle(
            "-dp",
            "snap run org.example.missing",
            expected=2,
        )

    def test_no_display_launch(self):
        self.env.pop("DISPLAY", None)

        self.check_launch(
            ["-p", self.fixture("headless")],
            [],
        )

    def test_repeated_cycles(self):
        app = self.fixture("cycling")

        for _ in range(3):
            self.run_toggle("-p", app)

            self.assertEqual(
                sum(
                    self.alive(r["pid"])
                    for r in self.records()
                ),
                1,
            )

            self.run_toggle(
                "-p",
                app,
                expected=1,
            )

            self.assertFalse(
                any(
                    self.alive(r["pid"])
                    for r in self.records()
                )
            )

    def test_rapid_parallel_start(self):
        app = self.fixture("simultaneous")

        with ThreadPoolExecutor(max_workers=6) as pool:
            list(
                pool.map(
                    lambda _: self.run_toggle("-np", app),
                    range(6),
                )
            )

        self.assertEqual(
            len(self.records()),
            1,
        )


# ============================================================
# Dynamic test registration
# ============================================================

def add(name, fn, *values):
    def check(self):
        fn(self, *values)

    check.__name__ = "test_" + name

    setattr(
        AtoggleTest,
        check.__name__,
        check,
    )


# ============================================================
# Invalid command-line arguments
# ============================================================

def invalid(self, args):
    self.fixture("worker")

    self.run_toggle(
        *args,
        expected=2,
    )

    self.assertFalse(self.records())


for name, args in {
    "unknown_short": ["-z"],
    "unknown_long": ["--not-real"],
    "positional": ["worker"],
    "after_separator": ["--", "worker"],
    "blank_program": ["-p", "  "],
    "empty_program": ["-p", ""],
    "empty_title": ["-s", "", "-p", "worker"],
    "whitespace_override": ["-S", "  ", "-p", "worker"],
    "orphan_arguments": ["-a", "123"],
    "broken_command_quote": ["-p", "'worker"],
    "broken_arg_quote": ["-p", "worker", "-a", '"bad'],
    "trailing_escape": ["-p", "worker", "-a", "x\\"],
    "ambiguous_kill": ["-knp", "worker"],
    "ambiguous_start": ["-nNp", "worker"],
    "ambiguous_force": ["-kNp", "worker"],
    "too_long_component": ["-p", "x" * 256],
    "unknown_status_target": [
        "--status",
        "-p", "absent-test-4578",
    ],
    **{
        "missing_" + x: ["-" + x]
        for x in "pasS"
    },
}.items():
    add("reject_" + name, invalid, args)


# ============================================================
# Invalid executable files
# ============================================================

def badfile(self, kind):
    p = self.bin / "broken"

    if kind == "directory":
        p.mkdir()

    elif kind == "dangling_link":
        p.symlink_to(self.bin / "gone")

    elif kind == "link_loop":
        p.symlink_to(p)

    elif kind == "fifo":
        os.mkfifo(p, 0o700)

    else:
        p = self.fixture(
            "broken",
            {
                "missing_interpreter":
                    "#!/no/such/interpreter\n",

                "empty_file":
                    "",

                "bad_format":
                    "not a program\n",

                "windows_newlines":
                    "#!/bin/sh\r\nexit 0\r\n",

                "non_executable":
                    "#!/bin/sh\nexit 0\n",

                "invalid_elf":
                    "\x7fELFbad",
            }[kind],
        )

        if kind == "non_executable":
            p.chmod(0o600)

    self.run_toggle(
        "-dp",
        p,
        expected=2,
    )


for kind in (
    "directory",
    "dangling_link",
    "link_loop",
    "fifo",
    "missing_interpreter",
    "empty_file",
    "bad_format",
    "windows_newlines",
    "non_executable",
    "invalid_elf",
):
    add("reject_" + kind, badfile, kind)


# ============================================================
# Child application exit codes and signals
# ============================================================

def child_exit(self, status):
    command = (
        f"exit {status}"
        if status >= 0
        else "kill -TERM $$"
    )

    p = self.fixture(
        "fast",
        f"#!/bin/sh\necho marker >&2\n{command}\n",
    )

    r = self.run_toggle(
        "-dp",
        p,
        expected=2 if status else 0,
    )

    if status:
        self.assertIn("marker", r.stderr)

        if status > 0:
            self.assertIn(str(status), r.stderr)


for num in (
    0,
    1,
    2,
    17,
    126,
    127,
    255,
    -15,
):
    add(
        "child_exit_" + (
            str(num) if num >= 0 else "sigterm"
        ),
        child_exit,
        num,
    )


# ============================================================
# Unusual executable names and paths
# ============================================================

def paths(self, kind):
    name = {
        "unicode": "試験 naïve 🐧",
        "dotfile": ".hidden",
        "dash": "-leading",
        "quotes": "Ann's file",
        "metachar": "run;test$[x]",
        "long": "q" * 180,
        "appimage_name": "Example.AppImage",
        "tabs": "worker\tname",
    }.get(kind, "worker")

    app = self.fixture(name)

    if kind == "relative":
        app = "./bin/worker"

    if kind == "dotdot":
        app = "bin/../bin/worker"

    if kind == "link":
        link = self.bin / "link"

        link.symlink_to(app)

        app = link

    if kind == "hardlink":
        link = self.bin / "hard"

        os.link(app, link)

        app = link

    self.check_launch(
        ["-p", app],
        [],
    )


for kind in (
    "unicode",
    "dotfile",
    "dash",
    "quotes",
    "metachar",
    "long",
    "appimage_name",
    "tabs",
    "relative",
    "dotdot",
    "link",
    "hardlink",
):
    add("path_" + kind, paths, kind)


# ============================================================
# Application argument forwarding
# ============================================================

def arguments(self, raw, want):
    app = self.fixture("arg-worker")

    self.check_launch(
        [
            "-p",
            app,
            *sum(
                (["-a", x] for x in raw),
                [],
            ),
        ],
        want,
    )


for label, raw, want in [
    (
        "empty",
        [""],
        [],
    ),
    (
        "empty_quoted",
        ["''"],
        [""],
    ),
    (
        "repeat",
        ["one", "two three"],
        ["one", "two", "three"],
    ),
    (
        "adjacent",
        ["one'two'\"three\""],
        ["onetwothree"],
    ),
    (
        "escape",
        [r"a\ b"],
        ["a b"],
    ),
    (
        "literal",
        ["'$HOME' '*' ';' '|' '>'"],
        ["$HOME", "*", ";", "|", ">"],
    ),
    (
        "unicode",
        ["'🧪 Δ'"],
        ["🧪 Δ"],
    ),
    (
        "newline",
        ["a\nb"],
        ["a", "b"],
    ),
    (
        "url",
        ["https://example.invalid/?q=a&x=b"],
        ["https://example.invalid/?q=a&x=b"],
    ),
    (
        "flag",
        ["-Y"],
        ["-Y"],
    ),
    (
        "separator",
        ["-- -O"],
        ["--", "-O"],
    ),
    (
        "backslash",
        [r'"a\zb"'],
        [r"a\zb"],
    ),
    (
        "many",
        [" ".join(map(str, range(128)))],
        list(map(str, range(128))),
    ),
]:
    add(
        "arguments_" + label,
        arguments,
        raw,
        want,
    )


# ============================================================
# Simulated Flatpak and Snap applications
# ============================================================

def package(self, kind, raw):
    header = """if sys.argv[1:2]==['ps']:
    for f in (root/'processes').glob('*.json'):
        row=json.loads(f.read_text())
        print('org.example.Test', row['pid'])
    sys.exit(0)
"""

    script = APPLICATION.replace(
        "register(os.getpid(), name)",
        header + "register(os.getpid(), name)",
    )

    self.fixture(kind, script)

    self.check_launch(
        ["-p", kind, "-a", raw],
        shlex.split(raw),
    )


for label, raw in {
    "plain":
        "run org.example.Test",

    "branch":
        "run --branch stable org.example.Test",

    "command":
        "run --command=play org.example.Test 'my game.rom'",

    "env":
        "run --env A=B --arch x86_64 org.example.Test",
}.items():
    add(
        "flatpak_mock_" + label,
        package,
        "flatpak",
        raw,
    )


for label, raw in {
    "run":
        "run test.app",

    "channel":
        "run --revision=12 test.app 'document one'",
}.items():
    add(
        "snap_mock_" + label,
        package,
        "snap",
        raw,
    )


def badflat(self, raw):
    self.fixture(
        "flatpak",
        "#!/bin/sh\nexit 0\n",
    )

    self.run_toggle(
        "-p", "flatpak",
        "-a", raw,
        expected=2,
    )


for i, raw in enumerate([
    "run",
    "run --command",
    "run --arch x86_64",
    "run --",
]):
    add(
        "flatpak_mock_missing_id_" + str(i),
        badflat,
        raw,
    )


# ============================================================
# Simulated window placement
# ============================================================

def place(self, flags, expected):
    self.fixture("elnisig")

    self.run_toggle(
        "-" + flags,
        "-p", "elnisig",
    )

    acts = self.window_actions()

    self.notes = [repr(acts)]

    self.assertCountEqual(
        [
            "hidden"
            if "windowminimize" in row
            else row[-1]
            for row in acts
        ],
        expected,
    )


for flags, states in {
    "B": ["add,below"],
    "O": ["add,above"],
    "H": ["hidden"],
    "F": ["add,fullscreen"],
    "Y": ["add,sticky"],
    "BO": ["add,above"],
    "OB": ["add,above"],
    "OO": ["add,above"],
    "BFHOY": [
        "add,fullscreen",
        "add,above",
        "add,sticky",
        "hidden",
    ],
}.items():
    add(
        "mock_placement_" + flags,
        place,
        flags,
        states,
    )


# ============================================================
# Undefined or ambiguous command-line combinations
# ============================================================

def probe(self, args):
    self.fixture("worker")
    self.fixture("other")

    self.run_toggle(
        *args,
        expected=None,
    )

    self.notes = [
        f"Fixture registrations {self.records()}"
    ]


for label, args in {
    "duplicate_program": [
        "-p", "worker",
        "-p", "other",
    ],
    "abbreviated_help": [
        "--he",
    ],
    "title_default": [
        "-s", "abc",
    ],
    "legacy_title_no_placement": [
        "-S", "test",
        "-p", "worker",
    ],
    "status_and_kill": [
        "--status",
        "-kp", "worker",
    ],
    "help_invalid": [
        "-h",
        "-z",
    ],
    "help_status": [
        "--help",
        "--status",
    ],
    "default_missing": [
        "-d",
    ],
    "status_force": [
        "--status",
        "-Np", "worker",
    ],
}.items():
    add(
        "observe_" + label,
        probe,
        args,
    )


# ============================================================
# Shell launchers, sourced programs and process handoffs
# ============================================================

def handoff(self, kind):
    self.fixture("payload")

    prefix = "#!/bin/bash\n"

    name = "launcher"

    if kind == "sourced":
        (self.root / "functions.sh").write_text(
            'go() { exec "$ATOGGLE_TEST_ROOT/bin/payload" '
            '"$@"; }\n'
        )

        code = (
            'source "$ATOGGLE_TEST_ROOT/functions.sh"\n'
            'go "$@"'
        )

    elif kind == "snap_alias_mock":
        name = "snap"

        code = (
            'exec "$ATOGGLE_TEST_ROOT/bin/payload" "$@"'
        )

    elif kind == "background":
        code = (
            '"$ATOGGLE_TEST_ROOT/bin/payload" "$@" &\n'
            'exit 0'
        )

    elif kind == "waiting_shell":
        code = (
            '"$ATOGGLE_TEST_ROOT/bin/payload" "$@" &\n'
            'wait'
        )

    else:
        code = (
            'exec "$ATOGGLE_TEST_ROOT/bin/payload" "$@"'
        )

    app = self.fixture(
        name,
        prefix + code + "\n",
    )

    if name == "snap":
        alias = self.bin / "example.snap"

        alias.symlink_to(app)

        app = alias

    args = [
        "-p", app,
        "-a", "green",
    ]

    self.run_toggle(*args)

    self.wait_until(
        lambda: self.records("payload")
    )

    def pids():
        return sorted(
            r["pid"]
            for r in self.records("payload")
            if self.alive(r["pid"])
        )

    before = pids()

    status = self.run_toggle(
        "--status",
        *args,
        expected=None,
    ).returncode

    single = self.run_toggle(
        "-n",
        *args,
        expected=None,
    ).returncode

    after = pids()

    stop = self.run_toggle(
        "-k",
        *args,
        expected=None,
    ).returncode

    time.sleep(0.25)

    remaining = pids()

    self.notes = [
        f"Workers before {before}, "
        f"after -n {after}, "
        f"after -k {remaining}. "
        "Expected the same one worker until stop, "
        "then none."
    ]

    self.observation = False

    self.assertEqual(
        (
            status,
            single,
            stop,
            after,
            remaining,
        ),
        (
            0,
            0,
            1,
            before,
            [],
        ),
    )


for kind in [
    "sourced",
    "exec",
    "background",
    "waiting_shell",
    "snap_alias_mock",
]:
    add(
        "handoff_" + kind,
        handoff,
        kind,
    )


# ============================================================
# Optional real Snap and Flatpak client tests
# ============================================================

def real_package(self, name):
    if (
        not os.environ.get("ATOGGLE_PACKAGE_TESTS")
        or not shutil.which(name)
    ):
        self.skipTest(
            "Enable ATOGGLE_PACKAGE_TESTS "
            "with the client installed"
        )

    self.env.update(
        XDG_DATA_HOME=str(self.root / "data"),
        XDG_CACHE_HOME=str(self.root / "cache"),
    )

    self.env.pop(
        "DBUS_SESSION_BUS_ADDRESS",
        None,
    )

    arg = {
        "snap":
            "run atoggle-missing-39a1",

        "flatpak":
            "run org.example.AtoggleMissing39a1",
    }[name]

    # Use a private client copy so that existing package
    # manager processes are not targeted by these tests.

    binary = self.bin / name

    shutil.copy(
        shutil.which(name),
        binary,
    )

    def stop_client():
        for f in Path("/proc").glob("[0-9]*/exe"):
            try:
                command = (
                    (f.parent / "cmdline")
                    .read_bytes()
                    .split(b"\0")[:-1]
                )

                expected_command = [
                    os.fsencode(binary),
                    *map(os.fsencode, arg.split()),
                ]

                if command == expected_command:
                    os.kill(
                        int(f.parent.name),
                        signal.SIGTERM,
                    )

            except OSError:
                pass

    self.addCleanup(stop_client)

    r = self.run_toggle(
        "-Nd",
        "-p", binary,
        "-a", arg,
        expected=None,
    )

    log = list(
        (self.root / "state/atoggle").glob("*.log")
    )

    time.sleep(0.7)

    self.notes = [
        "Real client, intentionally nonexistent application. "
        "Startup log: "
        + "".join(
            p.read_text(errors="replace")
            for p in log
        )
    ]

    self.observation = False

    self.calls[-1]["expected"] = 2

    self.assertEqual(
        r.returncode,
        2,
    )

    self.assertNotIn(
        "error while loading shared libraries",
        r.stderr,
    )


for name in ("snap", "flatpak"):
    add(
        "real_client_missing_" + name,
        real_package,
        name,
    )


# ============================================================
# Executable shell scripts
# ============================================================

def executable_shell(self, shell):
    if not shutil.which(shell):
        self.skipTest("No " + shell)

    body = """trap 'exit 0' TERM
printf '{"pid": %s, "name": "script", "args": []}\\\\n' "$$" > "$ATOGGLE_TEST_ROOT/processes/shell.json"
while test -d "$ATOGGLE_TEST_ROOT"; do sleep 0.1; done
"""

    # Produce the shell printf newline escape.
    body = body.replace("\\\\n", "\\n")

    app = self.fixture(
        "script",
        "#!" + shutil.which(shell) + "\n" + body,
    )

    self.check_launch(
        ["-p", app],
        [],
    )


for shell in ("dash", "bash"):
    add(
        "shell_script_" + shell,
        executable_shell,
        shell,
    )


# ============================================================
# Additional boundary and environment tests
# ============================================================

def misc(self, kind):
    if kind == "help" or kind == "version":
        self.assertIn(
            "atoggle",
            self.run_toggle(
                "--" + kind
            ).stdout.lower(),
        )

    elif kind == "application_error_without_debug":
        self.run_toggle(
            "-p",
            self.fixture(
                "app",
                "#!/bin/sh\nexit 42\n",
            ),
            expected=2,
        )

    elif kind == "arg_file":
        p = self.root / "odd document.txt"

        p.touch()

        self.check_launch(
            [
                "-p", self.fixture("reader"),
                "-a", p,
            ],
            [str(p)],
        )

    elif kind == "no_path":
        self.env.pop("PATH", None)
        self.env.pop("DISPLAY", None)

        self.check_launch(
            ["-p", self.fixture("worker")],
            [],
        )

    elif kind == "missing_default":
        (self.bin / "conky").unlink()

        self.env["PATH"] = str(self.bin)

        self.run_toggle(expected=2)

    elif kind == "state_home_unset":
        self.env.pop("XDG_STATE_HOME")

        self.check_launch(
            ["-p", self.fixture("fallback")],
            [],
        )

    elif kind == "stale_pid":
        app = self.fixture("worker")

        self.run_toggle("-p", app)

        pid = self.records()[0]["pid"]

        os.kill(pid, signal.SIGTERM)

        self.wait_until(
            lambda: not self.alive(pid)
        )

        self.run_toggle(
            "--status",
            "-p", app,
            expected=1,
        )

        self.run_toggle("-np", app)

        self.assertEqual(
            len(self.records()),
            2,
        )

    elif kind == "script_no_shebang":
        self.run_toggle(
            "-dp",
            self.fixture(
                "script",
                "exit 0\n",
            ),
            expected=2,
        )

    elif kind == "timeout_tool":
        self.fixture(
            "wmctrl",
            "#!/bin/sh\nexec sleep 5\n",
        )

        self.run_toggle(
            "-D",
            expected=2,
        )

    elif kind == "real_coreutils":
        self.run_toggle(
            "-Nd",
            "-p", "/usr/bin/false",
            expected=2,
        )

        self.run_toggle(
            "-Nd",
            "-p", "/usr/bin/true",
        )

    elif kind == "outside_path":
        p = self.root / "external worker"

        shutil.copy(
            self.fixture("local"),
            p,
        )

        self.check_launch(
            ["-p", p],
            [],
        )

    elif kind == "wayland":
        self.env.pop("DISPLAY", None)

        self.env.update(
            XDG_SESSION_TYPE="wayland",
            WAYLAND_DISPLAY="wayland-test",
        )

        self.fixture(
            "wmctrl",
            "#!/bin/sh\n"
            "echo no-X11 >&2\n"
            "exit 1\n",
        )

        self.run_toggle(
            "-F",
            "-p", self.fixture("worker"),
            expected=2,
        )


for kind in (
    "help",
    "version",
    "application_error_without_debug",
    "arg_file",
    "no_path",
    "missing_default",
    "state_home_unset",
    "stale_pid",
    "script_no_shebang",
    "timeout_tool",
    "real_coreutils",
    "outside_path",
    "wayland",
):
    add(
        "boundary_" + kind,
        misc,
        kind,
    )


# ============================================================
# Optional real X11 desktop integration tests
#
# Run inside a private Xvfb display with a window manager.
# ============================================================

def desktop(self, flags, state):
    if not os.getenv("ATOGGLE_PRIVATE_X11"):
        self.skipTest(
            "Set ATOGGLE_PRIVATE_X11 only "
            "inside a private X server"
        )

    self.env["DISPLAY"] = os.environ["DISPLAY"]
    self.env["NO_AT_BRIDGE"] = "1"

    # Remove simulated tools so the actual X11 utilities
    # are used for this test.

    for tool in ("wmctrl", "xdotool"):
        (self.bin / tool).unlink()

    gui = (
        APPLICATION
        .split("child = None")[0]
        .replace(
            "#!/usr/bin/env python3",
            "#!/usr/bin/python3",
        )
        + """
import gi
gi.require_version("Gtk","3.0")

from gi.repository import Gtk, GLib

w = Gtk.Window(title="Atoggle private probe")
w.set_default_size(240, 120)
w.connect("destroy", Gtk.main_quit)

GLib.timeout_add_seconds(20, Gtk.main_quit)

w.show_all()
Gtk.main()
"""
    )

    app = self.fixture(
        "gtk-probe",
        gui,
    )

    self.run_toggle(
        "-" + flags,
        "-p", app,
    )

    row, = self.records()

    def output(*cmd):
        return subprocess.check_output(
            cmd,
            env=self.env,
            text=True,
            timeout=3,
        )

    def placed():
        for line in output(
            "wmctrl",
            "-lpx",
        ).splitlines():

            if line.split()[2] == str(row["pid"]):
                props = output(
                    "xprop",
                    "-id", line.split()[0],
                    "_NET_WM_STATE",
                    "_NET_WM_DESKTOP",
                    "WM_STATE",
                )

                self.notes = [
                    line,
                    props,
                ]

                if (
                    "O" in flags
                    and "_NET_WM_STATE_BELOW" in props
                ):
                    return False

                return (
                    "_NET_WM_STATE_" + state in props
                    or (
                        state == "STICKY"
                        and "4294967295" in props
                    )
                    or (
                        state == "HIDDEN"
                        and "Iconic" in props
                    )
                )

        return False

    self.wait_until(placed)

    self.run_toggle(
        "-kp",
        app,
        expected=1,
    )

    self.assertFalse(
        self.alive(row["pid"])
    )


for flags, state in {
    "B": "BELOW",
    "O": "ABOVE",
    "BO": "ABOVE",
    "OB": "ABOVE",
    "H": "HIDDEN",
    "Y": "STICKY",
    "F": "FULLSCREEN",
}.items():
    add(
        "private_X11_" + flags,
        desktop,
        flags,
        state,
    )


# ============================================================
# Human-readable and JSON test reporting
# ============================================================

class Report(unittest.TextTestResult):

    def stopTest(self, test):
        super().stopTest(test)

        failures = [
            msg
            for t, msg in self.failures + self.errors
            if (
                t is test
                or getattr(t, "test_case", None) is test
            )
        ]

        skip = [
            msg
            for t, msg in self.skipped
            if t is test
        ]

        if failures:
            status = "FAIL"

        elif skip:
            status = "SKIP"

        elif getattr(test, "observation", False):
            status = "OBSERVE"

        else:
            status = "PASS"

        item = {
            "case": (
                test._testMethodName[5:]
                .replace("_", " ")
            ),
            "status": status,
            "calls": getattr(test, "calls", []),
            "notes": (
                failures
                + skip
                + getattr(test, "notes", [])
            ),
        }

        if os.getenv("ATOGGLE_JSON"):
            print(
                json.dumps(
                    item,
                    ensure_ascii=False,
                ),
                flush=True,
            )

        else:
            print()
            print("=" * 78)
            print(status, item["case"])
            print("=" * 78)

            for c in item["calls"]:
                print()
                print("Command")
                print(" $", c["command"])

                print(
                    " Expected exit code:",
                    (
                        c["expected"]
                        if c["expected"] is not None
                        else "observation"
                    ),
                )

                print(
                    " Actual exit code:  ",
                    c.get("exit", "unavailable"),
                )

                for stream in ["stdout", "stderr"]:
                    print()
                    print(" " + stream.upper())
                    print(
                        c.get(stream)
                        or "(empty)"
                    )

            if item["notes"]:
                print()
                print("Additional information")
                print("-" * 78)

                print(
                    *item["notes"],
                    sep="\n",
                    flush=True,
                )

            print()


# ============================================================
# Main entry point
# ============================================================

if __name__ == "__main__":
    if (
        not ATOGGLE.is_file()
        or not os.access(ATOGGLE, os.X_OK)
    ):
        sys.exit(
            f"Missing or non-executable target {ATOGGLE}"
        )

    print(
        f"Testing {ATOGGLE}",
        file=sys.stderr,
    )

    unittest.main(
        testRunner=unittest.TextTestRunner(
            verbosity=2,
            resultclass=Report,
        )
    )
