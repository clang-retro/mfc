// dos_accel.cpp - the 2D engines of video cards for the DOS backend
// (see dos_accel.h).
//
// Each engine gives two operations: a fill of a rectangle with one
// color, and a copy of a rectangle from the screen to the screen. The
// copy and the fill write each pixel unchanged (the raster operation
// is "source" or "pattern"), so the format of a pixel is only its size:
// a 15-bit screen uses the 16-bit setting of an engine.
//
// The engines:
//
// - S3 Trio32, Trio64, Trio64V+, Trio64V2 and Vision 864, 868, 964 and
//   968: the 8514/A-compatible registers in I/O space. The chip is found
//   with the CRT controller (CR30, CR2D and CR2E). DOSBox emulates the
//   Trio64, where this engine is tested.
// - S3 ViRGE, ViRGE/VX, ViRGE/DX, ViRGE/GX, ViRGE/GX2 and Trio3D: the
//   BitBLT registers in the MMIO window, 16 MB after the frame buffer.
//   16-bit screens only, because the 2D engine has no 32-bit pixels.
// - Matrox Millennium, Millennium II, Mystique, G100, G200, G400 and
//   G550: DWGCTL with the BITBLT and the TRAP (fill) operations.
// - ATI mach64 (3D Rage, Rage II, Rage Pro, Rage XL, Rage Mobility, and
//   the mach64 CT, VT and GT): DST_Y_X and DST_HEIGHT_WIDTH.
// - ATI Rage 128 and Rage 128 Pro: DP_GUI_MASTER_CNTL.
// - ATI Radeon (R100 and R200 families): DP_GUI_MASTER_CNTL, with the
//   start of video memory from MC_FB_LOCATION.
// - 3dfx Voodoo Banshee, Voodoo3, Voodoo4 and Voodoo5: the 2D registers
//   at 1 MB in the register window.
//
// The register facts come from the softgl drivers of the same cards
// (port/softgl/backends/glide), and from the open X.Org drivers. Only
// the S3 Trio64 engine is tested, in DOSBox. The self-test of Find
// stops the use of an engine that does not draw correctly.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "dos_accel.h"

#if defined(__MSDOS__) && defined(__i386__)

#include <dos.h>
#include <stdlib.h>
#include <string.h>

#include "softgl_dos.h"

namespace winport {
namespace dos2d {

namespace {

// Counts about one second from its construction.
struct Timeout {
  uint32_t start = sgl_dos_ms();
  // Tells whether one second went by.
  bool Over() const { return sgl_dos_ms() - start > 1000; }
};

// An engine with its search for the card.
struct Card : Engine {
  // Finds the card that shows the screen s and maps its registers.
  // Gives false when there is no such card.
  virtual bool Probe(const Screen& s) = 0;
};

// Finds the PCI function in ids whose frame buffer (one of BARs 0 to 2)
// is the frame buffer of the screen, and turns on its memory space.
bool FindPci(const sgl_pci_id* ids, const Screen& s, sgl_pci_device* out) {
  for (int i = 0; sgl_pci_find(ids, i, out); i++) {
    for (int bar = 0; bar < 3; bar++) {
      if (sgl_pci_bar(out, bar) == s.lfbPhys) {
        sgl_pci_write16(out, 0x04, (uint16_t)(sgl_pci_read16(out, 0x04) | 0x0002));
        return true;
      }
    }
  }
  return false;
}

// A window of memory-mapped registers.
struct Mmio {
  volatile uint8_t* base = nullptr;
  // Writes the 32-bit register at the byte offset reg.
  void W(uint32_t reg, uint32_t v) { *(volatile uint32_t*)(base + reg) = v; }
  // Reads the 32-bit register at the byte offset reg.
  uint32_t R(uint32_t reg) { return *(volatile uint32_t*)(base + reg); }
  // Maps size bytes of registers at the physical address phys.
  bool Map(uint32_t phys, uint32_t size) {
    base = phys ? (volatile uint8_t*)sgl_map_physical(phys, size) : nullptr;
    return base != nullptr;
  }
  // Frees the mapping.
  ~Mmio() {
    if (base) sgl_unmap_physical(base);
  }
};

// Adjusts the start of a copy for the direction of the engine: when the
// destination is right of (or below) the source, the engine starts at
// the last column (or row). Sets *incX and *incY to the directions.
void Direction(int* sx, int* sy, int* dx, int* dy, int w, int h, bool* incX, bool* incY) {
  *incX = *dx <= *sx;
  *incY = *dy <= *sy;
  if (!*incX) {
    *sx += w - 1;
    *dx += w - 1;
  }
  if (!*incY) {
    *sy += h - 1;
    *dy += h - 1;
  }
}

// ---------------------------------------------------------------------
// S3 Trio and Vision: the 8514/A registers in I/O space.

struct S3Trio : Card {
  bool wide = false;  // 32-bit pixels: each color register takes two writes

  // Reads the CRT controller register i.
  static unsigned Crtc(unsigned i) {
    outportb(0x3D4, (unsigned char)i);
    return inportb(0x3D5);
  }
  // Writes the CRT controller register i.
  static void SetCrtc(unsigned i, unsigned v) {
    outportb(0x3D4, (unsigned char)i);
    outportb(0x3D5, (unsigned char)v);
  }

  const char* Name() override { return "S3 Trio"; }

