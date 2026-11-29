import io
import subprocess
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

import preview_session as session


class PreviewSessionTests(unittest.TestCase):
    def test_linux_and_windows_paths(self):
        self.assertEqual(session.executable("Linux").name, "VTTRIG Audio Preview")
        self.assertEqual(session.executable("Windows").name, "VTTRIG Audio Preview.exe")
        with self.assertRaises(ValueError):
            session.executable("Darwin")

    def test_missing_binary(self):
        with patch.object(session, "executable", return_value=Path("missing-preview")):
            with self.assertRaisesRegex(ValueError, "not built"):
                session.launch_command("Linux", False)

    def test_explicit_pipewire_wrapper(self):
        with TemporaryDirectory() as directory:
            binary = Path(directory) / "VTTRIG Audio Preview"
            binary.touch()
            with patch.object(session, "executable", return_value=binary):
                self.assertEqual(session.launch_command("Linux", False), [str(binary)])
                with patch.object(session.shutil, "which", return_value="/usr/bin/pw-jack"):
                    self.assertEqual(session.launch_command("Linux", True),
                                     ["/usr/bin/pw-jack", str(binary)])
                with self.assertRaisesRegex(ValueError, "Linux-only"):
                    session.launch_command("Windows", True)
                with patch.object(session.shutil, "which", return_value=None):
                    with self.assertRaisesRegex(ValueError, "not found"):
                        session.launch_command("Linux", True)

    def test_probe_missing_timeout_failure(self):
        with patch.object(session.shutil, "which", return_value=None):
            self.assertEqual(session.probe(["optional"])["status"], "unavailable")
        with patch.object(session.shutil, "which", return_value="/tool"):
            with patch.object(session.subprocess, "run",
                              side_effect=subprocess.TimeoutExpired("tool", 8)):
                self.assertEqual(session.probe(["tool"])["status"], "timeout")
            result = subprocess.CompletedProcess(["tool"], 2, "output", "error")
            with patch.object(session.subprocess, "run", return_value=result):
                self.assertEqual(session.probe(["tool"])["exit_code"], 2)

    def test_linux_does_not_start_jack(self):
        with patch.object(session, "probe", return_value={"status": "ok"}) as probe:
            with patch.object(session.shutil, "which", return_value=None):
                report = session.collect("Linux")
        self.assertEqual(report["schema"], 1)
        self.assertEqual(probe.call_args.args[0], ["jack_lsp"])
        self.assertEqual(probe.call_args.kwargs["env"]["JACK_NO_START_SERVER"], "1")

    def test_windows_uses_read_only_queries(self):
        with patch.object(session, "probe", return_value={"status": "ok"}) as probe:
            report = session.collect("Windows")
        self.assertEqual(report["system"], "Windows")
        self.assertIn("Get-PnpDevice", probe.call_args_list[1].args[0][-1])
        self.assertIn("Get-ChildItem", probe.call_args_list[2].args[0][-1])

    def test_report_never_overwrites(self):
        with TemporaryDirectory() as directory:
            report = Path(directory) / "report.json"
            with patch.object(session.platform, "system", return_value="Linux"), \
                 patch.object(session, "collect", return_value={"schema": 1}), \
                 patch("sys.argv", ["preview_session.py", "doctor", "--report", str(report)]):
                with redirect_stdout(io.StringIO()):
                    self.assertEqual(session.main(), 0)
                original = report.read_text()
                with self.assertRaises(SystemExit) as exc:
                    session.main()
                self.assertEqual(exc.exception.code, 1)
                self.assertEqual(report.read_text(), original)


if __name__ == "__main__":
    unittest.main()
