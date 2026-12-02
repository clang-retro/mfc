// dos_accel.h - the 2D engines of video cards for the DOS backend: a
// copy from the screen to the screen, and a fill of a rectangle with one
// color, in video memory.
//
// The DOS backend (backend_dos.cpp) composes the screen in memory and
// writes it to the linear frame buffer of a VESA mode. A 2D engine does
// some of this work on the card: a window that moves, a window that
// scrolls, and an area of one color. The card does not need the
// processor or the bus for these operations.
//
// Find gives the engine of the card that shows the VESA mode, or NULL.
// Each engine does a self-test before Find gives it: it fills, copies
// and reads back a small area of the screen. An engine that fails the
// test is not used, and the backend writes all pixels with the
// processor, as before.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef _WINPORT_DOS_ACCEL_H
#define _WINPORT_DOS_ACCEL_H

#if defined(__MSDOS__) && defined(__i386__)

#include <stdint.h>

namespace winport {
namespace dos2d {

// The VESA mode that the engine draws in.
struct Screen {
  int width = 0, height = 0;
  int bpp = 0;             // 15, 16 or 32 (the engines do not use 8 or 24)
  int bytes = 0;           // bytes in each pixel: 2 or 4
  int pitch = 0;           // bytes from one row to the next
  uint32_t lfbPhys = 0;    // the physical address of the frame buffer
  unsigned char* fb = nullptr;  // the frame buffer, mapped
};

// A 2D engine. The coordinates are screen pixels. The operations go
// into the queue of the engine and return before the engine is done.
// Call Sync before the processor reads or writes the frame buffer.
struct Engine {
  virtual ~Engine() {}
  // Gives the name of the engine, for WINPORT_DEBUG.
  virtual const char* Name() = 0;
  // Sets the engine for the screen mode: the pitch, the pixel size and
  // the clip rectangle. Gives false when the engine cannot draw in the
  // mode.
  virtual bool Begin(const Screen& s) = 0;
  // Fills the rectangle (x, y, w, h) with the pixel value pixel (in the
  // format of the screen).
  virtual void Fill(int x, int y, int w, int h, uint32_t pixel) = 0;
  // Copies the rectangle (sx, sy, w, h) to (dx, dy). The two rectangles
  // can overlap.
  virtual void Copy(int sx, int sy, int dx, int dy, int w, int h) = 0;
  // Waits until the engine is idle. Gives false when the engine did not
  // become idle in about one second.
  virtual bool Sync() = 0;
};

// Gives the engine of the card that shows the screen s, after its
// self-test, or NULL. want is WINPORT_2D: NULL or empty finds the card,
// "off" gives NULL, and a name ("s3", "virge", "matrox", "mach64",
// "rage128", "radeon", "banshee") tries only that engine.
Engine* Find(const Screen& s, const char* want);

}  // namespace dos2d
}  // namespace winport

#endif
#endif
