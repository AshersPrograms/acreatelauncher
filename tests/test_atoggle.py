"""Run with python3 -m unittest discover -s tests -v."""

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


PYTHON_ATOGGLE = Path(__file__).resolve().parents[1] / "aCreateLauncher/usr/bin/atoggle"
ATOGGLE = Path(os.environ.get("ATOGGLE_TEST_BINARY", PYTHON_ATOGGLE)).resolve()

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

WINDOW_MANAGER = """#!/usr/bin/env python3
import json
import os
from pathlib import Path
import signal
import sys

root = Path(os.environ["ATOGGLE_TEST_ROOT"])
args = sys.argv[1:]
windows = {
    "kate": ("0x11000001", "kate.kate", "examples.sh — Kate"),
    "firefox": (
        "0x11000002",
        "Navigator.firefox",
        os.environ.get("ATOGGLE_TEST_FIREFOX_TITLE", "Examples — Firefox"),
    ),
    "yad": ("0x11000003", "yad.Yad", "Examples"),
    "elnisig": ("0x11000005", "elnisig.Elnisig", "Elnisig Game Hub"),
}
rows = []
for entry in sorted((root / "processes").glob("*.json")):
    data = json.loads(entry.read_text())
    pid = data["pid"]
    try:
        state = Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()[0]
    except FileNotFoundError:
        continue
    if state != "Z" and data["name"] in windows:
        wid, cls, title = windows[data["name"]]
        if data["name"] == "elnisig":
            wid = f"0x{pid:08x}"
        rows.append((wid, pid, cls, title, data["name"]))
        if data["name"] == "yad" and os.environ.get("ATOGGLE_TEST_EXTRA_YAD_WINDOW"):
            rows.append(("0x11000004", pid, cls, title, data["name"]))

if any(arg.startswith("-l") for arg in args):
    for wid, pid, cls, title, _ in rows:
        print(f"{wid} 0 {pid} {cls} localhost {title}")
else:
    with (root / "window-actions.jsonl").open("a") as actions:
        actions.write(json.dumps(args) + "\\n")
    if "-c" in args and not os.environ.get("ATOGGLE_TEST_BLOCK_CLOSE"):
        requested = args[args.index("-c") + 1]
        for wid, pid, _, _, name in rows:
            if wid != requested:
                continue
            fixture = os.fsencode(root / "bin" / name)
            process = Path(f"/proc/{pid}")
            try:
                command = (process / "cmdline").read_bytes().split(b"\\0")
                if fixture in command or os.readlink(os.fsencode(process / "exe")) == fixture:
                    os.kill(pid, signal.SIGTERM)
            except (ProcessLookupError, FileNotFoundError):
                pass
"""


class FlatpakWindowTest(unittest.TestCase):
    def test_flatpak_windows_use_x11_client_pid_instead_of_sandbox_pid(self):
        module = runpy.run_path(str(PYTHON_ATOGGLE))
        list_windows = module["windows"]
        run_tool = Mock(return_value=(
            "0x06c00003 0 2 cashdays.cashdays localhost Cashdays\n"
            "0x06c00004 0 9001 other.Other localhost Other window\n"
        ))
        client_pids = Mock(return_value={"0x06c00003": 9001})
        with patch.dict(list_windows.__globals__, run_tool=run_tool, x11_client_pids=client_pids):
            self.assertEqual([window.pid for window in list_windows(flatpak=True)], [9001, 0])
            self.assertEqual([window.pid for window in list_windows()], [2, 9001])
        client_pids.assert_called_once_with(["0x06c00003", "0x06c00004"])


