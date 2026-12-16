"""Offline G1 logic and wiring checks. No UE binaries or third-party packages."""
from pathlib import Path
import csv
import json
import os
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "Source/PROJECT_ZERO"


def read(file):
    return file.read_text(encoding="utf-8")


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def wiring():
    descriptor = json.loads(read(ROOT / "PROJECT_ZERO.uproject"))
    require(descriptor["Modules"][0]["Name"] == "PROJECT_ZERO", "module")
    for suffix in ("", "Editor"):
        name = f"PROJECT_ZERO{suffix}"
        target = read(ROOT / f"Source/{name}.Target.cs")
        require(f"class {name}Target" in target and "BuildSettingsVersion.Latest" in target, name)
    engine = read(ROOT / "Config/DefaultEngine.ini")
    for key in ("GameDefaultMap", "EditorStartupMap"):
        require(f"{key}=/Engine/Maps/Entry" in engine, key)
    require("GlobalDefaultGameMode=/Script/PROJECT_ZERO.ZeroGameMode" in engine, "game mode")
    require("/Engine/Maps/Entry" in read(ROOT / "Config/DefaultGame.ini"), "cook map")
    launcher = read(ROOT / "Start-ProjectZero.cmd")
    require(launcher.isascii(), "cmd encoding")
    labels = set(re.findall(r"^:(\w+)", launcher, re.M))
    require(set(re.findall(r"goto :(\w+)", launcher)) <= labels, "cmd flow")
    require(launcher.index("PROJECT_ZEROEditor Win64 Development") <
            launcher.index('if not "%RC%"=="0"') < launcher.index('"%EDITOR%" "%PROJECT%"'), "launch order")
    input_ini = read(ROOT / "Config/DefaultInput.ini")
    actions = set(re.findall(r'ActionName="(\w+)"', input_ini))
    axes = set(re.findall(r'AxisName="(\w+)"', input_ini))
    player = read(SRC / "ZeroPlayer.cpp")
    require(actions == set(re.findall(r'Bind(?:Action)?\(TEXT\("(\w+)"', player)), "action mapping")
    require(axes == set(re.findall(r'BindAxis\(TEXT\("(\w+)"', player)), "axis mapping")
    for header in SRC.glob("*.h"):
        body = read(header)
        if "GENERATED_BODY" in body:
            includes = re.findall(r'#include "(.+)"', body)
            require(includes[-1] == header.stem + ".generated.h", str(header))
    for file in SRC.glob("*.cpp"):
        for inc in re.findall(r'#include "(Zero\w+.h)"', read(file)):
            require((SRC / inc).exists(), inc)
    with (ROOT / "Docs/Budget_Ledger.csv").open(encoding="utf-8") as f:
        for row in csv.DictReader(f):
            require((ROOT / row["evidence"]).is_file(), row["task_id"])
    print(f"PASS project wiring: {len(actions)} actions, {len(axes)} axes, launcher, targets, map, evidence paths", flush=True)


def main():
    wiring()
    subprocess.run([sys.executable, str(ROOT / "Tests/budget.py")], check=True)
    with tempfile.TemporaryDirectory() as tmp:
        compiler = os.environ.get("CXX", "g++")
        for case in ("Run", "Echo"):
            exe = Path(tmp) / (case + (".exe" if os.name == "nt" else ""))
            for mode in ([], ["-ffast-math"]):
                cmd = [compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                       "-fno-exceptions", "-O2", *mode, str(ROOT / f"Tests/{case}.cpp"), "-o", str(exe)]
                print(f"{case}  {' '.join(mode) or 'standard'}", flush=True)
                subprocess.run(cmd, check=True)
                subprocess.run([str(exe)], check=True)
    print("PASS host checks only. Unreal Editor, Windows packaging and gameplay: NOT RUN.")


if __name__ == "__main__":
    main()
