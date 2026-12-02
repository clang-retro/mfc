# clang-retro MFC

[![built with clang-retro](https://clang-retro.github.io/assets/brand/badges/built-with.svg)](https://clang-retro.github.io/)
[![target: Win32](https://clang-retro.github.io/assets/brand/badges/win32.svg)](https://clang-retro.github.io/mfc/)
[![target: Win16](https://clang-retro.github.io/assets/brand/badges/win16.svg)](https://clang-retro.github.io/mfc/)
[![target: Mac OS](https://clang-retro.github.io/assets/brand/badges/macos.svg)](https://clang-retro.github.io/mfc/)
[![target: Mac OS X](https://clang-retro.github.io/assets/brand/badges/macosx.svg)](https://clang-retro.github.io/mfc/)

clang-retro MFC is a new implementation of the Microsoft Foundation
Classes API. With it, you can build MFC programs with clang-retro, or
with other clang or MinGW-w64 toolchains, without Visual C++. A program
for MFC compiles with these headers and links with `libmfc.a` (ANSI) or
`libmfcu.a` (Unicode) without changes, as far as standard C++ permits.
We wrote it from the public MFC documentation and from the behavior of
programs. It does not use or copy source code from Microsoft.

## Quick start

```sh
make BIN=/path/to/llvm/bin SYSROOT=/path/to/sysroots/win2k-xp
clang++ --config=winxp.cfg -Ipath/to/mfc/include app.cpp app-res.o \
  -Lpath/to/build/i586-pc-windows5.1-gnu -mwindows -o app.exe
```

## Documentation

- [Building](docs/building.md): Windows, 16-bit Windows, 32-bit DOS,
  classic Mac OS, Mac OS X, Linux and macOS.
- [Testing](docs/testing.md)
- [What is there](docs/contents.md)
- [Differences from Visual C++ MFC](docs/differences.md)
- [Comparison with MFC 4.0 for the Macintosh](docs/mfc40-mac.md)
- [Plans and layout](docs/plans.md)
- [Documentation site](https://clang-retro.github.io/mfc/)

## License

clang-retro MFC is under the Apache License v2.0 with LLVM Exceptions,
the license of the LLVM Project. Refer to [LICENSE](LICENSE) and [docs/license.md](docs/license.md).
