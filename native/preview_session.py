#!/usr/bin/env python3
"""Launch the local VTTRIG audio preview or collect read-only audio diagnostics."""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess

NATIVE = Path(__file__).resolve().parent
ROOT = NATIVE.parent
STANDALONE = NATIVE / "build" / "plugin" / "TONE3000_artefacts" / "Release" / "Standalone"


def executable(system: str) -> Path:
    if system == "Linux":
        return STANDALONE / "VTTRIG Audio Preview"
    if system == "Windows":
        return STANDALONE / "VTTRIG Audio Preview.exe"
    raise ValueError("Only Linux and Windows are supported.")


def probe(args: list[str], *, env: dict[str, str] | None = None) -> dict:
    """A missing optional utility, timeout or error is evidence, not a crash."""
    result = {"command": args}
    tool = shutil.which(args[0])
    if not tool:
        return {**result, "status": "unavailable"}
    try:
        process = subprocess.run(
            [tool, *args[1:]], cwd=ROOT, env=env, capture_output=True,
            text=True, errors="replace", timeout=8, check=False,
        )
    except subprocess.TimeoutExpired:
        return {**result, "status": "timeout"}
    except OSError as exc:
        return {**result, "status": "error", "error": str(exc)}
    return {
        **result, "status": "ok" if process.returncode == 0 else "failed",
        "exit_code": process.returncode,
        "stdout": process.stdout[:24000], "stderr": process.stderr[:8000],
    }


def collect(system: str) -> dict:
    binary = executable(system)
    commands = [probe(["git", "rev-parse", "HEAD"])]
    if system == "Linux":
        commands.extend([
            probe(["wpctl", "status"]),
            probe(["arecord", "-l"]),
            probe(["aplay", "-l"]),
        ])
        # Do not let a diagnostic start a JACK server or take over the device.
        env = dict(os.environ, JACK_NO_START_SERVER="1")
        jack = ["pw-jack", "jack_lsp"] if shutil.which("pw-jack") else ["jack_lsp"]
        if jack[0] == "pw-jack" and not shutil.which("jack_lsp"):
            commands.append({"command": jack, "status": "unavailable"})
        else:
            commands.append(probe(jack, env=env))
    else:
        powershell = "powershell.exe"
        commands.extend([
            probe([powershell, "-NoProfile", "-NonInteractive", "-Command",
                   "Get-PnpDevice -PresentOnly -Class AudioEndpoint | "
                   "Select-Object Status,FriendlyName | ConvertTo-Json -Compress"]),
            probe([powershell, "-NoProfile", "-NonInteractive", "-Command",
                   "Get-ChildItem 'HKLM:\\SOFTWARE\\ASIO','HKLM:\\SOFTWARE\\WOW6432Node\\ASIO' "
                   "-ErrorAction SilentlyContinue | Select-Object -ExpandProperty PSChildName"]),
        ])
    return {
        "schema": 1,
        "captured_utc": datetime.now(timezone.utc).isoformat(),
        "system": system, "os_release": platform.release(),
        "architecture": platform.machine(),
        "preview_executable_present": binary.is_file(),
        "probes": commands,
        "limitations": [
            "Device lists are OS observations, not JUCE device-open results.",
            "ASIO registry entries do not prove that a driver can open.",
            "No audio was played or recorded and no audio settings were changed.",
            "Review device names, paths and other output before sharing.",
        ],
    }


def launch_command(system: str, use_pipewire_jack: bool) -> list[str]:
    binary = executable(system)
    if not binary.is_file():
        raise ValueError("Preview not built. Run python native/build_preview.py first.")
    if use_pipewire_jack:
        if system != "Linux":
            raise ValueError("--pipewire-jack is Linux-only.")
        wrapper = shutil.which("pw-jack")
        if not wrapper:
            raise ValueError("pw-jack not found. Install the PipeWire JACK compatibility tools or launch normally.")
        return [wrapper, str(binary)]
    return [str(binary)]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="action", required=True)
    doctor = sub.add_parser("doctor", help="Read-only audio environment report")
    doctor.add_argument("--report", type=Path, help="Write JSON to a new local file")
    run = sub.add_parser("run", help="Launch the existing local preview")
    run.add_argument("--pipewire-jack", action="store_true",
                     help="Explicitly launch via the PipeWire JACK wrapper on Linux")
    args = parser.parse_args()
    system = platform.system()
    if system not in ("Linux", "Windows"):
        parser.error("Only Linux and Windows are supported.")
    try:
        if args.action == "doctor":
            report = json.dumps(collect(system), ensure_ascii=True, indent=2) + "\n"
            if args.report:
                with args.report.open("x", encoding="utf-8") as f:
                    f.write(report)
                print(f"Local report written: {args.report}")
            else:
                print(report, end="")
            return 0
        command = launch_command(system, args.pipewire_jack)
        print("Opening local VTTRIG Audio Preview. Reduce interface output volume first.", flush=True)
        return subprocess.call(command, cwd=STANDALONE)
    except (ValueError, OSError) as exc:
        parser.exit(1, f"{exc}\n")


if __name__ == "__main__":
    raise SystemExit(main())
