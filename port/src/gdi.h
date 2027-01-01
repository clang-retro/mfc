// gdi.h - the drawing layer's internals: GDI objects and handles, device
// contexts, and the 32-bit pixels everything draws on.
//
// Everything is drawn in software. A window's device context draws into
// its top-level window's surface (see user.h); a memory device context
// draws into the bitmap selected into it. Pixels are 0x00RRGGBB.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef _WINPORT_GDI_H
#define _WINPORT_GDI_H

#include "winport.h"
#include "region.h"

#include <memory>
#include <vector>

namespace winport {

struct Window;

inline DWORD ToPixel(COLORREF c) { return ((c & 0xFF) << 16) | (c & 0xFF00) | ((c >> 16) & 0xFF); }
inline COLORREF ToColor(DWORD p) { return ((p & 0xFF) << 16) | (p & 0xFF00) | ((p >> 16) & 0xFF); }

// Converts a 32-bit DIB pixel between its form in memory and the number
// 0xAARRGGBB. A DIB keeps the bytes in the order blue, green, red, alpha
// on all processors, so a big-endian processor must swap them.
//   v: the pixel as a DWORD read from DIB memory, or the number to write there.
// Returns the other form. The conversion is its own inverse.
inline DWORD DibPixel(DWORD v) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
  return __builtin_bswap32(v);
#else
  return v;
#endif
}

// A block of 32-bit pixels to draw on.
struct Pixels {
  DWORD* row0 = NULL;
  ptrdiff_t stride = 0;  // in pixels; negative for a bottom-up image
  int width = 0, height = 0;
  DWORD* Row(int y) const { return row0 + y * stride; }
  bool Valid() const { return row0 != NULL && width > 0 && height > 0; }
};

// Objects. A handle is an index into a table, so that a stale or wrong
// handle is caught rather than followed.
struct GdiObject {
  DWORD type;  // OBJ_PEN, OBJ_BRUSH, ...
  bool stock = false;
  // Selections in DCs and their saved states; an object deleted while
  // selected goes when the last selection ends.
  int refs = 0;
  bool deletePending = false;
  explicit GdiObject(DWORD t) : type(t) {}
  virtual ~GdiObject() {}
};
HGDIOBJ NewGdiHandle(GdiObject* o);
// The object for a handle, or NULL with ERROR_INVALID_HANDLE; type 0
// takes any kind.
GdiObject* GdiObj(HGDIOBJ h, DWORD type = 0);
template <class T>
T* GdiAs(HGDIOBJ h, DWORD type) {
  return static_cast<T*>(GdiObj(h, type));
}
HGDIOBJ HandleOf(const GdiObject* o);
void FreeGdiHandle(HGDIOBJ h);
// Selection counting: Ref when an object goes into a DC or a saved
// state, Unref when it leaves.
void Ref(HGDIOBJ h);
void Unref(HGDIOBJ h);
// The stock 1x1 monochrome bitmap a new memory DC holds.
HBITMAP StockBitmap();

// DIBs: the format a BITMAPINFO describes, and conversion of a row to
// and from 32-bit pixels.
struct DibFormat {
  int width = 0, height = 0;  // height positive
  bool topDown = false;
  int bpp = 0;
  DWORD compression = BI_RGB;
  DWORD masks[3] = {0, 0, 0};
  std::vector<DWORD> colors;  // the color table as pixels
  int stride = 0;             // bytes per row
  // The row of memory holding image row y (0 at the top).
  int MemRow(int y) const { return topDown ? y : height - 1 - y; }
};
bool ParseDib(const BITMAPINFO* bmi, UINT usage, DibFormat* f);
void DibRowToPixels(const DibFormat& f, const BYTE* row, DWORD* out, int count);
void PixelsToDibRow(const DibFormat& f, const DWORD* in, BYTE* row, int count);

struct PenObj : GdiObject {
  PenObj() : GdiObject(OBJ_PEN) {}
  UINT style = PS_SOLID;  // with the PS_GEOMETRIC, end cap and join bits of an extended pen
  int width = 0;
  COLORREF color = 0;
  bool extended = false;
};

struct BitmapObj;

