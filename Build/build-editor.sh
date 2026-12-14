#!/bin/bash
set -euo pipefail
engine="${1:?Pass the path to the Unreal Engine installation}"
project="$(cd "$(dirname "$0")/.." && pwd)/HollowWatch.uproject"
"${engine}/Engine/Build/BatchFiles/Mac/Build.sh" HollowWatchEditor Mac Development "$project" -NoHotReloadFromIDE
