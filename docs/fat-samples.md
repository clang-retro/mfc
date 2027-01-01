# Fat samples

`tools/build-fat-samples.py` builds the samples as fat programs. A fat
program has the code of two processors. The system runs the code of its
processor.

| Set | Processors | Systems |
| --- | --- | --- |
| `classic` | 68k and PowerPC | System 7 to Mac OS 9 |
| `macosx` | PowerPC and Intel (i386) | PowerPC: Mac OS X 10.0 and later. Intel: Mac OS X 10.4 and later. |
| `macos` | Intel (x86_64) and Apple silicon (arm64) | macOS 11 and later |

Mac OS X 10.0 to 10.3 have no Intel version. Thus the Intel part of the
`macosx` set is a 10.4 build, and the PowerPC part is a 10.0 build.

## The samples

The script always builds the showcase sample (`samples/showcase`), an
MFC program. With `--sdk`, it also builds the samples of a Win32 SDK of
your own: MULTIPAD and the five OpenGL screen savers (see
[sdk-samples.md](sdk-samples.md)).

## Steps

For each processor of the set, the script does these steps:

1. It builds the libraries with `make static`.
2. It builds the showcase sample.
3. With `--sdk`, it builds the SDK samples with
   `tools/build-sdk-samples.py`.

Then it joins the two programs of each sample into one:

- For the classic Mac OS, `tools/link/fatlink.py` of mac-sdk joins them.
  The PowerPC code goes into the data fork. The 68k code stays in the
  `CODE` resources.
- For Mac OS X and macOS, `lipo` joins them. For a `.saver` bundle, the
  script copies the bundle of the first processor and joins the programs
  in `Contents/MacOS`.

## Use the script

```sh
python3 tools/build-fat-samples.py SET [--sdk DIR] [--only NAME,...] [--out DIR] [--no-libs] [-j N] [--dmg]
```

| Option | Use |
| --- | --- |
| `SET` | `classic`, `macosx` or `macos`. |
| `--sdk DIR` | The Win32 SDK, or its `SAMPLES` folder. |
| `--only` | Build only these SDK samples, for example `pipes,maze`. |
| `--out DIR` | The output directory. The default is `build/fat-SET`. |
| `--no-libs` | Do not run `make`. Use the libraries in `build/`. |
| `-j N` | The number of jobs for `make`. |
| `--dmg` | For `macosx` and `macos`, also put the programs in a disk image, `OUT/SET.dmg` (see below). |

The fat programs go into `OUT/fat`. For Mac OS X and macOS, each
program is an application bundle (for example `Showcase.app`), and each
OpenGL screen saver is also a `.saver` bundle. The programs of each processor go
into `OUT/CPU/bin`. The log of the commands goes into `OUT/build.log`.

## The environment

Set these variables. The packages of the clang-retro nightly
(`packaging/get-toolchain.sh` of clang-retro/toolchain) have all the sysroots.

| Variable | Set | Value |
| --- | --- | --- |
| `BIN` | all | The `bin` directory of clang-retro. On a Mac, for `macos`, you can leave it out. |
| `MACSDK` | `classic` | clang-retro/mac-sdk, or the `macos-classic` sysroot. |
| `MACOSX10_0` | `macosx` | The `macosx10.0` sysroot: `MacOSX10.0.sdk`, libc++ and `libc99.a`. |
| `MACOSX10_4` | `macosx` | The `macosx10.4` sysroot: `MacOSX10.4.sdk` and libc++. |
| `CCTOOLS` | `macosx` | The `bin` directory of Apple's ld64, ar and lipo (dos-sdk's `scripts/build-cctools-ppc.sh`). The default is `PATH`. |
| `MACOS_SDK` | `macos` | The macOS SDK for `-isysroot`. On Linux, use the clean-room sysroot of macosx-sdk (see below). On a Mac, you can leave it out. |
| `LIPO` | `macos` | `lipo`. The default is `lipo`, or `llvm-lipo`. |

