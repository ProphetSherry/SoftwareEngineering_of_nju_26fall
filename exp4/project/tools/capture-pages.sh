#!/usr/bin/env bash
# Render all routed pages against a fresh, isolated demonstration database.
set -euo pipefail
campus_project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
source "$campus_project_dir/tools/environment.sh"
campus_capture_dir="${1:-$campus_project_dir/evidence/页面测试截图/$(TZ=Asia/Shanghai date +%Y%m%d-%H%M%S)}"
mkdir -p "$campus_capture_dir"
campus_capture_dir="$(cd -- "$campus_capture_dir" && pwd)"
cmake --build "$campus_project_dir/build" -j "${CAMPUS_BUILD_JOBS:-4}"
campus_capture_temp="$(mktemp -d /tmp/campus-page-capture.XXXXXX)"
trap 'rm -rf -- "$campus_capture_temp"' EXIT
QT_QPA_PLATFORM=offscreen QT_IM_MODULE=compose \
  "$campus_project_dir/build/campus_gui" --db "$campus_capture_temp/screenshots.db" \
  --demo --smoke "$campus_capture_dir" > "$campus_capture_dir/capture.log" 2>&1
python3 "$campus_project_dir/tools/screenshot-gallery.py" "$campus_capture_dir/全部页面"
printf '截图目录：%s/全部页面\n浏览索引：%s/全部页面/index.html\n' \
  "$campus_capture_dir" "$campus_capture_dir"
