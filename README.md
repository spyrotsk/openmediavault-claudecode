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

    sudo apt install ./openmediavault-claudecode_8.0.1-1_all.deb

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
  folders this group has access to. With **Protect the system** enabled, only the
  selected shared folder and the home directory of the user are writable.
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
