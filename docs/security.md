# Security defaults

BrescaOS aims to be safe by default. Here are the list of changes from the base bootc configuration:

| What | Default | Why | To turn it on |
|---|---|---|---|
| Automatic updates (`bootc-fetch-apply-updates.timer`) | Masked | It installs a new version and reboots at once, without asking. Instead, `bresca-updates-check.timer` checks every 6 hours, never installs or reboots, and a tray icon and a notification say what it finds; installing goes through `bresca updates` | — |
| SSH server (`sshd`) | Disabled, still installed | Nothing listens on the network by default | `sudo systemctl enable --now sshd` |
| `sssd` (enterprise logins), `mdmonitor` and `raid-check.timer` (software RAID), `nfs-client.target` (rpcbind, rpc.statd) | Disabled | Not needed on a desktop | `sudo systemctl enable --now <unit>` |
| `rpm-ostree-countme.timer` | Disabled | It counts the system as a Fedora one | — |
| LLMNR in `systemd-resolved` | Off | It answers name queries on every network, which anyone on it can spoof | — |
| Firewall (`firewalld`) | On, zone `default` ("BrescaOS default") for every network without a zone of its own, as every new one is. Of Fedora's zones only `block`, `drop` and `trusted` (firewalld needs them) and `nm-shared` (Wi-Fi hotspot) are kept. Fedora's `gateway-*` policies, for routing other networks, are removed too: they name zones that are gone | Every incoming connection is dropped; only DHCPv6 replies get in | Open a service in Settings > Firewall, or `sudo firewall-cmd --permanent --add-service=<service> && sudo firewall-cmd --reload` (e.g. `ssh`, after enabling `sshd`) |
| Checking for updates and reading their status without a password (polkit, `50-brescaos-updates.rules`) | Only an administrator (group `wheel`) at the computer, only starting `bresca-updates@check` and `bresca-updates@status` | Both only read; downloading, installing, rolling back and anything else with services still ask for a password | — |
| Flatpak's remotes | Only Flathub (`/usr/share/flatpak/remotes.d/flathub.flatpakrepo`), filtered to the apps in `/usr/share/brescaos/flatpak/flathub.filter` and the runtimes they need (everything else, apps and runtimes, denied); Fedora's remote isn't added (`flatpak-add-fedora-repos.service` masked) | Flathub is code from outside Fedora, signed with Flathub's GPG key (in the `.flatpakrepo`, the same as Flathub's own); the filter keeps it to a list of known apps, and hides other apps' extensions (plugins, add-ons) | — |
| Changing the system's Flatpak apps (polkit, `50-brescaos-flatpak.rules`) | Only an administrator (group `wheel`) at the computer, with their password: installing, removing, updating (apps, runtimes and the app list) and configuring remotes. Everyone else is refused; searching and listing stay open to anyone | Fedora lets administrators install and remove without a password, and anyone update | — |
| Installing and uninstalling with Zum's app (polkit, `com.brescaos.zum.manage`, `50-brescaos-zum.rules`) | Only an administrator (group `wheel`) at the computer (an active local session), with their own password, kept 5 minutes for that Zum window, for installs and uninstalls alike; only `/usr/bin/zum install` and `/usr/bin/zum uninstall` through `pkexec` (the rule checks the command line pkexec passes, since the action matches any zum command). Everyone else is refused | Zum's app runs as the user; each install or uninstall it queues runs `pkexec /usr/bin/zum install` (or `uninstall`) `--yes --format=json --<source> -- <id>` as root, which looks as that user (`PKEXEC_UID`), as `sudo zum install` and `sudo zum uninstall` do; Uninstall asks first | — |
| Flatpak as root and per user | Not stopped: `sudo flatpak` changes the system's installation as an administrator would; `flatpak --user` lets anyone install into their own home, from any remote they add, without the filter | Neither can be stopped by polkit or a setting. `--user` reaches only that user's account, which can already run anything it downloads | — |
| Updating the catalogs (`zum-update.timer`) | On: `zum update` a minute after boot and every 6 hours, as root (Homebrew's as `linuxbrew`, in its sandbox, only if it's installed) | Searching (`brew search`, `flatpak search`) works for everyone with a recent catalog. It only connects out: Flathub's signed metadata and Homebrew's index; `brew update` also updates Homebrew's own code, from GitHub. Nothing installed is updated: apps and packages stay as an administrator left them | — |
| Homebrew (`brew`) | Not installed. An administrator installs it for every user with `sudo zum source install brew`, and removes it with `sudo zum source uninstall brew` | It's code from outside Fedora: Homebrew's official installer, from GitHub (`HEAD`) over HTTPS, not checked beyond that, then Homebrew's own updates. | `sudo zum source install brew` |

The disabled units are also in
`/usr/lib/systemd/system-preset/10-brescaos-disable.preset`, so a system's
first boot, which applies the presets, doesn't turn them back on.

Kept from Fedora: SELinux enforcing, Secure Boot with Fedora's signed kernel and shim,
a locked root account, and administrators in `wheel` with a password for
`sudo`.
