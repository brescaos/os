# zum

zum is BrescaOS's software manager. 

## Usage

```console
$ zum --help
```

Once Homebrew is installed, anyone can search it (`brew search`, `brew
info`…) without a password, from the package index an administrator's
`brew install`, `upgrade` or `update` keeps; only administrators install
or remove packages. `brew info` doesn't show how many install a package:
`https://formulae.brew.sh/formula/<name>` does.

`sudo zum update` updates the catalogs searching reads, at once: Homebrew's
(`brew update`, as `linuxbrew` in its sandbox, only if Homebrew is
installed) and Flatpak's (`flatpak update --appstream`, as root, in a unit
of its own). `--brew` or `--flatpak` picks one. Ctrl+C stops both.
`zum-update.timer` runs it a minute after boot and every 6 hours
(`journalctl -u zum-update.service`). One zum at a time installs, removes
or updates (`/run/zum.lock`): another one says so and exits.

zum logs what the commands it runs print to the system journal, each line
of `zum update` after its source (`brew: …`, `flatpak: …`). On a failure,
and after installing, it shows the command that shows a run's log:
`journalctl -b _PID=<zum's>`. Administrators read it without `sudo`.

## Build

`image/Containerfile` compiles zum in its own stage, `zum-build`, so the
compilers and `-devel` packages stay out of the image.

## Tests

| Command | Where | What it checks |
| --- | --- | --- |
| `make check-zum` | Without the image | Compiles zum into `build/zum/` and runs `tests/CMakeLists.txt`|
| `make test` | On the host, in the image |  |