struct BrushObj : GdiObject {
  BrushObj() : GdiObject(OBJ_BRUSH) {}
  LOGBRUSH lb = {BS_SOLID, 0, 0};
  int sysColor = -1;  // a GetSysColorBrush brush follows the system color
  // A pattern brush's pixels; a monochrome pattern draws its 1 bits in
  // the background color and its 0 bits in the text color.
  std::vector<DWORD> pattern;
  int patWidth = 0, patHeight = 0;
  bool monoPattern = false;
};

struct FontObj : GdiObject {
  FontObj() : GdiObject(OBJ_FONT) {}
  LOGFONTW lf = {};
};

// Window manager objects that share the handle table: they are not GDI
// objects to GetObjectType or DeleteObject.
enum { kObjIcon = 0x101, kObjAccel = 0x102, kObjMenu = 0x103 };
inline bool IsUserObject(DWORD type) { return type >= 0x100; }

// An icon or cursor: an AND mask and a color image (see user_icon.cpp).
struct IconObj : GdiObject {
  IconObj() : GdiObject(kObjIcon) {}
  ~IconObj();
  bool isIcon = true;
  POINT hotspot = {0, 0};
  HBITMAP mask = NULL, color = NULL;
  bool alpha = false;
  int width = 0, height = 0;
  int systemId = 0;     // an IDC_ or IDI_ number for the system's own
  bool shared = false;  // LR_SHARED: DestroyIcon leaves it
};
IconObj* IconOf(HICON h);

struct RegionObj : GdiObject {
  RegionObj() : GdiObject(OBJ_REGION) {}
  Region rgn;
};

struct PaletteObj : GdiObject {
  PaletteObj() : GdiObject(OBJ_PAL) {}
  std::vector<PALETTEENTRY> entries;
};

struct DCObj;

// A bitmap. A device-dependent bitmap keeps 32-bit pixels, top row
// first, and remembers whether it is monochrome. A DIB section's bits
// belong to the application, in its format; drawing works on a 32-bit
// copy that is filled from the bits before and written back after.
struct BitmapObj : GdiObject {
  BitmapObj() : GdiObject(OBJ_BITMAP) {}
  ~BitmapObj();
  int width = 0, height = 0;
  int bpp = 32;
  bool mono = false;  // a monochrome device-dependent bitmap
  std::vector<DWORD> pixels;  // 32-bit pixels, or the copy of a DIB section's
  // DIB sections
  bool dib = false;
  BYTE* bits = NULL;
  bool ownBits = false;
  HANDLE section = NULL;
  DWORD sectionOffset = 0;
  BITMAPINFOHEADER bih = {};
  std::vector<RGBQUAD> colors;  // the color table, up to 256 entries
  DWORD masks[3] = {0, 0, 0};   // BI_BITFIELDS
  int dibStride = 0;            // bytes per row
  bool topDown = false;
  DCObj* selectedIn = NULL;
  SIZE dimension = {0, 0};  // SetBitmapDimensionEx

  // Whether drawing can work on the bits themselves.
  bool Direct() const;
  // Pixels to draw on; a DIB section's copy is filled from its bits.
  Pixels Lock();
  // Writes a DIB section's copy back to its bits.
  void Unlock();
  // Converts between the DIB format and 32-bit pixels.
  void Unpack();
  void Pack();
  int Stride() const { return ((width * bpp + 31) / 32) * 4; }
};

// A device context's attributes, saved and restored by SaveDC.
struct DCState {
  HGDIOBJ pen = NULL, brush = NULL, font = NULL, bitmap = NULL, palette = NULL;
  COLORREF textColor = RGB(0, 0, 0), bkColor = RGB(255, 255, 255);
  COLORREF dcBrushColor = RGB(255, 255, 255), dcPenColor = RGB(0, 0, 0);
  int bkMode = OPAQUE, rop2 = R2_COPYPEN, polyFill = ALTERNATE, stretchMode = BLACKONWHITE;
  int mapMode = MM_TEXT, graphicsMode = GM_COMPATIBLE, arcDirection = AD_COUNTERCLOCKWISE;
  UINT textAlign = TA_LEFT | TA_TOP | TA_NOUPDATECP;
  int charExtra = 0;
  int breakExtra = 0, breakCount = 0;  // SetTextJustification
  DWORD layout = 0, mapperFlags = 0;
  POINT windowOrg = {0, 0}, viewportOrg = {0, 0};
  SIZE windowExt = {1, 1}, viewportExt = {1, 1};
  POINT current = {0, 0}, brushOrg = {0, 0};
  FLOAT miterLimit = 10.0f;
  XFORM xform = {1, 0, 0, 1, 0, 0};
  Region clip;  // the application's clip region, in device coordinates
  bool hasClip = false;
};

