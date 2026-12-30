#!/bin/bash
# Do not start ambed at boot. The running ambed is not stopped (stop.sh does that).
# SPDX-License-Identifier: GPL-3.0-or-later
HERE=$(cd "$(dirname "$0")" && pwd)
. "$HERE/common.sh"
check_root
[ -f "$UNIT_FILE" ] || die "導入されていません / not installed"
systemctl disable "$UNIT"
echo "完了 / done. $UNIT: enabled=$(systemctl is-enabled "$UNIT" || true) active=$(systemctl is-active "$UNIT" || true)"
