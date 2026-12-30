#!/bin/bash
# Start ambed at boot. The running ambed and xlxd are not touched.
# SPDX-License-Identifier: GPL-3.0-or-later
HERE=$(cd "$(dirname "$0")" && pwd)
. "$HERE/common.sh"
check_root
[ -f "$UNIT_FILE" ] && [ -x "$DIR/ambed" ] || die "導入されていません（先に install.sh） / not installed"
systemctl enable "$UNIT"
echo "完了 / done. $UNIT: enabled=$(systemctl is-enabled "$UNIT") active=$(systemctl is-active "$UNIT" || true)"
systemctl is-enabled --quiet xlxd || echo "注意: xlxd の自動起動が無効です / xlxd is not enabled"
