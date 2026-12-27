# 32-bit DOS

The library builds for 32-bit DOS with clang-retro's `i386-pc-msdos`
target and the `i386-msdos` sysroot of clang-retro/dos-sdk. A program is
one flat LE executable. The DOS/32A extender is its stub, so the program
needs no other file.

## Build the library

```sh
make static TARGET=i386-pc-msdos BIN=path/to/clang-retro/bin
make check TARGET=i386-pc-msdos BIN=path/to/clang-retro/bin
```

The `i486-pc-msdos`, `i586-pc-msdos` and `i686-pc-msdos` targets also
work. The libraries are in `build/i386-pc-msdos`: `libmfc.a`,
`libmfcu.a`, `libwinport.a`, `libscrnsave.a` and `libglaux.a`.

## Build a program

```sh
clang++ --target=i386-pc-msdos -O2 -D_GNU_SOURCE \
  -isystem port/compat/dos -Iinclude -Iport/include -Iport/softgl/include \
  app.cpp build/i386-pc-msdos/libmfc.a build/i386-pc-msdos/libwinport.a \
  -lsocket -o app.exe
```

Use `-isystem port/compat/dos`. It has the POSIX headers that the DOS C
library does not have.

Link with `-lsocket`. The socket library of the sysroot gives the BSD
sockets, `poll`, `select` and the name lookup to the Winsock functions,
`CAsyncSocket`, `CSocket` and WinINet.

## Network

The socket library uses lwIP and a DOS packet driver. Load the packet
driver of the network card before the program, for example
`NE2000 0x60 10 0x300`. The library gets an address with DHCP, or reads
it from `WATTCP.CFG`. Without a packet driver, only the loopback
interface (`127.0.0.1`) works. Refer to the networking documents of
clang-retro/dos-sdk (`docs/net/`) for the configuration.

## What the port does

The port uses the portable layer (`PORTABLE=1`), as on Linux. These parts
are special to DOS:

- **The screen.** `port/src/backend_dos.cpp` shows the windows on a VESA
  2.0 screen with a linear frame buffer. It selects the mode with the
  most colors (15, 16, 24 or 32 bits) for the size in `WINPORT_SCREEN`.
  The default size is 640x480. Without VESA 2.0, it uses VGA mode 13h
  (320x200, 256 colors). At exit, it sets the text mode again.
