#!/bin/bash
# Remove the service and the installed files. xlxd is not touched. --force: even on air
# SPDX-License-Identifier: GPL-3.0-or-later
HERE=$(cd "$(dirname "$0")" && pwd)
. "$HERE/common.sh"
check_root
parse_force "$@"
if systemctl is-active --quiet "$UNIT"; then
  if systemctl is-active --quiet xlxd; then require_idle; fi
  systemctl stop "$UNIT"
fi
if [ -e /etc/systemd/system/ambed-xconv.service ]; then systemctl disable "$UNIT"; fi
rm -f -- /etc/systemd/system/ambed-xconv.service
rm -f -- /ambed-xc/ambed /ambed-xc/libqso_xc.so /ambed-xc/ambed.ini /ambed-xc/ambed.ini.bak /ambed-xc/SOURCES
if [ -d /ambed-xc ]; then rmdir -- /ambed-xc || echo "注意: /ambed-xc に別のファイルがあるため残しました"; fi
systemctl daemon-reload
systemctl reset-failed "$UNIT" 2>/dev/null || true
echo "完了 / done. xlxd=$(systemctl is-active xlxd)（承諾の記録 $LOG は残します）"