  // Finds a chip with the 8514/A engine: CR30 gives the chip, and CR2D
  // and CR2E the device of the chips from the Trio on. The ViRGE has
  // other values and its own engine.
  bool Probe(const Screen&) override {
    SetCrtc(0x38, 0x48);  // unlock the S3 registers
    SetCrtc(0x39, 0xA5);
    unsigned id = Crtc(0x30);
    if (id == 0xC0 || id == 0xC1 || id == 0xD0 || id == 0xD1) return true;  // Vision 864, 964
    if (id != 0xE1) return false;
    unsigned hi = Crtc(0x2D), lo = Crtc(0x2E);
    if (hi == 0x88) return lo == 0x10 || lo == 0x11 || lo == 0x12 || lo == 0x80 || lo == 0x90 || lo == 0xB0 || lo == 0xF0;
    return hi == 0x89 && lo == 0x01;  // Trio64V2
  }

  // Waits until the queue of the engine has n free entries (1 to 8).
  void Queue(int n) {
    Timeout t;
    while ((inportb(0x9AE8) & (0x0100 >> n)) && !t.Over()) {
    }
  }

  // Writes a color or a mask register: two 16-bit writes, low word
  // first, for 32-bit pixels. MULT_MISC (index E) starts at the low word.
  void Color(unsigned port, uint32_t v) {
    if (wide) {
      outport(0xBEE8, 0xE000);
      outport(port, v & 0xFFFF);
      outport(port, v >> 16);
    } else {
      outport(port, v & 0xFFFF);
    }
  }

  // Sets the clip rectangle to the screen. The engine takes the pitch
  // and the pixel size from CR50, which the VESA BIOS sets with the
  // mode, so the screen must have no padding at the end of a row.
  bool Begin(const Screen& s) override {
    if (s.pitch != s.width * s.bytes || s.height > 4096) return false;
    if (s.width != 640 && s.width != 800 && s.width != 1024 && s.width != 1152 && s.width != 1280 && s.width != 1600)
      return false;
    wide = s.bytes == 4;
    SetCrtc(0x38, 0x48);
    SetCrtc(0x39, 0xA5);
    SetCrtc(0x40, Crtc(0x40) | 1);  // the enhanced registers are on
    Queue(8);
    outport(0xBEE8, 0xE000);                // MULT_MISC
    outport(0xBEE8, 0x1000);                // SCISSORS_T
    outport(0xBEE8, 0x2000);                // SCISSORS_L
    outport(0xBEE8, 0x3000 | (s.height - 1));  // SCISSORS_B
    outport(0xBEE8, 0x4000 | (s.width - 1));   // SCISSORS_R
    outport(0xBEE8, 0xA000);                // PIX_CNTL: the foreground mix only
    Queue(6);
    Color(0xAAE8, 0xFFFFFFFFu);  // WRT_MASK
    Color(0xAEE8, 0xFFFFFFFFu);  // RD_MASK
    return true;
  }

  // Draws a rectangle with the foreground color.
  void Fill(int x, int y, int w, int h, uint32_t pixel) override {
    Queue(4);
    outport(0xBAE8, 0x0027);  // FRGD_MIX: the foreground color, as it is
    Color(0xA6E8, pixel);     // FRGD_COLOR
    Queue(5);
    outport(0x86E8, x);  // CUR_X
    outport(0x82E8, y);  // CUR_Y
    outport(0x96E8, w - 1);
    outport(0xBEE8, (h - 1) & 0x0FFF);  // MIN_AXIS_PCNT
    outport(0x9AE8, 0x40B3);  // rectangle, +X, +Y, draw, pixels, write
  }

  // Copies with the BitBLT command.
  void Copy(int sx, int sy, int dx, int dy, int w, int h) override {
    bool incX, incY;
    Direction(&sx, &sy, &dx, &dy, w, h, &incX, &incY);
    Queue(8);
    outport(0xBAE8, 0x0067);  // FRGD_MIX: the source, as it is
    outport(0x86E8, sx);
    outport(0x82E8, sy);
    outport(0x8EE8, dx);  // DESTX
    outport(0x8AE8, dy);  // DESTY
    outport(0x96E8, w - 1);
    outport(0xBEE8, (h - 1) & 0x0FFF);
    outport(0x9AE8, 0xC013 | (incX ? 0x20 : 0) | (incY ? 0x80 : 0));
  }

  // Waits until GP_STAT has no busy bit.
  bool Sync() override {
    Timeout t;
    while (inport(0x9AE8) & 0x0200)
      if (t.Over()) return false;
    return true;
  }
};

// ---------------------------------------------------------------------
// S3 ViRGE: the BitBLT registers of the MMIO window.

const sgl_pci_id kVirgeIds[] = {{0x5333, 0x5631}, {0x5333, 0x883D}, {0x5333, 0x8A01}, {0x5333, 0x8A10},
                                {0x5333, 0x8A13}, {0x5333, 0x8C01}, {0, 0}};

struct Virge : Card {
  Mmio m;
  const char* Name() override { return "S3 ViRGE"; }

  // Maps the MMIO window: 16 MB after the start of the frame buffer.
  bool Probe(const Screen& s) override {
    sgl_pci_device d;
    if (!FindPci(kVirgeIds, s, &d)) return false;
    return m.Map(sgl_pci_bar(&d, 0) + 0x1000000ul, 0x10000ul);
  }

