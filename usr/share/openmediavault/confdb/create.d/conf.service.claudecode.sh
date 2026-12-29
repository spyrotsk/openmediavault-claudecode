#!/bin/sh
#
# This file is part of openmediavault-claudecode.
#
# @license   https://www.gnu.org/licenses/gpl.html GPL Version 3
# @author    spyrotsk
# @copyright Copyright (c) 2026 spyrotsk
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program. If not, see <https://www.gnu.org/licenses/>.

set -e

. /usr/share/openmediavault/scripts/helper-functions

if ! omv_config_exists "/config/services/claudecode"; then
	omv_config_add_node "/config/services" "claudecode"
	omv_config_add_key "/config/services/claudecode" "enable" "0"
	omv_config_add_key "/config/services/claudecode" "channel" "stable"
	omv_config_add_key "/config/services/claudecode" "username" "claude-code"
	omv_config_add_key "/config/services/claudecode" "sharedfolderref" ""
	omv_config_add_key "/config/services/claudecode" "sessionname" ""
	omv_config_add_key "/config/services/claudecode" "spawnmode" "same-dir"
	omv_config_add_key "/config/services/claudecode" "capacity" "4"
	omv_config_add_key "/config/services/claudecode" "permissionmode" "default"
	omv_config_add_key "/config/services/claudecode" "confine" "1"
	omv_config_add_node "/config/services/claudecode" "sharedfolders"
fi

exit 0
