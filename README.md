# openmediavault-claudecode

Claude Code plugin for openmediavault 8 (arm64 and amd64).

It installs Claude Code from the signed Anthropic apt repository and runs
`claude remote-control` as a systemd service on a shared folder. The sessions are
used from claude.ai/code or the Claude mobile app. This is an unofficial plugin.

## Requirements

- openmediavault 8, 64-bit, at least 4 GB of RAM
- A Claude Pro, Max, Ultra, Team or Enterprise plan. Remote Control supports neither
  API keys nor tokens created by `claude setup-token`.

## Installation

    sudo apt install ./openmediavault-claudecode_8.0.2-1_all.deb

1. Go to **Services | Claude Code | Settings** and press **Install / Update**.
2. Select the shared folder and the user. Leave the service disabled, save and apply
   the changes.
3. Run `sudo omv-claude-code setup` via SSH. Sign in, answer the questions and press
   Ctrl+C when the session URL shows up.
4. Enable the service, save and apply the changes.

Run the setup again after changing the user or the shared folder.

## Renewing the login

`sudo omv-claude-code status` shows when the login ends. Renew it before that date.
Replace `claude-code` if another user is selected:

    sudo systemctl stop claude-code-remote
    sudo -u claude-code -H claude auth login
    sudo systemctl start claude-code-remote

## Notes

- The default user `claude-code` belongs to the group `users` and can read the shared
  folders this group has access to.
- With **Protect the system** enabled, Claude Code only sees the selected shared
  folder, the home directory of the user and the system files it needs, which are
  read-only. All other shared folders and disks are hidden. Make more of them
  available under **Additional shared folders**, either read-only or read/write.
  This does not change the permissions of the shared folders. A shared folder also
  reveals everything inside it. The column **Also reveals** shows other shared
  folders inside it and whether it is the entire disk.
- With **Protect the system** disabled, nothing is hidden and the list is ignored.
- `sudo omv-claude-code setup` runs outside of this protection, so press Ctrl+C as
  soon as the session URL shows up. Members of the group `docker` can bypass it.
- Claude Code is updated via apt, so updates also show up in **Update Management**.
  The service is restarted after an update, which interrupts running work.
- The `bypassPermissions` mode is not available on purpose.
- The spawn mode **One git worktree per session** needs a git repository with at least
  one commit that the selected user can use.
- Purging the plugin removes the user `claude-code` including its login and session
  history. Shared folders are kept. Press **Uninstall** first to remove Claude Code
  itself.

## Troubleshooting

    sudo omv-claude-code status
    sudo journalctl -u claude-code-remote -n 100

## Translations

The user interface is written in English. The template is
`usr/share/openmediavault/locale/openmediavault-claudecode.pot`, translations are
located in `usr/share/openmediavault/locale/<language>/`. Italian is included.

## Building

    ./build.sh

## License

GPL-3.0-or-later
