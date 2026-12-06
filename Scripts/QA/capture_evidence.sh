#!/usr/bin/env bash
# Usage: capture_evidence.sh <name> "<x y z pitch yaw roll>"
# Renders one frame with the plain game mode (no runtime camera moves) and copies it to
# Saved/Evidence/Abandon/<name>.png so later captures never overwrite it.
set -u
ROOT="C:/Users/david/Desktop/Undertow"
OUT="$ROOT/Saved/Evidence/Abandon"
mkdir -p "$OUT"
cd "$ROOT"
echo "$2" > Scripts/QA/shot_pose.txt
rm -f Saved/Screenshots/WindowsEditor/HighresScreenshot*.png
MSYS_NO_PATHCONV=1 timeout 420 "C:/Users/david/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe" \
  "$ROOT/Undertow.uproject" "/Game/Maps/L_CareHome?game=/Script/Engine.GameModeBase" \
  -game -windowed -resx=1600 -resy=900 -nosplash \
  -ExecCmds="py $ROOT/Scripts/QA/delayed_shot.py" >/dev/null 2>&1
SHOT=$(ls Saved/Screenshots/WindowsEditor/HighresScreenshot*.png 2>/dev/null | head -1)
if [ -n "$SHOT" ]; then cp "$SHOT" "$OUT/$1.png"; echo "EVIDENCE $OUT/$1.png"; else echo "EVIDENCE FAILED $1"; fi
