# zum

zum is BrescaOS's software manager. 

## Usage

```console
$ zum --help
```

## Build

`image/Containerfile` compiles zum in its own stage, `zum-build`, so the
compilers and `-devel` packages stay out of the image. To build it outside
the image you need cmake, extra-cmake-modules, gcc-c++, qt6-qtbase-devel and
kf6-ki18n-devel.

## Tests

| Command | Where | What it checks |
| --- | --- | --- |
| `make check-zum` | Without the image | Compiles zum into `build/zum/` and runs `tests/CMakeLists.txt`|
| `make test` | On the host, in the image | `tests/zum.bats`: `zum` is in `PATH` and prints a version; the help in Spanish, Catalan and English |