enum DCKind { kWindowDC, kMemoryDC, kInfoDC, kPrinterDC, kMetaDC };

// A path figure in device pixel coordinates, where (x, y) is the middle
// of pixel (x, y).
struct PtF {
  double x, y;
};
struct Figure {
  std::vector<PtF> pts;
  bool closed = false;
};

struct DCObj : GdiObject {
  explicit DCObj(DCKind k) : GdiObject(k == kMemoryDC ? OBJ_MEMDC : k == kMetaDC ? OBJ_METADC : OBJ_DC), kind(k) {}
  DCKind kind;
  DCState s;
  std::vector<DCState> saved;
  // A window's DC: the window, whether it covers the client area or the
  // whole window, and any further clipping (BeginPaint's update region,
  // GetDCEx's region), in device coordinates.
  HWND hwnd = NULL;
  bool client = true;
  bool owned = false;  // a CS_OWNDC window's own DC, kept by ReleaseDC
  Region extraClip;
  bool hasExtraClip = false;
  // A DC with nowhere to draw (an information or printer DC) has a size.
  SIZE size = {0, 0};
  // A metafile DC records into this (metafile.cpp).
  std::shared_ptr<struct MetaRecorder> meta;
  // A printer DC: its dots per inch, and its printer and job (print.cpp).
  // size is the printable area, which lies offset on the paper.
  int dpiX = 0, dpiY = 0;
  SIZE paper = {0, 0};
  POINT paperOffset = {0, 0};
  std::shared_ptr<struct PrinterState> printer;
  ABORTPROC abortProc = NULL;
  // BeginPath records figures here until EndPath.
  enum { kNoPath, kPathOpen, kPathClosed } pathState = kNoPath;
  std::vector<Figure> path;
  bool pathFigureOpen = false;  // whether LineTo adds to the last figure

  // The area visible on the device, before the application's clipping.
  Region Visible();
  RECT DeviceBounds();
  // Logical to device coordinates.
  POINT ToDevice(LONG x, LONG y) const;
  POINT ToLogical(LONG x, LONG y) const;
  RECT ToDevice(const RECT& r) const;  // normalized
  int ScaleX(int dx) const;            // a logical width in device units
  int ScaleY(int dy) const;
  int LogicalX(int dx) const;          // a device width in logical units
  int LogicalY(int dy) const;
  PtF ToDeviceF(double x, double y) const;  // without rounding
  bool Identity() const {
    return s.windowExt.cx == s.viewportExt.cx && s.windowExt.cy == s.viewportExt.cy;
  }
};
DCObj* DCOf(HDC h);  // NULL with ERROR_INVALID_HANDLE
// Sets a new DC's default attributes and objects.
void InitDC(DCObj* dc);
// The DC a CS_OWNDC or CS_CLASSDC window keeps.
void FreeDC(DCObj* dc);

// Drawing on a DC: the pixels, where device (0, 0) lies in them, and the
// device area that may be drawn on. A window's DC holds the window
// manager's lock meanwhile. Dirty records what was drawn, in device
// coordinates, for the backend.
struct DrawScope {
  explicit DrawScope(DCObj* dc, bool forWriting = true);
  ~DrawScope();
  DrawScope(const DrawScope&) = delete;
  DrawScope& operator=(const DrawScope&) = delete;
  bool ok = false;
  Pixels px;
  POINT origin = {0, 0};
  Region clip;
  void Dirty(const RECT& device);
  // Device pixel (x, y), which must be in clip.
  DWORD& At(int x, int y) { return px.Row(y + origin.y)[x + origin.x]; }

 private:
  DCObj* dc_;
  void* guard_ = NULL;
  struct BitmapObj* bitmap_ = NULL;
  RECT dirty_ = {0, 0, 0, 0};
  bool writing_;
  std::vector<DWORD> screen_;  // the desktop's pixels, put together for reading
};

