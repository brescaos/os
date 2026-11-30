# zum

zum is BrescaOS's software manager. 

## Usage

```console
$ zum --help
```

## Build

`image/Containerfile` compiles zum in its own stage, `zum-build`, so the
compilers and `-devel` packages stay out of the image.

## Tests

| Command | Where | What it checks |
| --- | --- | --- |
| `make check-zum` | Without the image | Compiles zum into `build/zum/` and runs `tests/CMakeLists.txt`, zum-desktop's window offscreen (`tests/desktop/`) too |
| `make test` | On the host, in the image |  |
