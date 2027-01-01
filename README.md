# mfc

[![built with clang-retro](https://clang-retro.github.io/assets/brand/badges/built-with.svg)](https://clang-retro.github.io/)
[![target: Win32](https://clang-retro.github.io/assets/brand/badges/win32.svg)](https://clang-retro.github.io/mfc/)
[![target: Win16](https://clang-retro.github.io/assets/brand/badges/win16.svg)](https://clang-retro.github.io/mfc/)
[![target: Mac OS](https://clang-retro.github.io/assets/brand/badges/macos.svg)](https://clang-retro.github.io/mfc/)
[![target: Mac OS X](https://clang-retro.github.io/assets/brand/badges/macosx.svg)](https://clang-retro.github.io/mfc/)

clang-retro MFC is a new implementation of the Microsoft Foundation
Classes API. With it, you can build MFC programs with clang or
MinGW-w64, without Visual C++. MFC programs compile and link without
changes, as far as standard C++ permits. The programs operate on
Windows, 16-bit Windows, 32-bit DOS, classic Mac OS, Mac OS X, macOS,
Linux, Haiku and web browsers. We wrote it from the public MFC documentation and from
the behavior of programs. It does not use or copy source code from
Microsoft.

## Get started

- [Build the library and your program](docs/building.md)

## Documentation

- [Testing](docs/testing.md)
- [What is there](docs/contents.md)
- [Differences from Visual C++ MFC](docs/differences.md)
- [Byte order on PowerPC and 68k](docs/byte-order.md)
- [Comparison with MFC 4.0 for the Macintosh](docs/mfc40-mac.md)
- [Plans and layout](docs/plans.md)
- [Documentation site](https://clang-retro.github.io/mfc/)

## License

clang-retro MFC is under the Apache License v2.0 with LLVM Exceptions,
the license of the LLVM Project. Refer to [LICENSE](LICENSE) and
[docs/license.md](docs/license.md).
