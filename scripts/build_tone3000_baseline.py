#!/usr/bin/env python3
"""Build the pinned, unmodified upstream native application and its DSP tests.

This is a development baseline, not a VTTRIG release or installer.
"""
from __future__ import annotations

import argparse
import os
from pathlib import Path
import platform
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "vendor" / "tone3000"
BUILD = ROOT / "build" / "tone3000-baseline"


def run(*args: str, cwd: Path = ROOT, env: dict[str, str] | None = None) -> None:
    print("+", subprocess.list2cmdline(list(args)), flush=True)
    subprocess.run(args, cwd=cwd, env=env, check=True)


def output(*args: str, cwd: Path = ROOT) -> str:
    return subprocess.check_output(args, cwd=cwd, text=True).strip()


def verify_source() -> None:
    # Derive the expected SHA from the outer repository's index rather than
    # silently tracking upstream main or trusting a detached checkout.
    entry = output("git", "ls-files", "--stage", "--", "vendor/tone3000")
    fields = entry.split()
    if len(fields) != 4 or fields[0] != "160000":
        raise SystemExit("Expected a pinned TONE3000 git submodule in the index.")
    expected = fields[1]
    if not (SOURCE / "CMakeLists.txt").is_file():
        raise SystemExit("Run git submodule update --init --recursive vendor/tone3000 first.")
    actual = output("git", "rev-parse", "HEAD", cwd=SOURCE)
    if actual != expected:
        raise SystemExit(f"TONE3000 revision mismatch: {actual}; expected {expected}")
    status = subprocess.check_output(
        ["git", "submodule", "status", "--recursive"], cwd=SOURCE, text=True
    )
    if any(line.startswith(("-", "+", "U")) for line in status.splitlines()):
        raise SystemExit("Initialize the pinned nested submodules recursively.")
    if output("git", "status", "--porcelain", "--untracked-files=no", cwd=SOURCE):
        raise SystemExit("Upstream tracked sources are modified; use a clean baseline checkout.")
    print(f"Verified TONE3000 source: {actual}", flush=True)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jobs", type=int, default=2)
    parser.add_argument("--asio-sdk", type=Path, default=os.environ.get("ASIO_SDK_PATH"))
    parser.add_argument("--require-asio", action="store_true")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    system = platform.system()
    if system not in ("Linux", "Windows"):
        parser.error("This baseline targets Linux and Windows only.")
    if args.require_asio and (system != "Windows" or not args.asio_sdk):
        parser.error("--require-asio needs the Windows ASIO SDK path.")
    verify_source()
    config = [
        "cmake", "-S", str(SOURCE), "-B", str(BUILD),
        "-DCMAKE_BUILD_TYPE=Release", "-DHEADLESS=OFF",
        "-DBUILD_AAX=OFF", "-DBUILD_LV2=OFF", "-DBUILD_CLAP=OFF",
        "-DT3K_BUILD_UI_TESTBED=OFF",
    ]
    if system == "Linux":
        config.append(f"-DCMAKE_TOOLCHAIN_FILE={SOURCE / 'cmake/linux-toolchain.cmake'}")
    else:
        # An explicit SDK is optional for local WASAPI-only experiments, but
        # required by CI so a missing ASIO build cannot masquerade as success.
        if args.asio_sdk:
            sdk = Path(args.asio_sdk).resolve()
            if not (sdk / "common" / "iasiodrv.h").is_file():
                parser.error("ASIO SDK must contain common/iasiodrv.h.")
            config.append(f"-DASIO_SDK_PATH={sdk.as_posix()}")
        else:
            config.append("-DASIO_SDK_PATH=")
    env = os.environ.copy()
    env["T3K_UPDATE_NOTICE"] = "false"
    run(*config, env=env)
    run("cmake", "--build", str(BUILD), "--config", "Release",
        "--target", "TONE3000_Standalone", "DspTests", "EqPinchTests",
        "--parallel", str(args.jobs), env=env)
    run("ctest", "--test-dir", str(BUILD / "test"), "-C", "Release",
        "--output-on-failure", "--no-tests=error", env=env)
    app = BUILD / "plugin" / "TONE3000_artefacts" / "Release" / "Standalone"
    binary = app / ("TONE3000.exe" if system == "Windows" else "TONE3000")
    if not binary.is_file():
        raise SystemExit(f"Standalone build output not found: {binary}")
    print(f"Development baseline executable (not installed): {binary}")


if __name__ == "__main__":
    main()