  // Waits until the command queue has n free entries (SUBSYS_STAT bits
  // 8 to 12).
  void Queue(unsigned n) {
    Timeout t;
    while (((m.R(0x8504) >> 8) & 0x1F) < n && !t.Over()) {
    }
  }

  // Sets the bases, the pitch and the clip rectangle.
  bool Begin(const Screen& s) override {
    if (s.bytes != 2 || s.pitch > 4095) return false;
    Queue(7);
    m.W(0xA4D4, 0);                                       // SRC_BASE
    m.W(0xA4D8, 0);                                       // DEST_BASE
    m.W(0xA4DC, (uint32_t)(s.width - 1));                 // CLIP_L_R
    m.W(0xA4E0, (uint32_t)(s.height - 1));                // CLIP_T_B
    m.W(0xA4E4, (uint32_t)s.pitch << 16 | (uint32_t)s.pitch);  // DEST_SRC_STR
    m.W(0xA4E8, 0xFFFFFFFFu);                             // MONO_PAT_0
    m.W(0xA4EC, 0xFFFFFFFFu);                             // MONO_PAT_1
    return true;
  }

  // The command bits: 16-bit pixels, the clip, and the raster operation.
  static uint32_t Cmd(uint32_t rop) { return (1u << 2) | (1u << 1) | (rop << 17); }

  // A rectangle of the pattern, which is all foreground.
  void Fill(int x, int y, int w, int h, uint32_t pixel) override {
    Queue(4);
    m.W(0xA4F4, pixel);  // PAT_FG_CLR
    m.W(0xA500, 0x10000000u | Cmd(0xF0) | 0x100u | (1u << 25) | (1u << 26));  // CMD_SET
    m.W(0xA504, (uint32_t)(w - 1) << 16 | (uint32_t)h);  // RWIDTH_HEIGHT
    m.W(0xA50C, (uint32_t)x << 16 | (uint32_t)y);        // RDEST_XY starts it
  }

  // A BitBLT from the screen.
  void Copy(int sx, int sy, int dx, int dy, int w, int h) override {
    bool incX, incY;
    Direction(&sx, &sy, &dx, &dy, w, h, &incX, &incY);
    Queue(4);
    m.W(0xA500, Cmd(0xCC) | (incX ? 1u << 25 : 0) | (incY ? 1u << 26 : 0));
    m.W(0xA504, (uint32_t)(w - 1) << 16 | (uint32_t)h);
    m.W(0xA508, (uint32_t)sx << 16 | (uint32_t)sy);  // RSRC_XY
    m.W(0xA50C, (uint32_t)dx << 16 | (uint32_t)dy);
  }

  // Waits for SUBSYS_STAT bit 13 (the engine is idle).
  bool Sync() override {
    Timeout t;
    while (!(m.R(0x8504) & 0x2000))
      if (t.Over()) return false;
    return true;
  }
};

// ---------------------------------------------------------------------
// Matrox: the drawing engine of the MGA chips.

const sgl_pci_id kMgaIds[] = {{0x102B, 0x0519}, {0x102B, 0x051A}, {0x102B, 0x051B}, {0x102B, 0x051F},
                              {0x102B, 0x1000}, {0x102B, 0x1001}, {0x102B, 0x0520}, {0x102B, 0x0521},
                              {0x102B, 0x0525}, {0x102B, 0x2527}, {0, 0}};

enum {
  kMgaDwgctl = 0x1C00,
  kMgaMaccess = 0x1C04,
  kMgaPlnwt = 0x1C1C,
  kMgaFcol = 0x1C24,
  kMgaSgn = 0x1C58,
  kMgaAr0 = 0x1C60,
  kMgaAr3 = 0x1C6C,
  kMgaAr5 = 0x1C74,
  kMgaCxbndry = 0x1C80,
  kMgaFxbndry = 0x1C84,
  kMgaYdstlen = 0x1C88,
  kMgaPitch = 0x1C8C,
  kMgaYdstorg = 0x1C94,
  kMgaYtop = 0x1C98,
  kMgaYbot = 0x1C9C,
  kMgaFifo = 0x1E10,
  kMgaStatus = 0x1E14,
  kMgaGo = 0x100,  // a write at register + 0x100 starts the drawing
};

struct Matrox : Card {
  Mmio m;
  int pitch = 0;  // in pixels
  bool wide = false;
  const char* Name() override { return "Matrox"; }

  // Maps the control aperture: BAR 0 on the Millennium and the first
  // Mystique, else BAR 1.
  bool Probe(const Screen& s) override {
    sgl_pci_device d;
    if (!FindPci(kMgaIds, s, &d)) return false;
    int bar = d.device == 0x0519 || (d.device == 0x051A && d.revision < 3) ? 0 : 1;
    return m.Map(sgl_pci_bar(&d, bar), 0x4000ul);
  }

  // Waits until the FIFO has n free entries.
  void Queue(unsigned n) {
    Timeout t;
    while ((m.R(kMgaFifo) & 0xFF) < n && !t.Over()) {
    }
  }

