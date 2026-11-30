# Architecture

We currently have 3 main folders:

- ai: the AI Algorithms that will play the game
- board: in-memory representation of the board
- engine: game logic
- protocol: hardware/serial logic for communicating with the (physical) Board

We have a [justfile](../justfile) in the repo. A _justfile_ is just a more modern version of Makefile. You are not forced to use it, but if you want to, check [their installation page](https://just.systems/man/en/packages.html).

We use CMake for a cleaner compilation.