class AtoggleTest(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="atoggle-test-")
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
        self.addCleanup(self.clean_up_processes)
        self.fixture("wmctrl", WINDOW_MANAGER)

    def fixture(self, name, script=APPLICATION):
        path = self.bin / name
        path.write_text(script)
        path.chmod(0o755)
        return path

    def native_fixture(self, name):
        # A copy gives the stub its own /proc/PID/exe identity.
        path = self.bin / name
        shutil.copyfile(shutil.which("sleep"), path)
        path.chmod(0o755)
        return path

    def start_fixture(self, name, *args):
        path = self.fixture(name)
        self.children.append(
            subprocess.Popen([str(path), *args], env=self.env, start_new_session=True)
        )
        self.wait_until(lambda: self.records(name))
        return self.children[-1]

    def clean_up_processes(self):
        # Only terminate processes that registered here and still reference a fixture.
        for entry in self.records():
            pid = entry["pid"]
            fixture = os.fsencode(self.bin / entry["name"])
            try:
                process = Path(f"/proc/{pid}")
                command = (process / "cmdline").read_bytes().split(b"\0")
                if fixture in command or os.readlink(os.fsencode(process / "exe")) == fixture:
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
        return [record for record in records if name is None or record["name"] == name]

    @staticmethod
    def alive(pid):
        try:
            state = Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()[0]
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

    def run_toggle(self, *args, expected=0):
        result = subprocess.run(
            [str(ATOGGLE), *args],
            env=self.env,
            capture_output=True,
            text=True,
            timeout=10,
        )
        self.assertEqual(result.returncode, expected, result.stdout + result.stderr)
        return result

    def window_actions(self):
        log = self.root / "window-actions.jsonl"
        if not log.exists():
            return []
        return [json.loads(line) for line in log.read_text().splitlines()]

    def test_yad_toggle_targets_dialog_with_kate_and_firefox_open(self):
        examples = self.fixture("examples")
        self.native_fixture("yad")
        kate = self.start_fixture("kate", str(examples), str(examples) + ".sh")
        firefox = self.start_fixture("firefox", "file:///tmp/examples.html")

        self.run_toggle("-BOF", "-p", str(examples), "-a", "-Y", "-s", "Examples")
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
        self.assertTrue({"above", "fullscreen"} <= states, actions)
        self.assertNotIn("below", states)
        self.assertTrue(all("0x11000003" in action for action in actions), actions)
        self.assertNotIn("0x11000001", str(actions))
        self.assertNotIn("0x11000002", str(actions))

        self.run_toggle("-p", str(examples), "-a", "-Y", "-s", "Examples", expected=1)
        self.wait_until(lambda: not self.alive(dialog["pid"]))
        self.assertEqual(self.window_actions()[len(actions):], [["-i", "-c", "0x11000003"]])
        self.assertIsNone(kate.poll())
        self.assertIsNone(firefox.poll())

    def test_graphical_stop_leaves_save_prompt_open(self):
        running = self.start_fixture("firefox")
        self.env["ATOGGLE_TEST_BLOCK_CLOSE"] = "1"

        self.run_toggle("-kp", str(self.bin / "firefox"), expected=2)

        self.assertEqual(self.window_actions(), [["-i", "-c", "0x11000002"]])
        self.assertIsNone(running.poll())

    def test_graphical_stop_requires_connection_to_display(self):
        running = self.start_fixture("firefox")
        self.fixture("wmctrl", "#!/bin/sh\necho 'cannot open display' >&2\nexit 1\n")

        self.run_toggle("-kp", str(self.bin / "firefox"), expected=2)

        self.assertIsNone(running.poll())

    def test_synergy_stop_waits_for_backend_with_or_without_frontend(self):
        self.fixture("synergy")
        self.fixture("wmctrl", "#!/bin/sh\nexit 1\n")
        server = self.native_fixture("synergys")
        client = self.native_fixture("synergyc")
        unrelated = self.native_fixture("synergys-other")
        for with_frontend in (True, False):
            with self.subTest(with_frontend=with_frontend):
                workers = []
                for binary in (server, client, unrelated):
                    worker = subprocess.Popen([str(binary), "20"], env=self.env)
                    self.children.append(worker)
                    workers.append(worker)
                frontend = self.start_fixture("synergy") if with_frontend else None
                self.run_toggle("-kp", "synergy", expected=1)
                self.assertFalse(self.alive(workers[0].pid))
                self.assertFalse(self.alive(workers[1].pid))
                self.assertTrue(self.alive(workers[2].pid))
                if frontend:
                    self.assertFalse(self.alive(frontend.pid))

    def test_legacy_window_title_selector_does_not_change_launch_command(self):
        examples = self.fixture("examples")
        self.native_fixture("yad")
        self.run_toggle("-O", "-S", "Examples", "-p", str(examples))
        self.assertTrue(
            any(
                "0x11000003" in action and "add,above" in action
                for action in self.window_actions()
            )
        )

    def test_launch_and_place_with_a_directory_containing_spaces(self):
        self.fixture("elnisig")
        directory = self.root / "5.0 TB Seagate" / "games" / "Nintendo"
        directory.mkdir(parents=True)
        argument = str(directory) + "/"

        self.run_toggle("-O", "-p", "elnisig", "-a", argument)
        self.run_toggle("-N", "-O", "-p", "elnisig", "-a", argument, "-S", "Elnisig Game Hub")

        records = self.records("elnisig")
        self.assertEqual([record["args"] for record in records], [[argument]] * 2)
        self.assertCountEqual(self.window_actions(), [
            ["-i", "-r", f"0x{record['pid']:08x}", "-b", "add,above"]
            for record in records
        ])

    def test_single_instance_activates_verified_existing_dialog(self):
        examples = self.fixture("examples")
        self.native_fixture("yad")
        self.start_fixture("kate", str(examples) + ".sh")
        self.start_fixture("firefox", "file:///tmp/examples.html")
        self.env["ATOGGLE_TEST_FIREFOX_TITLE"] = "Examples"
        args = ("-p", str(examples), "-s", "Examples")
        self.run_toggle(*args)
        self.wait_until(lambda: self.records("yad"))
        before = self.records()

        self.run_toggle("-n", *args)

        self.assertEqual(self.window_actions(), [["-i", "-a", "0x11000003"]])
        self.assertCountEqual(self.records(), before)
        self.assertTrue(all(self.alive(record["pid"]) for record in before))

    def test_kill_finds_prior_dialog_after_argument_specific_wrapper_exits(self):
        app = self.fixture("detached-examples")
        self.native_fixture("yad")
        self.run_toggle("-p", str(app), "-a", "-Y", "-s", "Examples")
        self.wait_until(lambda: self.records("yad"))
        dialog, = self.records("yad")
        parent, = self.records(app.name)
        self.wait_until(lambda: not self.alive(parent["pid"]))
        self.assertTrue(self.alive(dialog["pid"]))

        self.run_toggle("-kp", str(app), expected=1)
        self.assertFalse(self.alive(dialog["pid"]))
        self.assertEqual(self.window_actions(), [["-i", "-c", "0x11000003"]])

    def test_status_reports_absence_and_verified_dialog_without_side_effects(self):
        examples = self.fixture("examples")
        self.native_fixture("yad")
        firefox = self.start_fixture("firefox", "file:///tmp/examples.html")
        self.env["ATOGGLE_TEST_FIREFOX_TITLE"] = "Examples"
        args = ("-p", str(examples), "-s", "Examples")

        absent = self.run_toggle("--status", *args, expected=1)
        self.assertIn("State: absent", absent.stdout)
        self.assertEqual(self.records("examples"), [])
        self.run_toggle(*args)
        self.wait_until(lambda: self.records("yad"))
        dialog, = self.records("yad")
        before = self.records()

        running = self.run_toggle("--status", *args)
        self.assertIn("State: running", running.stdout)
        self.assertIn(str(examples), running.stdout)
        self.assertRegex(running.stdout, rf"\b{dialog['pid']}\b")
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

        without_title = self.run_toggle("--status", "-p", str(examples))
        self.assertIn("0x11000003", without_title.stdout)
        self.assertIn("0x11000004", without_title.stdout)
        ambiguous = self.run_toggle("--status", "-p", str(examples), "-s", "Examples", expected=2)
        self.assertRegex(ambiguous.stderr, r"(?i)multiple|ambiguous")
        self.assertEqual(self.window_actions(), [])

    def test_placement_does_not_fall_back_to_preexisting_title(self):
        app = self.fixture("windowless")
        kate = self.start_fixture("kate", "examples.sh")

        self.run_toggle("-O", "-s", "examples.sh — Kate", "-p", str(app), expected=2)
        self.assertEqual(self.window_actions(), [])
        self.assertIsNone(kate.poll())

    def test_single_instance_normal_mode_and_quoted_arguments(self):
        app = self.fixture("worker with spaces")
        self.run_toggle("-k", "-p", str(app))
        self.assertEqual(self.records(), [])
        self.run_toggle("-p", str(app), "-a", '--name "two words" "$HOME"')
        self.wait_until(lambda: self.records(app.name))
        first, = self.records(app.name)
        self.assertEqual(first["args"], ["--name", "two words", "$HOME"])

        self.run_toggle("-n", "-p", str(app))
        self.assertEqual(self.records(app.name), [first])
        self.run_toggle("-N", "-p", f'"{app}" --embedded', "-a", "'another value'")
        self.wait_until(lambda: len(self.records(app.name)) == 2)
        second, = [record for record in self.records(app.name) if record != first]
        self.assertEqual(second["args"], ["--embedded", "another value"])

    def test_missing_executable_reports_failure(self):
        self.run_toggle("-N", "-p", str(self.bin / "does-not-exist"), expected=2)

    def test_debug_preserves_stderr_from_early_launch_failure(self):
        marker = "fixture launch failed on stderr"
        app = self.fixture("fail-fast", f"#!/bin/sh\necho '{marker}' >&2\nexit 17\n")

        failed = self.run_toggle("-d", "-p", str(app), expected=2)

        self.assertIn(marker, failed.stderr)
        log_line, = [
            line for line in failed.stderr.splitlines() if "application stderr log: " in line
        ]
        path = Path(log_line.split("application stderr log: ", 1)[1])
        self.assertTrue(path.is_relative_to(self.root / "state" / "atoggle"))
        self.assertIn(marker, path.read_text())

    def test_default_conky_toggles_mx_startup_and_updates_autostart(self):
        self.native_fixture("conky")
        startup = self.root / ".conky" / "conky-startup.sh"
        startup.parent.mkdir()
        startup.write_text(
            'conky 20 &\n'
            'printf \'{"pid": %s, "name": "conky", "args": ["20"]}\\n\' "$!" '
            '> "$ATOGGLE_TEST_ROOT/processes/conky.json"\n'
        )
        desktop = self.root / ".config" / "autostart" / "conky.desktop"
        desktop.parent.mkdir(parents=True)
        desktop.write_text("[Desktop Entry]\nName=Conky\nHidden=true\n")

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
        self.assertEqual(len(self.records(app.name)), 1)
        self.run_toggle("-kp", str(app), expected=1)
        running.wait(timeout=3)

    def test_single_instance_without_display_does_not_start_another_process(self):
        app = self.start_fixture("headless-worker")
        self.env.pop("DISPLAY")
        self.fixture("wmctrl", "#!/bin/sh\nexit 1\n")

        self.run_toggle("-np", str(self.bin / "headless-worker"))

        self.assertEqual(len(self.records("headless-worker")), 1)
        self.assertIsNone(app.poll())

    def test_concurrent_single_instance_launches_once(self):
        app = self.fixture("concurrent-worker")
        with ThreadPoolExecutor(max_workers=2) as pool:
            results = [pool.submit(self.run_toggle, "-np", str(app)) for _ in range(2)]
            for result in results:
                result.result()
        self.wait_until(lambda: self.records(app.name))
        self.assertEqual(len(self.records(app.name)), 1)

    def test_information_modes(self):
        for option in ["-h", "-e", "-v", "-l", "-o"]:
            with self.subTest(option=option):
                self.assertTrue(self.run_toggle(option).stdout.strip())
        firefox = self.start_fixture("firefox", "file:///tmp/examples.html")
        self.assertIn("Examples — Firefox", self.run_toggle("-D").stdout)
        self.assertIsNone(firefox.poll())


if __name__ == "__main__":
    unittest.main()