  // Sets the pixel size, the pitch and the clip rectangle.
  bool Begin(const Screen& s) override {
    pitch = s.pitch / s.bytes;
    if (s.pitch % s.bytes || pitch % 32) return false;
    wide = s.bytes == 4;
    uint32_t access = (wide ? 2u : 1u) | (1u << 30);  // the pixel width; no dither
    if (s.bpp == 15) access |= 1u << 31;              // 5:5:5
    Queue(7);
    m.W(kMgaMaccess, access);
    m.W(kMgaPitch, (uint32_t)pitch);
    m.W(kMgaYdstorg, 0);
    m.W(kMgaPlnwt, 0xFFFFFFFFu);
    m.W(kMgaCxbndry, (uint32_t)(s.width - 1) << 16);
    m.W(kMgaYtop, 0);
    m.W(kMgaYbot, (uint32_t)(s.height - 1) * (uint32_t)pitch);
    return true;
  }

  // A trapezoid with vertical edges and one color.
  void Fill(int x, int y, int w, int h, uint32_t pixel) override {
    Queue(4);
    // TRAP, RPL, SOLID, ARZERO, SGNZERO, SHFTZERO, BOP copy.
    m.W(kMgaDwgctl, 0x4u | (1u << 11) | (1u << 12) | (1u << 13) | (1u << 14) | (0xCu << 16));
    m.W(kMgaFcol, wide ? pixel : (pixel & 0xFFFF) | (pixel << 16));
    m.W(kMgaFxbndry, (uint32_t)(x + w) << 16 | (uint32_t)x);
    m.W(kMgaYdstlen + kMgaGo, (uint32_t)y << 16 | (uint32_t)h);
  }

  // A BITBLT: AR3 and AR0 are the addresses of the first and the last
  // pixel of the first source row, AR5 the step to the next row.
  void Copy(int sx, int sy, int dx, int dy, int w, int h) override {
    bool left = dx > sx, up = dy > sy;
    if (up) {
      sy += h - 1;
      dy += h - 1;
    }
    uint32_t start = (uint32_t)sy * (uint32_t)pitch + (uint32_t)sx, end = start + (uint32_t)(w - 1);
    if (left) {
      uint32_t t = start;
      start = end;
      end = t;
    }
    Queue(7);
    // BITBLT, SHFTZERO, BOP copy, BFCOL.
    m.W(kMgaDwgctl, 0x8u | (1u << 14) | (0xCu << 16) | (1u << 26));
    m.W(kMgaSgn, (left ? 1u : 0u) | (up ? 4u : 0u));
    m.W(kMgaAr5, (uint32_t)(up ? -pitch : pitch));
    m.W(kMgaAr0, end);
    m.W(kMgaAr3, start);
    m.W(kMgaFxbndry, (uint32_t)(dx + w - 1) << 16 | (uint32_t)dx);
    m.W(kMgaYdstlen + kMgaGo, (uint32_t)dy << 16 | (uint32_t)h);
  }

  // Waits for STATUS bit 16 (DWGENGSTS) to go off.
  bool Sync() override {
    Timeout t;
    while (m.R(kMgaStatus) & 0x10000u)
      if (t.Over()) return false;
    return true;
  }
};

// ---------------------------------------------------------------------
// ATI mach64: the GUI engine.

const sgl_pci_id kMach64Ids[] = {
    {0x1002, 0x4354}, {0x1002, 0x5654}, {0x1002, 0x5655}, {0x1002, 0x5656}, {0x1002, 0x4754}, {0x1002, 0x4755},
    {0x1002, 0x4756}, {0x1002, 0x4757}, {0x1002, 0x4759}, {0x1002, 0x475A}, {0x1002, 0x4742}, {0x1002, 0x4744},
    {0x1002, 0x4749}, {0x1002, 0x4750}, {0x1002, 0x4751}, {0x1002, 0x4C42}, {0x1002, 0x4C44}, {0x1002, 0x4C49},
    {0x1002, 0x4C50}, {0x1002, 0x4C51}, {0x1002, 0x474C}, {0x1002, 0x474D}, {0x1002, 0x474E}, {0x1002, 0x474F},
    {0x1002, 0x4752}, {0x1002, 0x4753}, {0x1002, 0x4C4D}, {0x1002, 0x4C4E}, {0x1002, 0x4C52}, {0x1002, 0x4C53},
    {0, 0}};

enum {
  kM64BusCntl = 0x0A0,
  kM64DstOffPitch = 0x100,
  kM64DstYX = 0x10C,
  kM64DstHeightWidth = 0x118,
  kM64DstCntl = 0x130,
  kM64SrcOffPitch = 0x180,
  kM64SrcYX = 0x18C,
  kM64SrcHeight1Width1 = 0x198,
  kM64SrcCntl = 0x1B4,
  kM64ScLeftRight = 0x2A8,
  kM64ScTopBottom = 0x2B4,
  kM64DpFrgdClr = 0x2C4,
  kM64DpWriteMask = 0x2C8,
  kM64DpPixWidth = 0x2D0,
  kM64DpMix = 0x2D4,
  kM64DpSrc = 0x2D8,
  kM64ClrCmpCntl = 0x308,
  kM64FifoStat = 0x310,
  kM64GuiStat = 0x338,
};

struct Mach64 : Card {
  Mmio m;
  const char* Name() override { return "ATI mach64"; }
  // Writes a register of block 0, which starts 1 KB into the window.
  void W(uint32_t reg, uint32_t v) { m.W(0x400 + reg, v); }
  // Reads a register of block 0.
  uint32_t R(uint32_t reg) { return m.R(0x400 + reg); }

