# Samples of the Win32 SDK

`tools/build-sdk-samples.py` builds samples of a Win32 SDK over the
portable layer. The samples are C and C++ programs for Windows NT and
Windows 95. They build without changes to their files.

The SDK is not part of this project. Use the samples of your own copy of
the SDK.

To build fat programs for the classic Mac OS, Mac OS X or macOS, see
[fat-samples.md](fat-samples.md).

## The samples

| Name | Sample | Program |
| --- | --- | --- |
| `multipad` | MULTIPAD, an MDI text editor like Notepad | `multipad` |
| `3dfo` | The OpenGL screen saver 3D Flying Objects | `ss3dfo.scr` |
| `flwbox` | The OpenGL screen saver Flower Box | `ssflwbox.scr` |
| `maze` | The OpenGL screen saver Maze | `ssmaze.scr` |
| `pipes` | The OpenGL screen saver Pipes | `sspipes.scr` |
| `text3d` | The OpenGL screen saver 3D Text | `sstext3d.scr` |

The screen savers use the code of the `SCRSAVE/COMMON` folder of the SDK.
That code has its own `WinMain` and does not use `libscrnsave.a`.

## Build the samples

1. Build the library for the target (`make ... static`).
2. Set the compiler and the flags in the environment:

   | Variable | Value |
   | --- | --- |
   | `CC`, `CXX` | The C and C++ compilers. The default is `clang` and `clang++` in `BIN`, or on `PATH`. |
   | `CFLAGS` | The flags for C and C++: the target, the SDK of the system and the optimization. |
   | `CXXFLAGS` | More flags for C++: the headers of the C++ library. |
   | `LDFLAGS` | The flags for the link: the target, the linker and the C++ library. |
   | `EXE_LDFLAGS` | More flags for the link of a program. The script does not use them for a `.saver` bundle. |
   | `MFC_OUT` | The directory with `libwinport.a` and `libglaux.a`. |
   | `SYSLIBS` | The system libraries. The default is `-framework Cocoa -framework OpenGL -framework GLUT` for Mac OS X, and `-ldl -lpthread -lm` for the other systems. |
   | `MACSDK` | clang-retro/mac-sdk, for the classic Mac OS. Its `tools/macapp.py` links the programs. The default is `../mac-sdk`. |
   | `HOST_CXX` | A C++ compiler for the host. `res2cpp.py` uses it to read the macros of the layer. The default is `CXX`. |

3. Run the script:

   ```sh
   python3 tools/build-sdk-samples.py --sdk path/to/SDK --out out
   ```

   `--sdk` is the SDK or its `SAMPLES` folder. `--only pipes,maze`
   builds only these samples.

The programs go into `out/bin`. The log of the commands goes into
`out/build.log`.

For Mac OS X 10.4 on PowerPC, see [macosx-10.4.md](macosx-10.4.md) for
the values of the variables.

## Linux and the classic Mac OS on 68k

On Linux and on the 68k Mac, the screen savers draw with the generic
implementation of OpenGL, a software renderer in `libwinport.a`. See
[software-opengl.md](software-opengl.md). The script adds the headers
of the renderer (`port/softgl/include`) itself.

For Linux:

```sh
make static TARGET=x86_64-linux-gnu STDLIB= AR=ar
CFLAGS="--target=x86_64-linux-gnu" MFC_OUT=build/x86_64-linux-gnu \
  python3 tools/build-sdk-samples.py --sdk path/to/SDK --out out
```

For the classic Mac OS on 68k (`MS` is the folder of mac-sdk):

```sh
make static TARGET=m68k-apple-macos BIN=path/to/llvm/bin MACSDK=$MS
L=$MS/lib
export BIN=path/to/llvm/bin MACSDK=$MS MFC_OUT=build/m68k-apple-macos HOST_CXX=clang++
export CFLAGS="--target=m68k-apple-macos -Os -mcmodel=large -femulated-tls \
  -ffunction-sections -fdata-sections -D_GNU_SOURCE -isystem $PWD/port/compat/macos \
  -isystem $L/include -isystem $MS/include"
export CXXFLAGS="-nostdinc++ -isystem $L/include/c++/15.2.0/m68k-apple-macos \
  -isystem $L/include/c++/15.2.0 -fexceptions -frtti"
python3 tools/build-sdk-samples.py --sdk path/to/SDK --out out --only 3dfo,flwbox,maze,pipes,text3d
```

The programs are applications in MacBinary (`out/bin/*.scr.bin`). Use
`-isystem`, not `-I`, for the headers of mac-sdk. Then the GL headers
of the renderer come before the GL headers of mac-sdk, which are for
Apple OpenGL on PowerPC.

## 32-bit DOS

