# Contributing

## Build and test

Configure and build the project, then run its unit tests:

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Dependencies are fetched by CMake. Linux builds require the system OpenGL, X11,
and audio development packages documented in the README.

## Static analysis

Install `clang-tidy`, `clang-format`, and `clangd` (for example,
`sudo apt install clang-tidy clang-format clangd` on Debian or Ubuntu).
Formatting can be checked with:

```sh
bash scripts/checkFormat.sh
```

`clangd` can use the generated `build/compile_commands.json`; the root
`.clangd` file points it to that compilation database.

Enable `clang-tidy` during CMake configuration:

```sh
cmake -S . -B build -DOVERLOADED_ENABLE_CLANG_TIDY=ON
cmake --build build --parallel
```

The configured analyzer checks run on project targets during compilation.
The option is off by default and configuration fails clearly if the executable
is unavailable.

## Git hooks

Install `pre-commit`, configure this checkout to use the versioned hook, and
configure the build with clang-tidy enabled:

```sh
git config --local core.hooksPath .githooks
pre-commit install-hooks
cmake -S . -B build -DOVERLOADED_ENABLE_CLANG_TIDY=ON
```

The pre-commit hook checks YAML and whitespace, formats staged C++ files, and
runs clang-tidy using `build/compile_commands.json`. The hook also runs in the
Dev Container after setup.

## Development environments

- `nix develop` provides the compiler, CMake/Ninja, Clang tools, pre-commit,
  OpenGL, X11, and audio development dependencies. `nix fmt` formats
  `flake.nix`.
- Open the repository in a Dev Container to use the matching Ubuntu toolchain
  and editor extensions.

## Changes

Keep changes focused, add regression tests for changed behavior, and avoid
editing vendored files under `vendor/` unless updating the upstream copy.