  // Maps the registers: BAR 2 when the BIOS gave it an address, else
  // the last 2 KB of the first 8 MB of the aperture. The two windows
  // start with block 1, then block 0.
  bool Probe(const Screen& s) override {
    sgl_pci_device d;
    if (!FindPci(kMach64Ids, s, &d)) return false;
    if (uint32_t regs = sgl_pci_bar(&d, 2)) return m.Map(regs, 0x1000ul);
    if (!m.Map(sgl_pci_bar(&d, 0) + 0x7FF800ul, 0x800ul)) return false;
    W(kM64BusCntl, R(kM64BusCntl) | (1u << 27));
    return true;
  }

  // Waits until the FIFO has n free entries of 16: each entry in use
  // sets one bit of FIFO_STAT.
  void Queue(int n) {
    Timeout t;
    for (;;) {
      int used = 0;
      for (uint32_t v = R(kM64FifoStat) & 0xFFFF; v; v &= v - 1) used++;
      if (used <= 16 - n || t.Over()) break;
    }
  }

  // Sets the pixel size, the pitch and the clip rectangle.
  bool Begin(const Screen& s) override {
    int px = s.pitch / s.bytes;
    if (s.pitch % s.bytes || px % 8) return false;
    uint32_t pw = s.bytes == 4 ? 6 : s.bpp == 15 ? 3 : 4;
    uint32_t offPitch = (uint32_t)(px / 8) << 22;
    Queue(10);
    W(kM64DpPixWidth, pw | pw << 8 | pw << 16 | 0x01000000u);
    W(kM64DstOffPitch, offPitch);
    W(kM64SrcOffPitch, offPitch);
    W(kM64ScLeftRight, (uint32_t)(s.width - 1) << 16);
    W(kM64ScTopBottom, (uint32_t)(s.height - 1) << 16);
    W(kM64DpWriteMask, 0xFFFFFFFFu);
    W(kM64ClrCmpCntl, 0);
    W(kM64SrcCntl, 0);
    W(kM64DpMix, 0x00070003u);  // the foreground is the source
    return true;
  }

  // A rectangle of the foreground color.
  void Fill(int x, int y, int w, int h, uint32_t pixel) override {
    Queue(5);
    W(kM64DpSrc, 0x100);  // the foreground color
    W(kM64DpFrgdClr, pixel);
    W(kM64DstCntl, 3);
    W(kM64DstYX, (uint32_t)x << 16 | (uint32_t)y);
    W(kM64DstHeightWidth, (uint32_t)w << 16 | (uint32_t)h);
  }

  // A blit from the screen.
  void Copy(int sx, int sy, int dx, int dy, int w, int h) override {
    bool incX, incY;
    Direction(&sx, &sy, &dx, &dy, w, h, &incX, &incY);
    Queue(6);
    W(kM64DpSrc, 0x300);  // the blit source
    W(kM64DstCntl, (incX ? 1u : 0u) | (incY ? 2u : 0u));
    W(kM64SrcYX, (uint32_t)sx << 16 | (uint32_t)sy);
    W(kM64SrcHeight1Width1, (uint32_t)w << 16 | (uint32_t)h);
    W(kM64DstYX, (uint32_t)dx << 16 | (uint32_t)dy);
    W(kM64DstHeightWidth, (uint32_t)w << 16 | (uint32_t)h);
  }

