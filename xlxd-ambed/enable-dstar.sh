#!/bin/bash
# Convert AMBE(2400) input too (both directions, the default). --force: even on air
# SPDX-License-Identifier: GPL-3.0-or-later
HERE=$(cd "$(dirname "$0")" && pwd)
. "$HERE/common.sh"
check_root
parse_force "$@"
set_dstar_input 1
