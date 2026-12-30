#!/bin/bash
# Installer for XLX 2.7.x + QSO One.
# Build ambed (software conversion) from source and run it next to a running xlxd 2.7.x.
# xlxd, its ini and its service are not changed. Nothing starts at boot (see enable-autostart.sh).
# usage: sudo ./install.sh [--accept-notice] [--allow-low-memory]
# SPDX-License-Identifier: GPL-3.0-or-later
HERE=$(cd "$(dirname "$0")" && pwd)
. "$HERE/common.sh"

XLXD_URL=https://github.com/LX3JL/xlxd
XLXD_COMMIT=5428e412f15df6c4a3d6504069d94526f66ccd42
XCONV_URL=https://github.com/ji2tab/xconv
XCONV_COMMIT=5cd4ccba8ff48b2b5213bd19048f5bd078164a12
PATCH=$HERE/patch/xlxd-5428e41-ambed-xconv.patch
NEED_MB=300     # memory + free swap below this: warn and ask. Provisional, not measured on small machines
STOP_MB=60      # the build is stopped below this (protects the running xlxd). Provisional too
NEED_DISK_MB=300

ACCEPTED=
ALLOW_LOW=
for arg in "$@"; do
  case "$arg" in
    --accept-notice) ACCEPTED=--accept-notice ;;
    --allow-low-memory) ALLOW_LOW=1 ;;
    *) die "使い方 / usage: sudo ./install.sh [--accept-notice] [--allow-low-memory]" ;;
  esac
done

# ---- notice and consent: nothing is changed before this ----
[ -s "$HERE/notice-ja.txt" ] && [ -s "$HERE/notice-en.txt" ] || die "注意事項のファイルがありません / notice files missing"
cat "$HERE/notice-ja.txt"; echo; cat "$HERE/notice-en.txt"; echo
if [ -z "$ACCEPTED" ]; then
  { exec 3</dev/tty; } 2>/dev/null || die "端末がありません。確認を省くには --accept-notice が必要です / no tty: use --accept-notice"
  echo "Do you accept the notice above, including responsibility regarding patents and other rights?"
  echo "Type yes to accept."
  echo
  echo "上記の注意事項（特許その他の権利に関する責任を含む）を承諾しますか？"
  printf '承諾する場合は yes と入力してください: '
  answer=
  IFS= read -r answer <&3 || true
  exec 3<&-
  [ "$answer" = yes ] || { echo "承諾されなかったため、何も変更せず終了します / not accepted, nothing changed"; exit 1; }
  ACCEPTED="yes 入力"
fi

# ---- checks ----
check_root
missing=
for c in git g++ gcc make systemctl journalctl ss awk ldd; do command -v "$c" >/dev/null || missing="$missing $c"; done
[ -z "$missing" ] || die "必要なコマンドがありません:$missing（Debian 系: apt install git g++ make） / missing commands"
[ -s "$PATCH" ] || die "パッチがありません / patch missing: $PATCH"
require_xlxd
systemctl is-active --quiet "$UNIT" && die "$UNIT は起動済みです。先に stop.sh を実行してください / already running"
pgrep -x ambed >/dev/null && die "別の ambed が動いています / another ambed is running"
ss -lunH | awk '{print $4}' | grep -Eqx '(127\.0\.0\.1|0\.0\.0\.0|\*):10100' && die "127.0.0.1:10100 が使用中です / port in use"

mem_mb() { awk '/^(MemAvailable|SwapFree):/ {s+=$2} END {print int(s/1024)}' /proc/meminfo; }
low_note=
have=$(mem_mb)
if [ "$have" -lt "$NEED_MB" ]; then
  echo "警告: 空きメモリ+空き swap が ${have} MB で、目安の ${NEED_MB} MB 未満です。"
  echo "この目安は暫定値で、実測に基づく下限ではありません。ビルドが失敗したり、同じ機器で動いている xlxd に影響したりする可能性があります。"
  echo "Warning: ${have} MB of memory + free swap, below the provisional ${NEED_MB} MB (not a measured minimum)."
  if [ -z "$ALLOW_LOW" ]; then
    { exec 3</dev/tty; } 2>/dev/null || die "端末がありません。このまま続行するには --allow-low-memory が必要です / no tty: use --allow-low-memory"
    printf '続行する場合は yes と入力してください / type yes to continue: '
    answer=
    IFS= read -r answer <&3 || true
    exec 3<&-
    [ "$answer" = yes ] || { echo "中止しました。何も変更していません / stopped, nothing changed"; exit 1; }
  fi
  low_note="、空きメモリ ${have} MB で続行"
