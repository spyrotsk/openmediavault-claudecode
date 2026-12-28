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

{% set config = salt['omv_conf.get']('conf.service.claudecode') %}

{% if config.enable | to_bool %}

configure_claude_code_unit:
  file.managed:
    - name: "/etc/systemd/system/claude-code-remote.service"
    - source:
      - salt://{{ tpldir }}/files/claude-code-remote.service.j2
    - template: jinja
    - context:
        config: {{ config | json }}
    - user: root
    - group: root
    - mode: '0644'

claude_code_systemctl_daemon_reload:
  module.run:
    - service.systemctl_reload:
    - require:
      - file: configure_claude_code_unit

start_claude_code_service:
  service.running:
    - name: claude-code-remote
    - enable: True
    - require:
      - module: claude_code_systemctl_daemon_reload
    - watch:
      - file: configure_claude_code_unit

{% else %}

stop_claude_code_service:
  service.dead:
    - name: claude-code-remote
    - enable: False

remove_claude_code_unit:
  file.absent:
    - name: "/etc/systemd/system/claude-code-remote.service"
    - require:
      - service: stop_claude_code_service

claude_code_systemctl_daemon_reload:
  module.run:
    - service.systemctl_reload:

{% endif %}