- **2D acceleration.** When the card has a 2D engine that the port
  knows, the engine moves and fills pixels in video memory. Refer to
  [2D acceleration](#2d-acceleration).
- **The mouse and the keyboard.** The mouse uses the mouse driver
  (INT 33h). The keyboard uses the BIOS (INT 16h). DOS gives no key-up
  event, so a key-up comes immediately after each key-down.
- **Files.** `open` and `fopen` use the binary mode by default, as on
  Unix. Temporary files go to `TMP` or `TEMP`, else to the current folder.
- **Fonts.** The port looks for TrueType fonts in the `FONTS` folder
  next to the program, then in `%WINDIR%\FONTS` and `C:\WINDOWS\FONTS`.
  Without a font, it uses the bitmap font that is built in. That font has
  no outlines, so `wglUseFontOutlines` and `GetGlyphOutline` fail.
  `WINPORT_FONTS` replaces the list. Use `;` between the folders.
- **Threads.** The threads are cooperative (see the dos-sdk
  documentation). The message loop gives time to the other threads.
- **OpenGL.** The generic implementation (`port/softgl`) draws. A 3D
  card can draw one context. Refer to [OpenGL on a 3D card](#opengl-on-a-3d-card).

`port/src/compat_dos.cpp` has the POSIX functions that DOS does not have.
`pread`, `pwrite`, `mmap` over the heap, shared memory over files in the
temporary folder, `poll` on files, `uname` and `ftime` work. Sockets, the
dynamic loader and `posix_spawn` fail with the usual error.

## The settings

| Variable | Use |
| --- | --- |
| `WINPORT_SCREEN` | The screen size, `WxH` or `WxHxBPP`. Example: `800x600` or `1024x768x16`. |
| `WINPORT_FONTS` | The font folders, divided by `;`. `builtin` uses only the built-in font. |
| `WINPORT_2D` | The 2D engine: `s3`, `virge`, `matrox`, `mach64`, `rage128`, `radeon` or `banshee`. `off` uses no engine. The default finds the engine. |
| `WINPORT_3D` | The driver of the 3D card: `voodoo`, `virge`, `matrox`, `ati`, `rage128`, `powervr`, `sis`, `permedia2`, `savage` or `tnt`. `off` uses no card. The default finds the card. |
| `WINPORT_DEBUG` | When set, the port writes messages to the error output, for example the 3D card that it found. |
| `TMP`, `TEMP` | The folder for temporary files. |

## 2D acceleration

On Windows and on 16-bit Windows, MFC uses the GDI of Windows, and the
display driver of the card accelerates it. On the other platforms, the
portable layer draws all windows with the processor, into memory. On
Linux, macOS, Haiku and the classic Mac OS, the window system of the
platform then shows and moves the windows. On DOS, the backend is also the window manager: it composes
the screen from the windows in memory and writes the changes to the
VESA frame buffer. These writes go across the bus, and they are slow.
A 2D engine on the card can do some of this work in video memory:

- **A window that moves.** The engine copies the window from its old
  place on the screen to the new place. The processor writes only the
  areas that the window does not cover now.
- **A window that scrolls.** `ScrollWindow`, `ScrollWindowEx` and
  `ScrollDC` move the pixels on the screen with the engine. The
  processor writes only the new area.
- **An area of one color.** When rows of the area that changed all
  have one color, the engine fills them. Examples are the desktop and
  the background of a window.

The engine moves the pixels of a window only when the window is at the
front, is opaque and has no region. In other conditions, and on a card
that the port does not know, the processor writes all the pixels as
before.

These are the engines:

| `WINPORT_2D` | Cards | Pixels |
| --- | --- | --- |
| `s3` | S3 Trio32, Trio64, Trio64V+, Trio64V2, Vision 864, 868, 964 and 968 | 15, 16 and 32 bits |
| `virge` | S3 ViRGE, ViRGE/VX, DX, GX, GX2 and MX, and the Trio3D | 15 and 16 bits |
| `matrox` | Matrox Millennium, Millennium II, Mystique, G100, G200, G400 and G550 | 15, 16 and 32 bits |
| `mach64` | ATI mach64 CT, VT and GT, 3D Rage, Rage II, Rage Pro, Rage XL and Rage Mobility | 15, 16 and 32 bits |
| `rage128` | ATI Rage 128 and Rage 128 Pro | 15, 16 and 32 bits |
| `radeon` | ATI Radeon of the R100 and R200 families | 15, 16 and 32 bits |
| `banshee` | 3dfx Voodoo Banshee, Voodoo3, Voodoo4 and Voodoo5 | 15, 16 and 32 bits |

The port finds a PCI card from its IDs and from the address of its
frame buffer, and an S3 Trio or Vision from the registers of the chip.
The register facts come from the softgl drivers for the same cards and
from the open X.Org drivers. The code is in `port/src/dos_accel.cpp`.

When the port starts an engine, the engine does a test: it fills and
copies a small area at the top left of the screen, in the four
directions. Then the port reads the area back. If a pixel is not
correct, or if the engine does not stop in one second, the port does
not use the engine. If the engine stops later, the port stops using it
and writes all the screen again. `WINPORT_DEBUG` writes the name of the
engine to the error output.

Only the S3 Trio64 engine is tested, in DOSBox. The other engines are
not tested. If an engine causes a problem, set `WINPORT_2D=off`.

## OpenGL on a 3D card

The Glide back end of softgl and its drivers for DOS can draw OpenGL on a
3D card. The drivers are in the library. They do not need a Glide
library or a vendor driver. The cards are the 3dfx Voodoo Graphics,
Voodoo2, Banshee and Voodoo3, the S3 ViRGE and Savage4, the Matrox
Mystique, Millennium II and G100 to G550, the ATI Rage and Rage 128, the
PowerVR PCX2, the SiS 530 and 620, the 3Dlabs Permedia 2 and the NVIDIA
RIVA TNT. Refer to `port/softgl/docs/glide.md` for each driver.

The card draws a context when all of these are true:

- The context draws into a window, not into a bitmap.
- The pixel format is double buffered, or the driver of the card can
  draw into the front buffer. Only the 3dfx Voodoo driver can do this
  now.
- The top-level window of the context's window fills the screen. This
  is the window of a screen saver. The context's window can be smaller,
  and it can move (the "floater" of a screen saver).
- No other context has the card.
- The screen size is a Glide resolution (for example 640 x 480 or
  800 x 600).

The first `SwapBuffers` of such a context opens the screen of the card.
Then the card shows the screen, and the backend writes nothing to the
VESA frame buffer. The card clears the screen out of the window to
black after each frame. `glGetString(GL_RENDERER)` then gives
`clang-retro Glide`. When the context is destroyed, gets a new size, or
its window stops filling the screen, the context draws in software
again. The backend then sets its VESA mode again and shows the windows.

softgl still does the transform and lighting. The card does the
rasterization, the textures, the Z buffer, blending and fog. Some GL
states are not on the card. softgl then draws those primitives and
copies the buffers between the card and memory, which is slow.

A single-buffered context draws into the front buffer of the card, so
each primitive is on the screen when the card draws it. `glFlush` and
`glFinish` send the primitives to the card. They do not copy the
buffer. The card clears the screen out of the window to black when the
context opens and when the window moves. The Pipes screen saver is
single buffered.

The Maze screen saver in its "Full Screen" mode draws a small picture
into a bitmap and stretches it to the screen. With a 3D card, the
double-buffered pixel format has `PFD_GENERIC_ACCELERATED`. Then Maze
draws into a window of the size of the screen, and the card draws it.
`tools/build-sdk-samples.py` adds this to Maze (refer to
[sdk-samples.md](sdk-samples.md)).

## Limits

- An FPU is necessary.
- 16 MB of memory is the minimum for an OpenGL program. 8 MB is not
  sufficient for the screen savers.
- There is no clipboard of other programs, no printer and no sound.
- The network needs a packet driver (refer to [Network](#network)).
- A screen saver with no arguments starts as with `/s`.
- The tests ran in DOSBox and DOSBox-X only. A test on a real machine is
  necessary. DOSBox-X emulates the Voodoo Graphics card. The other
  drivers were tested in 86Box with softgl's own tests.

## Tests

`make check TARGET=i386-pc-msdos` runs `tests/run-dos-tests.sh`. The
script builds `core`, `memtest`, `sstest`, `gltest`, `cardtest`,
`accel2dtest`, `socktest`, `inettest` and `atlnettest` and runs each in
DOSBox. The socket tests use the loopback interface. `cardtest` draws in a moving child window of a
window that fills the screen, first with a double-buffered context and
then with a single-buffered context. With `DOSBOX=dosbox-x`, the script turns on
the emulated Voodoo Graphics card, and `cardtest` must draw on it. A test passes when its output has its `PASS` or `ALL PASSED` line. Without
DOSBox, the script only builds the tests. `DOSBOX` names DOSBox, and
`DOS_TESTS` selects the tests. `WINPORT_SCREEN` and `WINPORT_2D` go to
the tests in DOSBox.

`accel2dtest` moves, scrolls and fills a window. After each step, the
frame buffer must show the screen that the backend composed in memory.
DOSBox emulates an S3 Trio64, so the test must use its 2D engine when
`WINPORT_SCREEN` is not set.
