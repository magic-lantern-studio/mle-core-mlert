# mle-core-mlert
Magic Lantern Core Runtime Engine Library

The Runtime Engine is the module used in a Magic Lantern title for scheduling an Actor's behavior and processing events.

# Build Status
Actions CI for Ubuntu 24.04 LTS 64bit: 
<a href="https://github.com/magic-lantern-studio/mle-core-mlert/actions/workflows/continuous-integration-ubuntu-24.04.yml">
  <img src="https://github.com/magic-lantern-studio/mle-core-mlert/actions/workflows/continuous-integration-ubuntu-24.04.yml/badge.svg" alt="Ubuntu 24.04 build">
</a>

Actions CI for Visual Studio 2022: 
<a href="https://github.com/magic-lantern-studio/mle-core-mlert/actions/workflows/continuous-integration-windows-msvc17.yml">
  <img src="https://github.com/magic-lantern-studio/mle-core-mlert/actions/workflows/continuous-integration-windows-msvc17.yml/badge.svg" alt="Windows build">
</a>

# Unit Tests
Actions Unit Tests for Ubuntu 24.04 LTS 64bit: 
<a href="https://github.com/magic-lantern-studio/mle-core-mlert/actions/workflows/unit-tests-ubuntu-24.04.yml">
  <img src="https://github.com/magic-lantern-studio/mle-core-mlert/actions/workflows/unit-tests-ubuntu-24.04.yml/badge.svg" alt="Ubuntu 24.04 unit tests">
</a>

# Documentation
Documentation on the Magic Lantern Runtime Engine library can be found at:

  * [mle-core-mlert API reference](https://magic-lantern-studio.github.io/mle-core-mlert/) (the public headers of the runtime, rehearsal and inventor libraries, also as Unix manual pages)
  * [mle-core-mlert wiki](https://github.com/magic-lantern-studio/mle-core-mlert/wiki)
  * [mle-documentation project wiki](https://github.com/magic-lantern-studio/mle-documentation/wiki)

## Building the API reference locally

With Doxygen installed, run the following from the repository root:

```sh
cmake -S mlert/linux -B build
cmake --build build --target docs
```

The public API differs between flavors. To build just one reference, use
`docs-runtime`, `docs-rehearsal` or `docs-inventor` in place of `docs`.
For example, open `build/docs/runtime/html/index.html` or run
`man -M "$PWD/build/docs/runtime/man" 3 MleScheduler` for the runtime flavor.
Doxygen writes its diagnostics to `build/docs/<flavor>/warnings.log`.

These targets read the headers directly. They do not build the libraries or
require an installed Magic Lantern SDK. The default build skips the reference.