  // Waits until the FIFO is empty and GUI_STAT bit 0 (GUI_ACTIVE) is off.
  bool Sync() override {
    Timeout t;
    Queue(16);
    while (R(kM64GuiStat) & 1u)
      if (t.Over()) return false;
    return true;
  }
};

// ---------------------------------------------------------------------
// ATI Rage 128 and Radeon: DP_GUI_MASTER_CNTL.

const sgl_pci_id kR128Ids[] = {
    {0x1002, 0x5245}, {0x1002, 0x5246}, {0x1002, 0x5247}, {0x1002, 0x524B}, {0x1002, 0x524C}, {0x1002, 0x5041},
    {0x1002, 0x5042}, {0x1002, 0x5043}, {0x1002, 0x5044}, {0x1002, 0x5045}, {0x1002, 0x5046}, {0x1002, 0x5047},
    {0x1002, 0x5048}, {0x1002, 0x5049}, {0x1002, 0x504A}, {0x1002, 0x504B}, {0x1002, 0x504C}, {0x1002, 0x504D},
    {0x1002, 0x504E}, {0x1002, 0x504F}, {0x1002, 0x5050}, {0x1002, 0x5051}, {0x1002, 0x5052}, {0x1002, 0x5053},
    {0x1002, 0x5054}, {0x1002, 0x5055}, {0x1002, 0x5056}, {0x1002, 0x5057}, {0x1002, 0x5058}, {0x1002, 0x5446},
    {0x1002, 0x544C}, {0x1002, 0x5452}, {0x1002, 0x5453}, {0x1002, 0x5454}, {0x1002, 0x5455}, {0x1002, 0x5345},
    {0x1002, 0x5346}, {0x1002, 0x5347}, {0x1002, 0x5348}, {0x1002, 0x534B}, {0x1002, 0x534C}, {0x1002, 0x534D},
    {0x1002, 0x534E}, {0x1002, 0x4C45}, {0x1002, 0x4C46}, {0x1002, 0x4D46}, {0x1002, 0x4D4C}, {0, 0}};

const sgl_pci_id kRadeonIds[] = {
    {0x1002, 0x5144}, {0x1002, 0x5145}, {0x1002, 0x5146}, {0x1002, 0x5147}, {0x1002, 0x5159}, {0x1002, 0x515A},
    {0x1002, 0x515E}, {0x1002, 0x4C59}, {0x1002, 0x4C5A}, {0x1002, 0x5969}, {0x1002, 0x4136}, {0x1002, 0x4336},
    {0x1002, 0x4137}, {0x1002, 0x4237}, {0x1002, 0x4337}, {0x1002, 0x4437}, {0x1002, 0x5157}, {0x1002, 0x5158},
    {0x1002, 0x4C57}, {0x1002, 0x4C58}, {0x1002, 0x4242}, {0x1002, 0x5148}, {0x1002, 0x514C}, {0x1002, 0x514D},
    {0x1002, 0x4966}, {0x1002, 0x4967}, {0x1002, 0x4C64}, {0x1002, 0x4C66}, {0x1002, 0x4C67}, {0x1002, 0x4C6E},
    {0x1002, 0x5960}, {0x1002, 0x5961}, {0x1002, 0x5962}, {0x1002, 0x5964}, {0x1002, 0x5965}, {0x1002, 0x5C61},
    {0x1002, 0x5C63}, {0x1002, 0x5834}, {0x1002, 0x5835}, {0x1002, 0x7834}, {0x1002, 0x7835}, {0, 0}};

enum {
  kAtiPcNguiCtlstat = 0x0184,  // Rage 128: the pixel cache
  kAtiMcFbLocation = 0x0148,   // Radeon: the start of video memory
  kAtiRbbmStatus = 0x0E40,     // Radeon: the FIFO and the busy bit
  kAtiSrcPitchOffset = 0x1428,
  kAtiDstPitchOffset = 0x142C,
  kAtiSrcYX = 0x1434,
  kAtiDstYX = 0x1438,
  kAtiDstHeightWidth = 0x143C,
  kAtiGmc = 0x146C,  // DP_GUI_MASTER_CNTL
  kAtiBrushFrgdClr = 0x147C,
  kAtiAuxScCntl = 0x1660,
  kAtiDpCntl = 0x16C0,
  kAtiDpWriteMask = 0x16CC,
  kAtiDefaultScBottomRight = 0x16E8,
  kAtiScTopLeft = 0x16EC,
  kAtiScBottomRight = 0x16F0,
  kAtiGuiStat = 0x1740,  // Rage 128: the FIFO and the busy bit
  kAtiRb2dDstcache = 0x342C,  // Radeon: the 2D cache
};

// The bits of DP_GUI_MASTER_CNTL: the pitch and the offset of the
// source and of the destination come from their registers, the color
// of the source, no color compare and no auxiliary clip.
const uint32_t kGmcBase = (1u << 0) | (1u << 1) | (3u << 12) | (1u << 28) | (1u << 29);
const uint32_t kGmcFill = (13u << 4) | (0xF0u << 16);              // a solid brush, ROP "pattern"
const uint32_t kGmcCopy = (15u << 4) | (0xCCu << 16) | (2u << 24);  // no brush, ROP "source", from memory

struct AtiGui : Card {
  Mmio m;
  bool radeon;
  uint32_t datatype = 0;
  explicit AtiGui(bool r) : radeon(r) {}
  const char* Name() override { return radeon ? "ATI Radeon" : "ATI Rage 128"; }

  // Maps the registers (BAR 2).
  bool Probe(const Screen& s) override {
    sgl_pci_device d;
    if (!FindPci(radeon ? kRadeonIds : kR128Ids, s, &d)) return false;
    return m.Map(sgl_pci_bar(&d, 2), 0x4000ul);
  }

  // Waits until the FIFO has n free entries.
  void Queue(uint32_t n) {
    Timeout t;
    while (!t.Over()) {
      uint32_t free = radeon ? m.R(kAtiRbbmStatus) & 0x7F : m.R(kAtiGuiStat) & 0xFFF;
      if (free >= n) break;
    }
  }

  // Sets the pitch, the offset and the clip rectangle. Rage 128: the
  // offset in units of 32 bytes and the pitch in units of 8 pixels from
  // bit 21. Radeon: the offset in units of 1 KB in the address space of
  // the card and the pitch in units of 64 bytes from bit 22.
  bool Begin(const Screen& s) override {
    uint32_t po;
    if (radeon) {
      if (s.pitch % 64) return false;
      po = (uint32_t)(s.pitch / 64) << 22 | (((m.R(kAtiMcFbLocation) & 0xFFFF) << 16) >> 10);
    } else {
      int px = s.pitch / s.bytes;
      if (s.pitch % s.bytes || px % 8) return false;
      po = (uint32_t)(px / 8) << 21;
    }
    datatype = s.bytes == 4 ? 6 : s.bpp == 15 ? 3 : 4;
    Queue(8);
    m.W(kAtiDstPitchOffset, po);
    m.W(kAtiSrcPitchOffset, po);
    m.W(kAtiDpWriteMask, 0xFFFFFFFFu);
    m.W(kAtiAuxScCntl, 0);
    m.W(kAtiDefaultScBottomRight, 0x1FFF1FFFu);
    m.W(kAtiScTopLeft, 0);
    m.W(kAtiScBottomRight, 0x1FFF1FFFu);
    return true;
  }

