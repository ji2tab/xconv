#!/bin/bash
# Stop ambed and confirm that xlxd is back to working without conversion. --force: even on air
# SPDX-License-Identifier: GPL-3.0-or-later
HERE=$(cd "$(dirname "$0")" && pwd)
. "$HERE/common.sh"
check_root
parse_force "$@"
systemctl is-active --quiet "$UNIT" || { echo "$UNIT は動いていません / not running"; exit 0; }
pid=$(xlxd_pid)
if systemctl is-active --quiet xlxd; then require_idle; fi
since=$(date +%s)
systemctl stop "$UNIT"
echo "停止しました。xlxd が切断に気づくのを最大 45 秒待ちます（この間の送信は開始が約 1 秒遅れます）"
if systemctl is-active --quiet xlxd; then
  wait_xlxd_log "Transcoder keepalive timeout" "$since" 45 || die "xlxd の 'Transcoder keepalive timeout' が確認できません"
  [ "$(xlxd_pid)" = "$pid" ] || die "xlxd の PID が変わりました"
fi
echo "完了 / done. xlxd=$(systemctl is-active xlxd) $UNIT=$(systemctl is-active "$UNIT" || true)"
if systemctl is-enabled --quiet "$UNIT"; then echo "注意: 自動起動が有効です。再起動すると ambed はまた起動します（disable-autostart.sh）"; fi
