# libmlert unit tests for Windows 11

This builds the tests in
[`../../linux/libMLERT-test`](../../linux/libMLERT-test) with Visual Studio
2022 (or later) for x64. The test sources are shared with Linux; what Windows
needs in addition is in `compat`.

## Flavors

| `MLERT_FLAVOR` | Library tested | Built by |
|----------------|----------------|----------|
| `runtime` (default) | `lib64\runtime\cdecl\mlert[d].lib` | `mlert_win32` |
| `rehearsal` | `lib64\tools\mlert[d].lib` (static) | `mlert_tools` |

Windows has no inventor flavor.

The rehearsal DLL (`mlert_rehearsal`) has the same sources as `mlert_tools`, but
its own build settings. The tests above are not run against it. The one test of
it, `rehearsal-dll-plugin` in `dll`, is part of the `rehearsal` flavor: a plugin
DLL registers an actor class through `mlert.dll`, and the program finds it. It is
run in the configurations whose DLL is in `MLE_ROOT\lib64\rehearsal`. A Debug
DLL needs the Debug DLL flavors of mlutil (`DebugDSO`) and DWP (`DSO Debug`).

## Building and running

You need `MLE_ROOT` to hold `mle-core-util`, `mle-core-math`, `mle-core-dwp`,
`mle-core-dpp` and the `mlert` libraries of the same configuration (Debug or
Release). Build the libraries with `mlert\win32\build\msvc17\mlert.sln`. CMake
downloads Google Test.

```powershell
cmake -S mlert/test/win32/libMLERT-test -B build/libMLERT-test -A x64 -DMLERT_FLAVOR=runtime
cmake --build build/libMLERT-test --config Release --parallel
ctest --test-dir build/libMLERT-test -C Release --parallel 8 --output-on-failure
```

`-DMLE_ROOT=<folder>` overrides the environment variable. Use one build folder
for each flavor.

The DLLs of an installed Magic Lantern (`C:\MagicLantern\bin64`) are not used by
the tests. If it is on `PATH`, you can remove it for the test run.

`.github/workflows/unit-tests-windows-11.yml` runs both flavors, in Debug and in
Release, after the Windows build on `master` succeeds.

## Differences from Linux

- **Tests that expect a crash or a hang.** Windows has no `fork`. `runInChild`
  starts the program again for each call and replays the test up to that call
  (`compat/testSupportWin32.cxx`). A child that fails is reported with the signal
  numbers that Linux would give.
- **Memory use** is measured with the debug C runtime in Debug, and by walking
  the heap in Release.
- **Keyboard.** The keys are Windows virtual key codes, and no window has the
  focus, so the keyboard is never active.
- **3dAnim magic number.** The magic number field is a `long`, which is 4 bytes
  on Windows, so only the first 4 characters are checked.
- **Damaged playprints.** In Release, a changed index byte makes the loader read
  outside a table, and whether that crashes depends on the compiler. Three more
  bytes are known to on Windows (`109=127`, `171=127`, `203=127`), and any value
  of a byte with a known crash is allowed to crash.
- The `mlLoadDSO` tests load DLLs. `DsoActor` uses the `MleActor` symbols that
  the test program exports; `CMakeLists.txt` lists them, so a new use of the
  class in `DsoActor` may need a new entry.
- `fuzz-replay` runs the seed files through the loaders (and `fuzz-mutate`
  random changes of them, rehearsal only). libFuzzer is not used.