fi
disk=$(df -Pm /var/tmp | awk 'NR==2 {print $4}')
[ "$disk" -ge "$NEED_DISK_MB" ] || die "/var/tmp の空きが ${disk} MB です。${NEED_DISK_MB} MB 以上必要です / not enough disk"

echo "$(date '+%F %T %z') 注意事項を承諾して実行 (${ACCEPTED})${low_note}" >> "$LOG"

# ---- build ----
B=$(mktemp -d /var/tmp/xlxd-ambed.XXXXXX)
build_pid=
cleanup() {
  if [ -n "$build_pid" ]; then kill -TERM -- "-$build_pid" 2>/dev/null || true; fi
  rm -rf -- "$B"
}
trap cleanup EXIT
trap 'exit 1' INT TERM HUP

fetch() {  # url commit dir
  git init -q "$3"
  git -C "$3" fetch -q --depth 1 "$1" "$2"
  git -C "$3" -c advice.detachedHead=false checkout -q FETCH_HEAD
  [ "$(git -C "$3" rev-parse HEAD)" = "$2" ] || die "取得したコミットが一致しません / unexpected commit: $1"
}
echo "== 取得 / fetch"
fetch "$XLXD_URL" "$XLXD_COMMIT" "$B/xlxd"
fetch "$XCONV_URL" "$XCONV_COMMIT" "$B/xconv"
git -C "$B/xlxd" apply "$PATCH"

echo "== ビルド / build（低い優先度、1 並列。時間がかかります）"
started=$(date +%s)
setsid nice -n 19 make -C "$B/xlxd/ambed" -j1 XCONV=1 XCONV_DIR="$B/xconv" \
  CC="${CXX:-g++}" XCONV_CC="${CC:-gcc}" > "$B/build.log" 2>&1 &
build_pid=$!
low=$(mem_mb)
while kill -0 "$build_pid" 2>/dev/null; do
  now=$(mem_mb); [ "$now" -lt "$low" ] && low=$now
  [ "$now" -ge "$STOP_MB" ] || die "ビルド中に空きメモリが ${now} MB になったため中止しました / stopped: low memory"
  sleep 1
done
if ! wait "$build_pid"; then build_pid=; tail -30 "$B/build.log" >&2; die "ビルドに失敗しました / build failed"; fi
build_pid=
echo "ビルド時間 $(( $(date +%s) - started )) 秒、ビルド中の空きメモリ+swap の最小 ${low} MB"

# ---- install ----
require_idle
pid=$(xlxd_pid)
install -d -m 755 "$DIR"
[ -f "$DIR/ambed.ini" ] && cp -p -- "$DIR/ambed.ini" "$DIR/ambed.ini.bak"
install -m 755 "$B/xlxd/ambed/ambed" "$DIR/ambed"
install -m 644 "$B/xlxd/ambed/libqso_xc.so" "$DIR/libqso_xc.so"
install -m 644 "$HERE/ambed.ini" "$DIR/ambed.ini"
printf 'xlxd %s\nxconv %s\n' "$XLXD_COMMIT" "$XCONV_COMMIT" > "$DIR/SOURCES"
install -m 644 "$HERE/ambed-xconv.service" "$UNIT_FILE"
if ldd "$DIR/ambed" | grep -q 'not found'; then ldd "$DIR/ambed"; die "共有ライブラリが足りません / missing libraries"; fi

echo "== 起動 / start"
systemctl daemon-reload
since=$(date +%s)
systemctl start "$UNIT"
fail() {
  echo "失敗 / failed: $*" >&2
  journalctl -u "$UNIT" -n 30 --no-pager || true
  systemctl stop "$UNIT" || true
  echo "$UNIT は停止しました。ファイルは残っています（削除は uninstall.sh）" >&2
  exit 1
}
sleep 3
systemctl is-active --quiet "$UNIT" || fail "ambed が起動していません"
if ss -lunpH | grep '"ambed"' | awk '{print $4}' | grep -v '^127\.0\.0\.1:'; then fail "ambed が 127.0.0.1 以外で待ち受けています"; fi
wait_xlxd_log "Transcoder connected" "$since" 40 || fail "xlxd が 'Transcoder connected' を出しません"
[ "$(xlxd_pid)" = "$pid" ] || fail "xlxd の PID が変わりました"

ss -lunpH | grep '"ambed"'
ps -o pid,user,rss,pcpu,etime,cmd -C ambed
echo "完了 / done. xlxd は再起動していません。"
systemctl is-enabled --quiet "$UNIT" || echo "再起動後も使うには enable-autostart.sh を実行してください。"