  // A rectangle of the solid brush.
  void Fill(int x, int y, int w, int h, uint32_t pixel) override {
    Queue(5);
    m.W(kAtiGmc, kGmcBase | datatype << 8 | kGmcFill);
    m.W(kAtiBrushFrgdClr, pixel);
    m.W(kAtiDpCntl, 3);
    m.W(kAtiDstYX, (uint32_t)y << 16 | (uint32_t)x);
    m.W(kAtiDstHeightWidth, (uint32_t)h << 16 | (uint32_t)w);
  }

  // A blit from the screen.
  void Copy(int sx, int sy, int dx, int dy, int w, int h) override {
    bool incX, incY;
    Direction(&sx, &sy, &dx, &dy, w, h, &incX, &incY);
    Queue(5);
    m.W(kAtiGmc, kGmcBase | datatype << 8 | kGmcCopy);
    m.W(kAtiDpCntl, (incX ? 1u : 0u) | (incY ? 2u : 0u));
    m.W(kAtiSrcYX, (uint32_t)sy << 16 | (uint32_t)sx);
    m.W(kAtiDstYX, (uint32_t)dy << 16 | (uint32_t)dx);
    m.W(kAtiDstHeightWidth, (uint32_t)h << 16 | (uint32_t)w);
  }

  // Waits until the engine is idle (bit 31 of GUI_STAT or RBBM_STATUS)
  // and its cache is in video memory.
  bool Sync() override {
    Timeout t;
    if (radeon) {
      Queue(1);
      m.W(kAtiRb2dDstcache, 0xF);  // flush all
      while ((m.R(kAtiRbbmStatus) & (1u << 31)) || (m.R(kAtiRb2dDstcache) & (1u << 31)))
        if (t.Over()) return false;
      return true;
    }
    while (m.R(kAtiGuiStat) & (1u << 31))
      if (t.Over()) return false;
    m.W(kAtiPcNguiCtlstat, m.R(kAtiPcNguiCtlstat) | 0xFF);
    while (m.R(kAtiPcNguiCtlstat) & (1u << 31))
      if (t.Over()) return false;
    return true;
  }
};

// ---------------------------------------------------------------------
// 3dfx Banshee and Voodoo3 to Voodoo5: the 2D registers.

const sgl_pci_id kBansheeIds[] = {{0x121A, 0x0003}, {0x121A, 0x0005}, {0x121A, 0x0009}, {0, 0}};

enum {
  k2d = 0x100000,  // the 2D registers in the register window
  kTdfxClip0Min = k2d + 0x08,
  kTdfxClip0Max = k2d + 0x0C,
  kTdfxDstBase = k2d + 0x10,
  kTdfxDstFormat = k2d + 0x14,
  kTdfxSrcBase = k2d + 0x34,
  kTdfxCommandExtra = k2d + 0x38,
  kTdfxSrcFormat = k2d + 0x54,
  kTdfxSrcXY = k2d + 0x5C,
  kTdfxColorFore = k2d + 0x64,
  kTdfxDstSize = k2d + 0x68,
  kTdfxDstXY = k2d + 0x6C,
  kTdfxCommand = k2d + 0x70,
};

struct Banshee : Card {
  Mmio m;
  const char* Name() override { return "3dfx Banshee"; }

  // Maps the register window (BAR 0).
  bool Probe(const Screen& s) override {
    sgl_pci_device d;
    if (!FindPci(kBansheeIds, s, &d)) return false;
    return m.Map(sgl_pci_bar(&d, 0), k2d + 0x1000);
  }

  // Waits until the FIFO has n free entries (status bits 0 to 4).
  void Queue(uint32_t n) {
    Timeout t;
    while ((m.R(0) & 0x1F) < n && !t.Over()) {
    }
  }

  // Sets the bases, the formats and the clip rectangle. The format has
  // the pitch in bytes and the pixel format from bit 16 (3 for 16 bits,
  // 5 for 32 bits).
  bool Begin(const Screen& s) override {
    if (s.pitch >= 0x4000) return false;
    uint32_t format = (uint32_t)s.pitch | (s.bytes == 4 ? 5u : 3u) << 16;
    Queue(7);
    m.W(kTdfxDstBase, 0);
    m.W(kTdfxSrcBase, 0);
    m.W(kTdfxDstFormat, format);
    m.W(kTdfxSrcFormat, format);
    m.W(kTdfxClip0Min, 0);
    m.W(kTdfxClip0Max, (uint32_t)s.height << 16 | (uint32_t)s.width);
    m.W(kTdfxCommandExtra, 0);
    return true;
  }

  // A rectangle fill (command 5) with the foreground color.
  void Fill(int x, int y, int w, int h, uint32_t pixel) override {
    Queue(4);
    m.W(kTdfxColorFore, pixel);
    m.W(kTdfxDstSize, (uint32_t)h << 16 | (uint32_t)w);
    m.W(kTdfxDstXY, (uint32_t)y << 16 | (uint32_t)x);
    m.W(kTdfxCommand, 5u | (1u << 8) | (0xCCu << 24));
  }

