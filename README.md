# gobot-ai

gobot is an AI tool that plays the game Go. It was created to be part of the Mostra UP in 2027.

## Prerequisites

For running the project you need: 
- C++20 compiler (either g++ >= 10 or clang++ >= 12)
- cmake >= 3.16

You don't need to have _just_, but it is really useful.

## How to run?

If you have _just_, you can:

```sh
# compile and run the project
just run

# check all the recipes
just
```

If you don't have just available, you can run:

```sh
# set config
cmake -B build -DCMAKE_BUILD_TYPE=Release

# compile
cmake --build build --parallel

# run
./build/gobot
```

_NOTE: clangd is set up to avoid include errors. However, for this take effect, you need to compile once first._

## Tests

Tests relies on [doctest](https://github.com/doctest/doctest), which is vendored in the tests folder.

Run tests with:

```sh
# with just
just tests

# without it
cmake -B build -DCMAKE_BUILD_TYPE='Debug'
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Other Documents

- [Architecture](./docs/ARCHITECTURE.md) - Specification about the Architecture
- [Protocol](./docs/PROTOCOL.md) - Specification about the Protocol between the (physical) Board and the Brain (this repo :) )
