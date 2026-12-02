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
  -o app.exe
```

Use `-isystem port/compat/dos`. It has the POSIX headers that the DOS C
library does not have.

## What the port does

The port uses the portable layer (`PORTABLE=1`), as on Linux. These parts
are special to DOS:

- **The screen.** `port/src/backend_dos.cpp` shows the windows on a VESA
  2.0 screen with a linear frame buffer. It selects the mode with the
  most colors (15, 16, 24 or 32 bits) for the size in `WINPORT_SCREEN`.
  The default size is 640x480. Without VESA 2.0, it uses VGA mode 13h
  (320x200, 256 colors). At exit, it sets the text mode again.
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
| `WINPORT_3D` | The driver of the 3D card: `voodoo`, `virge`, `matrox`, `ati`, `rage128`, `powervr`, `sis`, `permedia2`, `savage` or `tnt`. `off` uses no card. The default finds the card. |
| `WINPORT_DEBUG` | When set, the port writes messages to the error output, for example the 3D card that it found. |
| `TMP`, `TEMP` | The folder for temporary files. |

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

The Maze screen saver in its "Full Screen" mode draws into a bitmap and
stretches the bitmap to the screen. Thus it draws in software. To draw
Maze on the card, clear "Full Screen" in its settings (`ssmaze /c`), or
put `TurboMode=0` in the section `[Screen Saver.3DMaze]` of
`control.ini`. The settings are in the folder `libmfc` of the folder
that `XDG_CONFIG_HOME` gives. For example, `set XDG_CONFIG_HOME=C:\CFG`
keeps them in `C:\CFG\LIBMFC\CONTROL.INI`.

## Limits

- An FPU is necessary.
- 16 MB of memory is the minimum for an OpenGL program. 8 MB is not
  sufficient for the screen savers.
- There is no network, no clipboard of other programs, no printer and no
  sound.
- A screen saver with no arguments starts as with `/s`.
- The tests ran in DOSBox and DOSBox-X only. A test on a real machine is
  necessary. DOSBox-X emulates the Voodoo Graphics card. The other
  drivers were tested in 86Box with softgl's own tests.

## Tests

`make check TARGET=i386-pc-msdos` runs `tests/run-dos-tests.sh`. The
script builds `core`, `memtest`, `sstest`, `gltest` and `cardtest` and
runs each in DOSBox. `cardtest` draws in a moving child window of a
window that fills the screen, first with a double-buffered context and
then with a single-buffered context. With `DOSBOX=dosbox-x`, the script turns on
the emulated Voodoo Graphics card, and `cardtest` must draw on it. A test passes when its output has its `PASS` line. Without
DOSBox, the script only builds the tests. `DOSBOX` names DOSBox, and
`DOS_TESTS` selects the tests.
