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

## Build

`image/Containerfile` compiles zum in its own stage, `zum-build`, so the
compilers and `-devel` packages stay out of the image.

## Tests

| Command | Where | What it checks |
| --- | --- | --- |
| `make check-zum` | Without the image | Compiles zum into `build/zum/` and runs `tests/CMakeLists.txt`|
| `make test` | On the host, in the image |  |