On 32-bit DOS, the screen savers draw with the generic implementation of
OpenGL. 3D Flying Objects, Flower Box and 3D Text draw on a 3D card when
the computer has one (a 3dfx Voodoo, an S3 ViRGE, a Matrox card and
others). Pipes draws on a 3dfx Voodoo card. Maze draws on all of these
cards, also in its "Full Screen" mode. Each program is one `.exe` with
the DOS/32A extender in it. See
[dos.md](dos.md#opengl-on-a-3d-card).

```sh
make static TARGET=i386-pc-msdos BIN=path/to/clang-retro/bin
export BIN=path/to/clang-retro/bin MFC_OUT=build/i386-pc-msdos HOST_CXX=clang++
export CFLAGS="--target=i386-pc-msdos -O2 -ffunction-sections -fdata-sections \
  -D_GNU_SOURCE -isystem $PWD/port/compat/dos"
export LDFLAGS="--target=i386-pc-msdos"
python3 tools/build-sdk-samples.py --sdk path/to/SDK --out out --only 3dfo,flwbox,maze,pipes,text3d
```

The programs are `out/bin/*.exe`. A screen saver with no arguments
starts as with `/s`. The 3D text saver needs a TrueType font in a
`FONTS` folder next to the program.

## Universal programs for current macOS

A universal program for macOS 11 and later has an Intel (x86_64) part and
an Apple silicon (arm64) part. The macOS SDK has the C++ library, so you
do not need one of your own. Clang and `ld64.lld` can do the build on
Linux too.

1. Build the library two times, once for each processor:

   ```sh
   for a in x86_64 arm64; do
     make static TARGET=$a-apple-macos11 STDLIB= AR=llvm-ar \
       CXXFLAGS="-O2 -isysroot path/to/MacOSX11.sdk"
   done
   ```

2. Build the samples two times, with these variables (`A` is `x86_64`,
   then `arm64`):

   ```sh
   export CFLAGS="--target=$A-apple-macos11 -isysroot path/to/MacOSX11.sdk -O2"
   export CXXFLAGS="-std=c++17"
   export LDFLAGS="--target=$A-apple-macos11 -isysroot path/to/MacOSX11.sdk -fuse-ld=lld"
   export MFC_OUT=build/$A-apple-macos11
   python3 tools/build-sdk-samples.py --sdk path/to/SDK --out out-$A
   ```

3. Join the two parts of each program with `lipo`:

   ```sh
   lipo -create out-x86_64/bin/ssmaze.scr out-arm64/bin/ssmaze.scr -output ssmaze.scr
   ```

On a Mac, you can leave out `-fuse-ld=lld` and the `-isysroot` flags.
The linker signs the arm64 part with an ad-hoc signature, which Apple
silicon needs.

## What the script changes

The script copies the files of a sample into `out/src`. It changes the
copies, not the files of the SDK. Where the layer or a compiler flag can
give a sample what it expects, the script does not change its code. It
changes the code only where clang has no flag for an old idiom:

- It makes the file names lower case, and the `#include` paths use `/`.
- It adds the commas that old resource scripts do not have after a
  string. `llvm-rc` needs them.
- It changes the cast-as-lvalue idiom `*((TYPE *)p)++` to standard C.
- It gives the type `int` to the old declarations `static name;` in C++.
- For a 64-bit target only, it gives the type `LRESULT` to window
  procedures that the samples declare as `LONG`. On a 32-bit target the
  layer makes `LRESULT` the same type as `LONG`, as on Win32.
- When the compiler finds a variable that is not declared, it moves the
  declaration of a `for` variable out of its loop. The old C++ compilers
  kept such a variable after the loop.
- For a big-endian target, it writes the numbers of the texture files
  (`.bmp` and `.a8`) of the screen savers in the order of the processor.
  The savers keep these files as resources of their own types (100 and
  101), and the layer does not change such resources. The code of the
  savers reads the numbers of these files in the order of the processor.
- It declares a structure before a prototype that names it first
  (`maze.h`).
- In the "Full Screen" mode of Maze (`glmaze.c`), Maze stretches a
  small picture from a bitmap to the screen. When the double-buffered
  pixel format is accelerated (not `PFD_GENERIC_FORMAT`, or
  `PFD_GENERIC_ACCELERATED`), Maze now draws into a window of the size
  of the screen. The list of these changes is `PATCHES` in the script.

The script compiles C with `-std=gnu89` and `-fcommon`, and with
`NO_STRICT`, as the compilers of the time did. It makes the release build
(`NDEBUG`). `rand` gives numbers up to `0x7FFF`, as in the C library of
Visual C++: the samples compute `RAND_MAX + 1` in an `int`.

The layer and the flags give the samples what the headers and compilers
of their time gave:

| What | How |
| --- | --- |
| `HIMC` is a `DWORD` | `imm.h` declares it so when `WINVER` is less than `0x040A`. The script sets `WINVER` to `0x0400`. |
| `index` and `rindex` are not functions | `string.h` and `strings.h` of the layer hide them. C compiles with `-fno-builtin-index -fno-builtin-rindex`. |
| A `main` that returns `void` | The screen savers compile with `-Dmain=ss_old_main`. The layer has the `main` of the program. |

The resource compiler reads the headers of a sample. The script gives it
copies of the headers that keep only the preprocessor lines, as the
resource compiler of Windows does.

## Run the programs

Run a screen saver with `/s`. Run it without an argument to see the
configuration dialog.