  // A blit from the screen to the screen (command 1).
  void Copy(int sx, int sy, int dx, int dy, int w, int h) override {
    bool incX, incY;
    Direction(&sx, &sy, &dx, &dy, w, h, &incX, &incY);
    Queue(4);
    m.W(kTdfxSrcXY, (uint32_t)sy << 16 | (uint32_t)sx);
    m.W(kTdfxDstSize, (uint32_t)h << 16 | (uint32_t)w);
    m.W(kTdfxDstXY, (uint32_t)dy << 16 | (uint32_t)dx);
    m.W(kTdfxCommand, 1u | (1u << 8) | (0xCCu << 24) | (incX ? 0 : 1u << 14) | (incY ? 0 : 1u << 15));
  }

  // Waits until the busy bit (bit 9 of status) is off in three reads.
  bool Sync() override {
    Timeout t;
    for (int quiet = 0; quiet < 3;) {
      if (m.R(0) & (1u << 9))
        quiet = 0;
      else
        quiet++;
      if (t.Over()) return false;
    }
    return true;
  }
};

// ---------------------------------------------------------------------
// The self-test.

// Reads the pixel at (x, y) of the frame buffer.
uint32_t Get(const Screen& s, int x, int y) {
  const unsigned char* p = s.fb + (size_t)y * s.pitch + (size_t)x * s.bytes;
  return s.bytes == 2 ? *(const volatile uint16_t*)p : *(const volatile uint32_t*)p;
}

// Writes the pixel at (x, y) of the frame buffer.
void Put(const Screen& s, int x, int y, uint32_t v) {
  unsigned char* p = s.fb + (size_t)y * s.pitch + (size_t)x * s.bytes;
  if (s.bytes == 2)
    *(volatile uint16_t*)p = (uint16_t)v;
  else
    *(volatile uint32_t*)p = v;
}

// The test area at the top left of the screen.
const int kTestW = 64, kTestH = 16;

// Copies a rectangle of the model, as an engine copies it.
void ModelCopy(uint32_t (*m)[kTestW], int sx, int sy, int dx, int dy, int w, int h) {
  uint32_t tmp[kTestH][kTestW];
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) tmp[y][x] = m[sy + y][sx + x];
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) m[dy + y][dx + x] = tmp[y][x];
}

// Tests the engine on the top left of the screen: a pattern from the
// processor, a fill, and copies in the four directions. Gives true
// when the screen then has the pixels that it must have. The test
// changes the screen; the backend writes all of it after the test.
bool SelfTest(Engine* e, const Screen& s) {
  if (s.width < kTestW || s.height < kTestH) return false;
  uint32_t mask = s.bytes == 2 ? 0xFFFFu : 0x00FFFFFFu;
  static uint32_t model[kTestH][kTestW];
  if (!e->Sync()) return false;
  for (int y = 0; y < kTestH; y++) {
    for (int x = 0; x < kTestW; x++) {
      uint32_t v = x < 16 && y < 8 ? ((uint32_t)(x * 37 + y * 101 + 5) * 2654435761u >> 7) & mask : 0;
      model[y][x] = v;
      Put(s, x, y, v);
    }
  }
  uint32_t color = 0x5AA5C3u & mask;
  e->Fill(40, 1, 16, 6, color);
  for (int y = 1; y < 7; y++)
    for (int x = 40; x < 56; x++) model[y][x] = color;
  // Right and down, left and up, right and up, left and down.
  static const int kSteps[4][4] = {{0, 0, 5, 3}, {5, 3, 2, 1}, {2, 1, 9, 0}, {9, 0, 4, 6}};
  for (const auto& st : kSteps) {
    e->Copy(st[0], st[1], st[2], st[3], 16, 8);
    ModelCopy(model, st[0], st[1], st[2], st[3], 16, 8);
  }
  if (!e->Sync()) return false;
  for (int y = 0; y < kTestH; y++)
    for (int x = 0; x < kTestW; x++)
      if ((Get(s, x, y) & mask) != model[y][x]) return false;
  return true;
}

// Makes the engine of a name.
Card* Make(const char* name) {
  if (!strcmp(name, "matrox")) return new Matrox;
  if (!strcmp(name, "rage128")) return new AtiGui(false);
  if (!strcmp(name, "radeon")) return new AtiGui(true);
  if (!strcmp(name, "mach64")) return new Mach64;
  if (!strcmp(name, "banshee")) return new Banshee;
  if (!strcmp(name, "virge")) return new Virge;
  if (!strcmp(name, "s3")) return new S3Trio;
  return nullptr;
}

}  // namespace

// Tries the engines in turn: first the cards that PCI finds by the
// frame buffer, then the S3 Trio, which the CRT controller finds.
Engine* Find(const Screen& s, const char* want) {
  if (want && !strcmp(want, "off")) return nullptr;
  if (s.bytes != 2 && s.bytes != 4) return nullptr;
  static const char* const kAll[] = {"matrox", "rage128", "radeon", "mach64", "banshee", "virge", "s3"};
  for (const char* name : kAll) {
    if (want && *want && strcmp(want, name)) continue;
    Card* c = Make(name);
    if (c->Probe(s) && c->Begin(s) && SelfTest(c, s)) return c;
    delete c;
  }
  return nullptr;
}

}  // namespace dos2d
}  // namespace winport

#endif