## Examples

The classic Mac OS:

```sh
export BIN=path/to/clang-retro/bin MACSDK=path/to/clang-retro/macos-classic
python3 tools/build-fat-samples.py classic --sdk path/to/SDK
```

Mac OS X:

```sh
export BIN=path/to/clang-retro/bin CCTOOLS=path/to/cctools-ppc/bin
export MACOSX10_0=path/to/clang-retro/macosx10.0 MACOSX10_4=path/to/clang-retro/macosx10.4
python3 tools/build-fat-samples.py macosx --sdk path/to/SDK
```

macOS, on a Mac:

```sh
python3 tools/build-fat-samples.py macos --sdk path/to/SDK
```

## Mac OS X 10.0

The PowerPC part links as [macosx-10.4.md](macosx-10.4.md#mac-os-x-100-to-103)
tells. The script also does these steps:

- It links AppKit, Foundation, CoreFoundation and ApplicationServices
  by name, and `libGL` and `libGLU` of the OpenGL framework. In 10.0,
  the Cocoa and OpenGL frameworks do not give the symbols of the
  frameworks and libraries in them.
- It exports only `main`, `start`, `_mh_execute_header` and the data
  and common symbols of `crt1.o` (such as `environ` and
  `mach_init_routine`) from a program. libSystem looks up these symbols.
  If the common symbols are local, malloc stops with "Can't allocate
  region". The dyld of 10.0 has one
  namespace for all symbols. It stops a program that defines a symbol
  that a library also defines, for example `ShowWindow` (HIToolbox) or
  `glFinish` (libGL). The other symbols of the program are local.
- It links the compiler helpers of the sysroot
  (`lib/darwin/libclang_rt.ppc_osx.a`). clang links `-lcc_dynamic` for
  10.0 when its resource directory does not have these helpers. Thus
  the script makes an empty `libcc_dynamic.a` in
  `build/fat-support`.

## The macOS set on Linux

The `macos` set does not need Apple's SDK. macosx-sdk makes a
clean-room sysroot for macOS 11 and later (its `docs/macos11.md`):

```sh
cd macosx-sdk
./build-sysroot.sh 10.5
python3 tools/make-macos11.py sysroots/macosx10.5 sysroots/macos11
```

Then build the set with clang-18 and ld64.lld:

```sh
MACOS_SDK=/path/to/macosx-sdk/sysroots/macos11 BIN=/usr/lib/llvm-18/bin \
  LIPO=llvm-lipo-18 python3 tools/build-fat-samples.py macos
```

On arm64, ld64.lld signs each program ad hoc, as macOS requires.

## Disk images

With `--dmg`, the script puts the contents of `OUT/fat` into a disk
image with `tools/make-dmg.py`. This tool works on any system. It does
not need `hdiutil`, a kernel driver or root access.

- It writes an HFS+ volume with the files and folders. Programs keep
  mode 755.
- It puts the volume in a UDIF image, the `.dmg` format of Mac OS X.
- The image of the `macosx` set is not compressed (UDRO), because Mac OS X
  10.0 can not read zlib-compressed images. It also has the block table
  in a resource fork and the trailer values that 10.0 reads. The
  `hdiutil verify` and `hdiutil hfsanalyze` commands of Mac OS X 10.0
  accept it.
- The image of the `macos` set is compressed with zlib (UDZO). It has
  no resource fork, and its chunks of zeros are "zero fill" chunks.
  macOS 26 does not open a compressed image with a resource fork or
  with "ignore" chunks.

You can also use the tool alone:

```sh
python3 tools/make-dmg.py [--name NAME] [--raw] FOLDER OUT.dmg
```

## CI

The `Fat samples` workflow (`.github/workflows/fat-samples.yml`) builds
the showcase sample for the three sets. The programs are the artifacts
`fat-samples-classic`, `fat-samples-macosx` and `fat-samples-macos`. All
jobs run on Linux. CI
does not build the SDK samples, because the SDK is not part of this
project.
