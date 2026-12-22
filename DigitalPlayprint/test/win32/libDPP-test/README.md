# Windows 11 unit tests

Google Test unit tests for the Digital Playprint libraries and mastering tools
on 64-bit Windows. The tests are the ones in
`DigitalPlayprint/test/linux/libDPP-test`, so a change there affects both
platforms.

They need Visual Studio 2022 or later with C++, CMake 3.22 or later, Git,
Python 3 and an internet connection, because CMake downloads Google Test.

First build and install the libraries and tools into `MLE_ROOT`, which needs
`mle-core-util`, `mle-core-math` and `mle-core-dwp` installed there. Set
`PYTHON_HOME` to the Python installation, then build these solutions in order,
each in the configuration to test:

* `DigitalPlayprint/lib/win32/build/msvc17/DppAccess.sln`
* `DigitalPlayprint/runtime/win32/build/msvc17/DppRuntime.sln`
* `DigitalPlayprint/master/win32/build/msvc17/DPPMaster.sln`

Then, from the root of the repository:

```
cmake -S DigitalPlayprint/test/win32/libDPP-test -B build/libDPP-test -A x64
cmake --build build/libDPP-test --config Debug
ctest --test-dir build/libDPP-test -C Debug --output-on-failure
```

Use `Release` in place of `Debug` to test the Release libraries.

* The build folder must be on the same drive as the sources. `libdwp` does not
  open a path such as `C:\dir\file.dwp`, so the tests give it paths without the
  drive letter.
* Some tests are skipped: those that need `make`, Ant, `javac` or a directory
  that cannot be written.
* Windows has no `fork()`. Code that a test expects may crash or hang runs in a
  second copy of the test program (see `compat/testSupportWin32.cxx`).

The GitHub Action *Unit Tests (Windows 11)* runs these tests after the Windows
build of `master` has completed.
