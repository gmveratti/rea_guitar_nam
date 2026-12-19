#!/usr/bin/env python3
"""Reproducible build, test, and benchmark driver for VTTRIG (Windows & Linux)."""
from __future__ import annotations

import argparse
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
DSP_SRC = ROOT / "vttrig_dsp"
DSP_BUILD = ROOT / "build" / "vttrig_dsp"
APP_SRC = ROOT / "vttrig_app"
APP_BUILD = ROOT / "build" / "vttrig_app"
OUT_BUILDS = ROOT.parent / "builds"

COMMUNITY_T3K_KEY = "t3k_pub_Ej7NYu-huVjA5TwLPTb_7xTblnD4ghQG"


def run(cmd: list[str], cwd: Path = ROOT, env: dict[str, str] | None = None) -> None:
    print("+", " ".join(cmd), flush=True)
    subprocess.run(cmd, cwd=cwd, env=env, check=True)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", default="Release", choices=["Debug", "Release"])
    parser.add_argument("--jobs", type=int, default=max(2, (os.cpu_count() or 4) // 2))
    parser.add_argument("--asio-sdk", type=Path, default=None)
    parser.add_argument("--skip-app", action="store_true", help="Only build and test vttrig_dsp")
    args = parser.parse_args()

    system = platform.system()
    env = os.environ.copy()
    env.setdefault("T3K_PUBLISHABLE_KEY", COMMUNITY_T3K_KEY)
    env["T3K_UPDATE_NOTICE"] = "false"

    # 1. Build & test vttrig_dsp
    dsp_cfg = ["cmake", "-S", str(DSP_SRC), "-B", str(DSP_BUILD), f"-DCMAKE_BUILD_TYPE={args.config}"]
    if shutil.which("ninja"):
        dsp_cfg.extend(["-G", "Ninja"])
    run(dsp_cfg, env=env)
    run(["cmake", "--build", str(DSP_BUILD), "--config", args.config, "--parallel", str(args.jobs)], env=env)
    run(["ctest", "--test-dir", str(DSP_BUILD), "-C", args.config, "--output-on-failure"], env=env)

    bench_candidates = [
        DSP_BUILD / "vttrig_dsp_bench.exe",
        DSP_BUILD / args.config / "vttrig_dsp_bench.exe",
        DSP_BUILD / "vttrig_dsp_bench",
    ]
    for b in bench_candidates:
        if b.is_file():
            run([str(b)], env=env)
            break

    if args.skip_app:
        return

    # 2. Build & test vttrig_app
    app_cfg = [
        "cmake", "-S", str(APP_SRC), "-B", str(APP_BUILD),
        f"-DCMAKE_BUILD_TYPE={args.config}",
        "-DHEADLESS=OFF",
        "-DBUILD_AAX=OFF",
        "-DBUILD_LV2=OFF",
        "-DT3K_BUILD_UI_TESTBED=OFF",
    ]
    if system == "Linux":
        app_cfg.append(f"-DCMAKE_TOOLCHAIN_FILE={APP_SRC / 'cmake/linux-toolchain.cmake'}")
    if shutil.which("ninja"):
        app_cfg.extend(["-G", "Ninja"])

    if system == "Windows" and args.asio_sdk:
        sdk = args.asio_sdk.resolve()
        if not (sdk / "common" / "iasiodrv.h").is_file():
            raise SystemExit(f"Invalid ASIO SDK path (missing common/iasiodrv.h): {sdk}")
        app_cfg.append(f"-DASIO_SDK_PATH={sdk.as_posix()}")

    run(app_cfg, env=env)
    run(
        [
            "cmake", "--build", str(APP_BUILD), "--config", args.config,
            "--target", "TONE3000_Standalone", "DspTests", "EqPinchTests",
            "--parallel", str(args.jobs),
        ],
        env=env,
    )
    run(["ctest", "--test-dir", str(APP_BUILD), "-C", args.config, "--output-on-failure"], env=env)

    # Stage standalone executable into workspace builds/
    OUT_BUILDS.mkdir(parents=True, exist_ok=True)
    exe_name = "VTTRIG.exe" if system == "Windows" else "VTTRIG"
    artefacts = APP_BUILD / "plugin" / "TONE3000_artefacts" / args.config / "Standalone" / exe_name
    if artefacts.is_file():
        dst = OUT_BUILDS / exe_name
        shutil.copy2(artefacts, dst)
        print(f"Staged VTTRIG standalone binary: {dst}", flush=True)


if __name__ == "__main__":
    main()
