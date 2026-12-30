# shared by the scripts in this folder (sourced, not run)
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
DIR=/ambed-xc
UNIT=ambed-xconv.service
UNIT_FILE=/etc/systemd/system/ambed-xconv.service
LOG=/var/log/xlxd-ambed-install.log

die() { echo "中断 / abort: $*" >&2; exit 1; }

check_root() { [ "$(id -u)" -eq 0 ] || die "root で実行してください / run as root (sudo)"; }

xlxd_pid() { systemctl show -p MainPID --value xlxd; }

# xlxd 2.7.x running as xlxd.service, talking to an ambed on this machine
require_xlxd() {
  local pid ini xml ver
  systemctl is-active --quiet xlxd || die "xlxd.service が稼働していません / xlxd.service is not active"
  pid=$(xlxd_pid)
  [ "${pid:-0}" -gt 0 ] || die "xlxd の PID が取得できません / cannot get the xlxd PID"
  ini=$(tr '\0' '\n' < "/proc/$pid/cmdline" | sed '/^$/d' | tail -1)
  [ -f "$ini" ] || die "xlxd の設定ファイルが特定できません（xlxd 2.7.x は「xlxd /path/xlxd.ini」で起動します） / cannot find xlxd.ini"
  xml=$(sed -n 's/\r$//; s/^[[:space:]]*XML_PATH[[:space:]]*=[[:space:]]*//p' "$ini" | tail -1)
  xml=${xml:-/var/log/xlxd.xml}
  [ -n "$(find "$xml" -mmin -3 2>/dev/null)" ] || die "$xml が更新されていません。版を確認できません / cannot check the version"
  ver=$(sed -n 's:.*<Version>\(.*\)</Version>.*:\1:p' "$xml" | head -1)
  case "$ver" in 2.7.*) ;; *) die "xlxd の版が 2.7.x ではありません: '${ver}' / xlxd 2.7.x is required" ;; esac
  grep -Eq '^[[:space:]]*TRANSCODER_HOST[[:space:]]*=[[:space:]]*127\.0\.0\.1[[:space:]]*'$'\r''?$' "$ini" \
    || die "$ini の TRANSCODER_HOST が 127.0.0.1 ではありません / TRANSCODER_HOST must be 127.0.0.1"
  if grep -E '^[[:space:]]*TRANSCODER_PORT[[:space:]]*=' "$ini" | grep -Evq '=[[:space:]]*10100[[:space:]]*'$'\r''?$'; then
    die "TRANSCODER_PORT が 10100 ではありません / TRANSCODER_PORT must be 10100"
  fi
  [ -n "$(journalctl _PID="$pid" -q -n 1 --no-pager 2>/dev/null)" ] \
    || die "xlxd のログが journal にありません。送信中の判定と接続確認ができません / xlxd does not log to the journal"
  echo "xlxd $ver (PID $pid, $ini)"
}

# modules xlxd is streaming on right now, from its own journal (empty = idle).
# An "Opening" older than 300 s with no "Closing" is treated as a lost log line.
active_modules() {
  local pid out
  pid=$(xlxd_pid)
  [ "${pid:-0}" -gt 0 ] || die "xlxd の PID が取得できません / cannot get the xlxd PID"
  out=$(journalctl _PID="$pid" -q -o short-unix --no-pager --since "-15 min") || die "journal が読めません / cannot read the journal"
  printf '%s\n' "$out" | awk -v now="$(date +%s)" '
    match($0, /(Opening stream on module|Late entry: promoted on module) [A-Z]/) { open[substr($0, RSTART+RLENGTH-1, 1)] = $1 }
    match($0, /Closing stream of module [A-Z]/) { delete open[substr($0, RSTART+RLENGTH-1, 1)] }
    END { for (m in open) if (now - open[m] < 300) printf "%s ", m }'
}

# FORCE=1 (--force) skips the check
require_idle() {
  if [ "${FORCE:-0}" = 1 ]; then echo "注意: --force のため送信中の確認を省略 / not checking for transmissions"; return; fi
  local a b
  a=$(active_modules); sleep 5; b=$(active_modules)
  [ -z "$a$b" ] || die "送信中です（モジュール: ${b:-$a}）。終わってから再実行してください / a transmission is on air"
  echo "送信中なし（5 秒間隔で 2 回確認） / idle"
}

parse_force() {
  FORCE=0
  case "${1:-}" in
    "") ;;
    --force) FORCE=1 ;;
    *) die "不明な引数 / unknown argument: $1" ;;
  esac
}

# wait up to $3 seconds for xlxd to log $1 after epoch $2
wait_xlxd_log() {
  local i
  for i in $(seq "$3"); do
    journalctl -u xlxd -q --no-pager --since "@$2" | grep -F "$1" && return 0
    sleep 1
  done
  return 1
}

# switch XCONV_DSTAR_INPUT in the installed ambed.ini. ambed is stopped and started, not
# "restarted": xlxd logs "Transcoder connected" only after it has noticed the loss (30 s).
set_dstar_input() {
  local want=$1 ini=/ambed-xc/ambed.ini bak=/ambed-xc/ambed.ini.bak since pid
  require_xlxd
  systemctl is-active --quiet "$UNIT" || die "$UNIT が稼働していません / not running"
  [ "$(grep -cE '^XCONV_DSTAR_INPUT=[01]$' "$ini")" = 1 ] || die "$ini の XCONV_DSTAR_INPUT の行が想定と違います / unexpected ini"
  if grep -qx "XCONV_DSTAR_INPUT=$want" "$ini"; then echo "すでに XCONV_DSTAR_INPUT=$want です / nothing to do"; return 0; fi
  pid=$(xlxd_pid)
  require_idle
  cp -p -- "$ini" "$bak"
  trap 'trap "" PIPE; cp -p -- /ambed-xc/ambed.ini.bak /ambed-xc/ambed.ini; systemctl restart ambed-xconv.service; echo "失敗または中断: ambed.ini を元に戻して起動し直しました / failed, previous setting restored" >&2' EXIT
  since=$(date +%s)
  systemctl stop "$UNIT"
  echo "ambed を停止。xlxd が切断に気づくのを最大 45 秒待ちます（この間の送信は変換されません）"
  wait_xlxd_log "Transcoder keepalive timeout" "$since" 45 || echo "注意: 'keepalive timeout' が出ないまま続行します"
  sed -i "s/^XCONV_DSTAR_INPUT=[01]\$/XCONV_DSTAR_INPUT=$want/" "$ini"
  since=$(date +%s)
  systemctl start "$UNIT"
  sleep 3
  systemctl is-active --quiet "$UNIT" || die "ambed が起動していません / ambed did not start"
  wait_xlxd_log "Transcoder connected" "$since" 40 || die "xlxd が 'Transcoder connected' を出しません"
  [ "$(xlxd_pid)" = "$pid" ] || die "xlxd の PID が変わりました / xlxd restarted"
  trap - EXIT
  grep -x 'XCONV_DSTAR_INPUT=[01]' "$ini"
  echo "完了 / done（変更前: $bak）"
}
