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
# Builds the package with dpkg-deb only. 'dpkg-buildpackage -us -uc' works as
# well if debhelper is installed.
set -e
cd "$(dirname "$0")"
version=$(sed -n '1s/.*(\(.*\)).*/\1/p' debian/changelog)
root=$(mktemp -d); trap 'rm -rf "$root"' EXIT
chmod 0755 "$root"
cp -r usr srv "$root/"
mkdir -p "$root/DEBIAN" "$root/usr/share/doc/openmediavault-claudecode"
cp debian/copyright "$root/usr/share/doc/openmediavault-claudecode/"
gzip -9nc debian/changelog > "$root/usr/share/doc/openmediavault-claudecode/changelog.gz"
{
	sed -n '/^Package:/,$p' debian/control | sed -n '1p'
	echo "Version: $version"
	sed -n '/^Maintainer:/p; /^Section:/p; /^Homepage:/p' debian/control
	sed -n 's/^XB-//p' debian/control
	sed -n '/^Package:/,$p' debian/control | sed '1d'
} > "$root/DEBIAN/control"
cp debian/openmediavault-claudecode.triggers "$root/DEBIAN/triggers"
for f in postinst prerm postrm; do install -m 0755 "debian/openmediavault-claudecode.$f" "$root/DEBIAN/$f"; done
find "$root/usr" "$root/srv" -type d -exec chmod 0755 {} +
find "$root/usr" "$root/srv" -type f -exec chmod 0644 {} +
chmod 0755 "$root/usr/sbin/omv-claude-code" "$root"/usr/share/openmediavault/confdb/create.d/*.sh
dpkg-deb --root-owner-group --build "$root" "../openmediavault-claudecode_${version}_all.deb"