// The color a brush paints a pixel at device position (x, y), with the
// DC's colors for monochrome patterns.
struct BrushPaint {
  bool null = true;
  bool solid = true;
  DWORD color = 0;
  const BrushObj* brush = NULL;
  DWORD fore = 0, back = 0;  // for monochrome patterns and hatches
  int ox = 0, oy = 0;        // the brush origin, in device pixels
  bool transparentHatch = false;
  DWORD At(int x, int y) const;
  bool Draws(int x, int y) const;  // false where a transparent hatch leaves the pixel
};
BrushPaint PaintFor(DCObj* dc, HBRUSH brush);

// Printer DCs (print.cpp): sets a new one up for a printer and the
// application's settings, which may be NULL; and the page being printed,
// which is not valid outside StartPage and EndPage.
void InitPrinterDC(DCObj* dc, const std::wstring& device, const DEVMODEW* dm);
bool ResetPrinterDC(DCObj* dc, const DEVMODEW* dm);
Pixels PrinterPage(DCObj* dc);
DEVMODEW DevModeFromA(const DEVMODEA* a);

// Fills the device rectangle, clipped, with a brush and a raster op.
void FillDevice(DCObj* dc, const RECT& device, const BrushPaint& paint, DWORD rop3);

// Fills figures, in device coordinates, with one color.
void FillFiguresDevice(DCObj* dc, const std::vector<Figure>& figs, DWORD color);

// Whether the DC draws on a monochrome bitmap, and a color as it shows there.
bool IsMonoDC(DCObj* dc);
DWORD ToMono(DWORD p);

// A ternary raster operation applied to one pixel.
DWORD Rop3(DWORD rop, DWORD dst, DWORD src, DWORD pat);
// A binary raster operation (R2_*).
DWORD Rop2(int rop, DWORD dst, DWORD pen);

// Metafile recording (metafile.cpp): the GDI functions call these on a
// metafile DC (kind kMetaDC), which records instead of drawing.
namespace meta {
void Attr(DCObj* dc, WORD fn, DWORD v);
void Mapping(DCObj* dc, WORD fn, int x, int y);
void Scale(DCObj* dc, WORD fn, int xn, int xd, int yn, int yd);
void MapMode(DCObj* dc, int mode);
void Point(DCObj* dc, WORD fn, int x, int y);
void Box(DCObj* dc, WORD fn, int l, int t, int r, int b);
void RoundRect(DCObj* dc, int l, int t, int r, int b, int w, int h);
void Arc(DCObj* dc, WORD fn, int l, int t, int r, int b, int xs, int ys, int xe, int ye);
void Poly(DCObj* dc, WORD fn, const POINT* pts, int n);
void PolyPoly(DCObj* dc, const POINT* pts, const INT* counts, int polys);
void Text(DCObj* dc, int x, int y, UINT opt, const RECT* rc, const wchar_t* s, int n, const INT* dx);
void PatBlt(DCObj* dc, int x, int y, int w, int h, DWORD rop);
void Pixel(DCObj* dc, int x, int y, COLORREF c);
void Save(DCObj* dc);
void Restore(DCObj* dc, int level);
void Select(DCObj* dc, HGDIOBJ h);
void FillRect(DCObj* dc, const RECT& r, HBRUSH brush, DWORD rop);
void Dib(DCObj* dc, int x, int y, int w, int h, int sx, int sy, int sw, int sh, const void* bits,
         const BITMAPINFO* bmi, UINT usage, DWORD rop);
void Blt(DCObj* dc, int x, int y, int w, int h, HDC src, int sx, int sy, int sw, int sh, DWORD rop);
}  // namespace meta
inline bool IsMetaDC(const DCObj* dc) { return dc && dc->kind == kMetaDC; }
// A deleted object leaves the recorders' tables; a metafile DC is freed.
void MetaObjectDeleted(HGDIOBJ h);
void MetaDCFreed(DCObj* dc);

// The display's size and depth.
SIZE ScreenSize();

// Decodes a PNG image (gdiplus.cpp) into rows of bytes red, green, blue
// and alpha, top row first. Gives false for data that is not a PNG image.
bool DecodePng(const unsigned char* data, size_t size, std::vector<unsigned char>& rgba, int* w, int* h);


}  // namespace winport

#endif
