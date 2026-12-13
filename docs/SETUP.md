<!-- How every teammate installs the toolchain on Windows (MSYS2 UCRT64 + Qt 6). -->
# Setup (Windows, MSYS2 UCRT64)

1. Install MSYS2, then open the **MSYS2 UCRT64** terminal (not MSYS or MINGW64).
2. Update: `pacman -Syu` (reopen the terminal if asked, run it again).
3. Install tools:
```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc \
  mingw-w64-ucrt-x86_64-qt6-base \
  mingw-w64-ucrt-x86_64-qt6-tools \
  mingw-w64-ucrt-x86_64-cmake \
  mingw-w64-ucrt-x86_64-ninja \
  mingw-w64-ucrt-x86_64-gdb \
  git
```
4. Check: `cmake --version` must print a version. Check Qt: `qmake6 --version`.
5. Build (from the repo folder):
```bash
cmake -S . -B build -G Ninja
cmake --build build
./build/src/gui/RouterSimulator.exe
```

Tips:
- Always build from the UCRT64 terminal, not the VS Code "Run" button.
- To run the exe from Explorer, add `<msys2>\ucrt64\bin` to your Windows PATH.
- Everyone should use the same Qt version. Write it here: **Qt ____**
