// fpdraw.cpp - CDrawingManager: gradients, shadows, highlights, gray and
// mirrored areas, lines and shapes, and the color conversions.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxdrawmanager.h>
#include <math.h>

// The pixels of a 32-bit DIB are 0x00RRGGBB; a COLORREF is 0x00BBGGRR.
static inline COLORREF _AfxDibToRGB(DWORD px) { return RGB((px >> 16) & 0xFF, (px >> 8) & 0xFF, px & 0xFF); }
static inline DWORD _AfxRGBToDib(COLORREF clr) {
  return ((DWORD)GetRValue(clr) << 16) | ((DWORD)GetGValue(clr) << 8) | GetBValue(clr);
}
static inline int _AfxClamp255(int n) { return n < 0 ? 0 : (n > 255 ? 255 : n); }

// Mixes two colors: nPercent of clr1 and the rest of clr2.
static inline COLORREF _AfxMix(COLORREF clr1, COLORREF clr2, int nPercent) {
  return RGB((GetRValue(clr1) * nPercent + GetRValue(clr2) * (100 - nPercent)) / 100,
             (GetGValue(clr1) * nPercent + GetGValue(clr2) * (100 - nPercent)) / 100,
             (GetBValue(clr1) * nPercent + GetBValue(clr2) * (100 - nPercent)) / 100);
}

CDrawingManager::CDrawingManager(CDC& dc) : m_dc(dc) {}

CDrawingManager::~CDrawingManager() {}

// ---------------------------------------------------------------------
// 32-bit bitmaps

/// Makes a top-down 32-bit DIB section.
/// @param size  The size of the bitmap.
/// @param pBits Receives the address of the pixels (may be NULL).
/// @return The bitmap, or NULL.
HBITMAP AFXAPI CDrawingManager::CreateBitmap_32(const CSize& size, void** pBits) {
  if (size.cx <= 0 || size.cy == 0) return NULL;
  BITMAPINFO bmi;
  memset(&bmi, 0, sizeof(bmi));
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bmi.bmiHeader.biWidth = size.cx;
  bmi.bmiHeader.biHeight = size.cy;
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 32;
  bmi.bmiHeader.biCompression = BI_RGB;
  void* p = NULL;
  HBITMAP hbm = ::CreateDIBSection(NULL, &bmi, DIB_RGB_COLORS, &p, NULL, 0);
  if (pBits != NULL) *pBits = p;
  return hbm;
}

/// Copies a bitmap to a 32-bit DIB section with an alpha channel.
/// @param bitmap         The bitmap to copy.
/// @param clrTransparent Pixels of this color become fully transparent.
/// @return The new bitmap, or NULL.
HBITMAP AFXAPI CDrawingManager::CreateBitmap_32(HBITMAP bitmap, COLORREF clrTransparent) {
  BITMAP bm;
  if (bitmap == NULL || !::GetObject(bitmap, sizeof(bm), &bm)) return NULL;
  DWORD* pBits = NULL;
  HBITMAP hbm = CreateBitmap_32(CSize(bm.bmWidth, -bm.bmHeight), (void**)&pBits);
  if (hbm == NULL) return NULL;
  HDC hdcSrc = ::CreateCompatibleDC(NULL), hdcDst = ::CreateCompatibleDC(NULL);
  HGDIOBJ hOldSrc = ::SelectObject(hdcSrc, bitmap), hOldDst = ::SelectObject(hdcDst, hbm);
  ::BitBlt(hdcDst, 0, 0, bm.bmWidth, bm.bmHeight, hdcSrc, 0, 0, SRCCOPY);
  ::GdiFlush();
  ::SelectObject(hdcSrc, hOldSrc);
  ::SelectObject(hdcDst, hOldDst);
  ::DeleteDC(hdcSrc);
  ::DeleteDC(hdcDst);
  DWORD dwTransparent = clrTransparent == (COLORREF)-1 ? 0xFFFFFFFF : _AfxRGBToDib(clrTransparent);
  for (int i = 0; i < bm.bmWidth * bm.bmHeight; i++) {
    DWORD px = pBits[i] & 0x00FFFFFF;
    pBits[i] = px == dwTransparent ? 0 : (px | 0xFF000000);
  }
  return hbm;
}

/// Makes the mask of a shadow's corner: nDepth by nDepth pixels that
/// fade from iMinBrightness to iMaxBrightness percent of clrBase.
HBITMAP AFXAPI CDrawingManager::PrepareShadowMask(int nDepth, COLORREF clrBase, int iMinBrightness,
                                                  int iMaxBrightness) {
  if (nDepth <= 0) return NULL;
  DWORD* pBits = NULL;
  HBITMAP hbm = CreateBitmap_32(CSize(nDepth, -nDepth), (void**)&pBits);
  if (hbm == NULL) return NULL;
  for (int y = 0; y < nDepth; y++)
    for (int x = 0; x < nDepth; x++) {
      // The distance from the corner sets the brightness.
      double d = sqrt((double)(x * x + y * y)) / nDepth;
      if (d > 1.) d = 1.;
      int nPercent = iMinBrightness + (int)((iMaxBrightness - iMinBrightness) * (1. - d));
      pBits[y * nDepth + x] = _AfxRGBToDib(PixelAlpha(clrBase, _AfxClamp255(nPercent)));
    }
  return hbm;
}

// ---------------------------------------------------------------------
// Pixels and colors

/// Scales a color's brightness to percent (100 leaves it).
COLORREF AFXAPI CDrawingManager::PixelAlpha(COLORREF srcPixel, int percent) {
  return RGB(_AfxClamp255(GetRValue(srcPixel) * percent / 100), _AfxClamp255(GetGValue(srcPixel) * percent / 100),
             _AfxClamp255(GetBValue(srcPixel) * percent / 100));
}

/// Scales each channel of a color by its own percentage.
COLORREF AFXAPI CDrawingManager::PixelAlpha(COLORREF srcPixel, double percentR, double percentG, double percentB) {
  return RGB(_AfxClamp255((int)(GetRValue(srcPixel) * percentR / 100.)),
             _AfxClamp255((int)(GetGValue(srcPixel) * percentG / 100.)),
             _AfxClamp255((int)(GetBValue(srcPixel) * percentB / 100.)));
}

/// Blends srcPixel over dstPixel: percent of the source, the rest of the
/// destination.
COLORREF AFXAPI CDrawingManager::PixelAlpha(COLORREF srcPixel, COLORREF dstPixel, int percent) {
  return _AfxMix(srcPixel, dstPixel, percent < 0 ? 0 : (percent > 100 ? 100 : percent));
}

/// Sets a pixel of a bottom-up 32-bit DIB of cx by cy pixels.
void AFXAPI CDrawingManager::SetPixel(COLORREF* pBits, int cx, int cy, int x, int y, COLORREF color) {
  if (pBits == NULL || x < 0 || y < 0 || x >= cx || y >= cy) return;
  pBits[(cy - y - 1) * cx + x] = _AfxRGBToDib(color);
}

/// Darkens a pixel of a shadow: the shadow's pixels fade in toward its
/// inner edge over iShadowSize pixels.
/// @param pBits       The pixels of the area rect (bottom-up).
/// @param rect        The area, whose origin is the pixels' origin.
/// @param x, y        The pixel, in the area.
/// @param percent     The brightness at the pixel, in percent.
/// @param iShadowSize The depth of the shadow.
/// @param clrBase     The shadow's color, or (COLORREF)-1 for black.
/// @param bIsRight    TRUE for the right shadow, FALSE for the bottom one.
void AFXAPI CDrawingManager::SetAlphaPixel(COLORREF* pBits, CRect rect, int x, int y, int percent, int iShadowSize,
                                           COLORREF clrBase, BOOL bIsRight) {
  int cx = rect.Width(), cy = rect.Height();
  if (pBits == NULL || x < 0 || y < 0 || x >= cx || y >= cy) return;
  COLORREF* p = &pBits[(cy - y - 1) * cx + x];
  COLORREF clr = _AfxDibToRGB(*p);
  // Lighter near the shadow's outer corners.
  int nEdge = bIsRight ? y : x;
  if (nEdge < iShadowSize) percent = 100 - (100 - percent) * nEdge / (iShadowSize > 0 ? iShadowSize : 1);
  COLORREF clrNew = clrBase == (COLORREF)-1 ? PixelAlpha(clr, percent) : _AfxMix(clr, clrBase, percent);
  *p = _AfxRGBToDib(clrNew);
}

/// Mixes two colors by their weights, and scales the result's lightness.
COLORREF AFXAPI CDrawingManager::SmartMixColors(COLORREF color1, COLORREF color2, double dblLumRatio, int k1,
                                                int k2) {
  if (k1 + k2 <= 0) return color1;
  COLORREF clr = RGB((GetRValue(color1) * k1 + GetRValue(color2) * k2) / (k1 + k2),
                     (GetGValue(color1) * k1 + GetGValue(color2) * k2) / (k1 + k2),
                     (GetBValue(color1) * k1 + GetBValue(color2) * k2) / (k1 + k2));
  if (dblLumRatio == 1.) return clr;
  double H, S, L;
  RGBtoHSL(clr, &H, &S, &L);
  L *= dblLumRatio;
  return HLStoRGB_ONE(H, L > 1. ? 1. : L, S);
}

/// Gives the hue of a color, from 0 to 6 (red, yellow, green, cyan, blue,
/// magenta). The channel with the largest value is found on the bytes:
/// with x87 registers, a compare of the doubles can fail on equal values.
/// @param rgb The color. It must not be a gray.
static double _AfxHue6(COLORREF rgb) {
  int r = GetRValue(rgb), g = GetGValue(rgb), b = GetBValue(rgb);
  int mx = max(r, max(g, b)), d = mx - min(r, min(g, b));
  double h;
  if (r == mx)
    h = (double)(g - b) / d;
  else if (g == mx)
    h = 2. + (double)(b - r) / d;
  else
    h = 4. + (double)(r - g) / d;
  return h < 0. ? h + 6. : h;
}

/// Converts a color to hue (0 to 1), saturation and lightness.
void AFXAPI CDrawingManager::RGBtoHSL(COLORREF rgb, double* H, double* S, double* L) {
  int r = GetRValue(rgb), g = GetGValue(rgb), b = GetBValue(rgb);
  int mx = max(r, max(g, b)), mn = min(r, min(g, b));
  double l = (mx + mn) / 510., h = 0., s = 0.;
  if (mx != mn) {
    int d = mx - mn;
    s = mx + mn <= 255 ? (double)d / (mx + mn) : (double)d / (510 - mx - mn);
    h = _AfxHue6(rgb) / 6.;
  }
  if (H != NULL) *H = h;
  if (S != NULL) *S = s;
  if (L != NULL) *L = l;
}

/// Converts a color to hue (0 to 360), saturation and value.
void AFXAPI CDrawingManager::RGBtoHSV(COLORREF rgb, double* H, double* S, double* V) {
  int r = GetRValue(rgb), g = GetGValue(rgb), b = GetBValue(rgb);
  int mx = max(r, max(g, b)), d = mx - min(r, min(g, b));
  if (H != NULL) *H = d > 0 ? _AfxHue6(rgb) * 60. : 0.;
  if (S != NULL) *S = mx > 0 ? (double)d / mx : 0.;
  if (V != NULL) *V = mx / 255.;
}

/// One channel of an HSL color, with the hue h in 0 to 1.
double AFXAPI CDrawingManager::HuetoRGB(double m1, double m2, double h) {
  if (h < 0.) h += 1.;
  if (h > 1.) h -= 1.;
  if (6. * h < 1.) return m1 + (m2 - m1) * h * 6.;
  if (2. * h < 1.) return m2;
  if (3. * h < 2.) return m1 + (m2 - m1) * (2. / 3. - h) * 6.;
  return m1;
}

/// One channel of an HSL color as a byte, with the hue rh in 0 to 360.
BYTE AFXAPI CDrawingManager::HueToRGB(float rm1, float rm2, float rh) {
  return (BYTE)_AfxClamp255((int)(HuetoRGB(rm1, rm2, rh / 360.) * 255. + .5));
}

/// Converts hue (0 to 1), lightness and saturation to a color.
COLORREF AFXAPI CDrawingManager::HLStoRGB_ONE(double H, double L, double S) {
  if (S <= 0.) {
    int n = _AfxClamp255((int)(L * 255. + .5));
    return RGB(n, n, n);
  }
  double m2 = L <= .5 ? L * (1. + S) : L + S - L * S, m1 = 2. * L - m2;
  return RGB(_AfxClamp255((int)(HuetoRGB(m1, m2, H + 1. / 3.) * 255. + .5)),
             _AfxClamp255((int)(HuetoRGB(m1, m2, H) * 255. + .5)),
             _AfxClamp255((int)(HuetoRGB(m1, m2, H - 1. / 3.) * 255. + .5)));
}

/// Converts hue (0 to 360), lightness and saturation to a color.
COLORREF AFXAPI CDrawingManager::HLStoRGB_TWO(double H, double L, double S) { return HLStoRGB_ONE(H / 360., L, S); }

/// Converts hue (0 to 360), saturation and value to a color.
COLORREF AFXAPI CDrawingManager::HSVtoRGB(double H, double S, double V) {
  if (S <= 0.) {
    int n = _AfxClamp255((int)(V * 255. + .5));
    return RGB(n, n, n);
  }
  double h = fmod(H, 360.) / 60.;
  if (h < 0.) h += 6.;
  int i = (int)h;
  double f = h - i, p = V * (1. - S), q = V * (1. - S * f), t = V * (1. - S * (1. - f));
  double r, g, b;
  switch (i) {
    case 0: r = V, g = t, b = p; break;
    case 1: r = q, g = V, b = p; break;
    case 2: r = p, g = V, b = t; break;
    case 3: r = p, g = q, b = V; break;
    case 4: r = t, g = p, b = V; break;
    default: r = V, g = p, b = q; break;
  }
  return RGB(_AfxClamp255((int)(r * 255. + .5)), _AfxClamp255((int)(g * 255. + .5)),
             _AfxClamp255((int)(b * 255. + .5)));
}

/// Raises a color's lightness by dblRatio of the way to white.
COLORREF AFXAPI CDrawingManager::ColorMakeLighter(COLORREF color, double dblRatio) {
  double H, S, L;
  RGBtoHSL(color, &H, &S, &L);
  L += (1. - L) * dblRatio;
  return HLStoRGB_ONE(H, L > 1. ? 1. : L, S);
}

/// Lowers a color's lightness by dblRatio.
COLORREF AFXAPI CDrawingManager::ColorMakeDarker(COLORREF color, double dblRatio) {
  double H, S, L;
  RGBtoHSL(color, &H, &S, &L);
  L *= 1. - dblRatio;
  return HLStoRGB_ONE(H, L < 0. ? 0. : L, S);
}

/// Gives a color the lightness dblLum, keeping its hue and saturation.
COLORREF AFXAPI CDrawingManager::ColorMakePale(COLORREF color, double dblLum) {
  double H, S, L;
  RGBtoHSL(color, &H, &S, &L);
  return HLStoRGB_ONE(H, dblLum, S);
}

// ---------------------------------------------------------------------
// Areas

/// Copies an area of the DC to a 32-bit bitmap, changes each pixel, and
/// copies it back.
/// @param rect  The area, in logical coordinates.
/// @param pfn   The change to each pixel.
/// @param pData Passed to pfn.
/// @return FALSE when the area is empty or no bitmap could be made.
BOOL CDrawingManager::_ForEachPixel(const CRect& rect, PIXELPROC pfn, void* pData) {
  int cx = rect.Width(), cy = rect.Height();
  if (cx <= 0 || cy <= 0) return FALSE;
  DWORD* pBits = NULL;
  HBITMAP hbm = CreateBitmap_32(CSize(cx, cy), (void**)&pBits);
  if (hbm == NULL) return FALSE;
  CDC dcMem;
  dcMem.CreateCompatibleDC(&m_dc);
  HGDIOBJ hOld = ::SelectObject(dcMem.m_hDC, hbm);
  dcMem.BitBlt(0, 0, cx, cy, &m_dc, rect.left, rect.top, SRCCOPY);
  ::GdiFlush();
  for (int i = 0; i < cx * cy; i++) pBits[i] = _AfxRGBToDib(pfn(_AfxDibToRGB(pBits[i]), pData));
  m_dc.BitBlt(rect.left, rect.top, cx, cy, &dcMem, 0, 0, SRCCOPY);
  ::SelectObject(dcMem.m_hDC, hOld);
  ::DeleteObject(hbm);
  return TRUE;
}

struct _AFX_HIGHLIGHT {
  int nPercentage, nTolerance;
  COLORREF clrTransparent, clrBlend;
};

static COLORREF _AfxHighlightPixel(COLORREF clr, void* pData) {
  _AFX_HIGHLIGHT* p = (_AFX_HIGHLIGHT*)pData;
  if (p->clrTransparent != (COLORREF)-1 && abs(GetRValue(clr) - GetRValue(p->clrTransparent)) <= p->nTolerance &&
      abs(GetGValue(clr) - GetGValue(p->clrTransparent)) <= p->nTolerance &&
      abs(GetBValue(clr) - GetBValue(p->clrTransparent)) <= p->nTolerance)
    return clr;
  if (p->clrBlend != (COLORREF)-1) return _AfxMix(clr, p->clrBlend, 100 - (p->nPercentage - 100));
  return CDrawingManager::PixelAlpha(clr, p->nPercentage);
}

/// Lightens an area (to nPercentage of its brightness, 105 when -1), or
/// blends it toward clrBlend. Pixels near clrTransparent stay.
BOOL CDrawingManager::HighlightRect(CRect rect, int nPercentage, COLORREF clrTransparent, int nTolerance,
                                    COLORREF clrBlend) {
  _AFX_HIGHLIGHT h = {nPercentage == -1 ? 105 : nPercentage, nTolerance, clrTransparent, clrBlend};
  if (h.nPercentage == 100 && clrBlend == (COLORREF)-1) return TRUE;
  return _ForEachPixel(rect, _AfxHighlightPixel, &h);
}

struct _AFX_GRAY {
  int nPercentage;
  COLORREF clrTransparent, clrDisabled;
};

static COLORREF _AfxGrayPixel(COLORREF clr, void* pData) {
  _AFX_GRAY* p = (_AFX_GRAY*)pData;
  if (clr == p->clrTransparent) return clr;
  int n = (GetRValue(clr) * 30 + GetGValue(clr) * 59 + GetBValue(clr) * 11) / 100;
  if (p->clrDisabled != (COLORREF)-1) return _AfxMix(RGB(n, n, n), p->clrDisabled, 50);
  n = _AfxClamp255(n * p->nPercentage / 100);
  return RGB(n, n, n);
}

/// Turns an area gray, at nPercentage of its brightness (100 when -1),
/// or blends the gray with clrDisabled.
BOOL CDrawingManager::GrayRect(CRect rect, int nPercentage, COLORREF clrTransparent, COLORREF clrDisabled) {
  _AFX_GRAY g = {nPercentage == -1 ? 100 : nPercentage, clrTransparent, clrDisabled};
  return _ForEachPixel(rect, _AfxGrayPixel, &g);
}

/// Mirrors an area left to right (bHorz) or top to bottom.
void CDrawingManager::MirrorRect(CRect rect, BOOL bHorz) {
  int cx = rect.Width(), cy = rect.Height();
  if (cx <= 0 || cy <= 0) return;
  CDC dcMem;
  dcMem.CreateCompatibleDC(&m_dc);
  CBitmap bmp;
  bmp.CreateCompatibleBitmap(&m_dc, cx, cy);
  CBitmap* pOld = dcMem.SelectObject(&bmp);
  dcMem.BitBlt(0, 0, cx, cy, &m_dc, rect.left, rect.top, SRCCOPY);
  if (bHorz)
    m_dc.StretchBlt(rect.right - 1, rect.top, -cx, cy, &dcMem, 0, 0, cx, cy, SRCCOPY);
  else
    m_dc.StretchBlt(rect.left, rect.bottom - 1, cx, -cy, &dcMem, 0, 0, cx, cy, SRCCOPY);
  dcMem.SelectObject(pOld);
}

/// Fills an area with a linear gradient from colorStart to colorFinish:
/// left to right (bHorz) or bottom to top. The first and last
/// percentages of the area stay flat in their colors.
void CDrawingManager::FillGradient(CRect rect, COLORREF colorStart, COLORREF colorFinish, BOOL bHorz,
                                   int nStartFlatPercentage, int nEndFlatPercentage) {
  if (rect.IsRectEmpty()) return;
  // bHorz: horizontal bands, from the bottom (colorStart) to the top.
  int nSize = bHorz ? rect.Height() : rect.Width();
  int nStart = nSize * nStartFlatPercentage / 100, nEnd = nSize * nEndFlatPercentage / 100;
  int nSteps = nSize - nStart - nEnd;
  for (int i = 0; i < nSize; i++) {
    COLORREF clr;
    if (i < nStart)
      clr = colorStart;
    else if (i >= nSize - nEnd || nSteps <= 1)
      clr = colorFinish;
    else
      clr = _AfxMix(colorFinish, colorStart, (i - nStart) * 100 / (nSteps - 1));
    if (bHorz)
      m_dc.FillSolidRect(rect.left, rect.bottom - i - 1, rect.Width(), 1, clr);
    else
      m_dc.FillSolidRect(rect.left + i, rect.top, 1, rect.Height(), clr);
  }
}

/// Fills an area with a gradient at nAngle degrees: 0 runs left to right,
/// 90 bottom to top.
void CDrawingManager::FillGradient2(CRect rect, COLORREF colorStart, COLORREF colorFinish, int nAngle) {
  if (rect.IsRectEmpty()) return;
  nAngle %= 360;
  if (nAngle < 0) nAngle += 360;
  if (nAngle == 0 || nAngle == 180 || nAngle == 90 || nAngle == 270) {
    BOOL bSwap = nAngle == 180 || nAngle == 270;
    // FillGradient: bHorz runs bottom to top, !bHorz left to right.
    FillGradient(rect, bSwap ? colorFinish : colorStart, bSwap ? colorStart : colorFinish, nAngle == 90 || nAngle == 270);
    return;
  }
  // Any other angle: project each column and row on the direction.
  double a = nAngle * 3.14159265358979 / 180., dx = cos(a), dy = -sin(a);
  int cx = rect.Width(), cy = rect.Height();
  double p0 = min(0., dx * cx) + min(0., dy * cy), p1 = max(0., dx * cx) + max(0., dy * cy);
  DWORD* pBits = NULL;
  HBITMAP hbm = CreateBitmap_32(CSize(cx, -cy), (void**)&pBits);
  if (hbm == NULL) return;
  for (int y = 0; y < cy; y++)
    for (int x = 0; x < cx; x++) {
      int nPercent = (int)((dx * x + dy * y - p0) * 100. / (p1 - p0));
      pBits[y * cx + x] = _AfxRGBToDib(_AfxMix(colorFinish, colorStart, nPercent));
    }
  CDC dcMem;
  dcMem.CreateCompatibleDC(&m_dc);
  HGDIOBJ hOld = ::SelectObject(dcMem.m_hDC, hbm);
  m_dc.BitBlt(rect.left, rect.top, cx, cy, &dcMem, 0, 0, SRCCOPY);
  ::SelectObject(dcMem.m_hDC, hOld);
  ::DeleteObject(hbm);
}

/// Fills an area with two gradients: the first nPercentage of it with
/// the first pair, the rest with the second pair.
void CDrawingManager::Fill4ColorsGradient(CRect rect, COLORREF colorStart1, COLORREF colorFinish1,
                                          COLORREF colorStart2, COLORREF colorFinish2, BOOL bHorz, int nPercentage) {
  if (nPercentage < 0) nPercentage = 0;
  if (nPercentage > 100) nPercentage = 100;
  CRect rect1 = rect, rect2 = rect;
  if (bHorz) {
    rect1.bottom = rect.top + rect.Height() * nPercentage / 100;
    rect2.top = rect1.bottom;
  } else {
    rect1.right = rect.left + rect.Width() * nPercentage / 100;
    rect2.left = rect1.right;
  }
  FillGradient(rect1, colorStart1, colorFinish1, bHorz);
  FillGradient(rect2, colorStart2, colorFinish2, bHorz);
}

/// Draws a ring of nWidth pixels whose color runs around it from
/// colorStart (at nAngle degrees) to colorFinish, framed in colorBorder,
/// with the inside filled with clrFace when it is not (COLORREF)-1.
BOOL CDrawingManager::DrawGradientRing(CRect rect, COLORREF colorStart, COLORREF colorFinish, COLORREF colorBorder,
                                       int nAngle, int nWidth, COLORREF clrFace) {
  int cx = rect.Width(), cy = rect.Height();
  if (cx <= 0 || cy <= 0 || nWidth <= 0) return FALSE;
  DWORD* pBits = NULL;
  HBITMAP hbm = CreateBitmap_32(CSize(cx, -cy), (void**)&pBits);
  if (hbm == NULL) return FALSE;
  CDC dcMem;
  dcMem.CreateCompatibleDC(&m_dc);
  HGDIOBJ hOld = ::SelectObject(dcMem.m_hDC, hbm);
  dcMem.BitBlt(0, 0, cx, cy, &m_dc, rect.left, rect.top, SRCCOPY);
  ::GdiFlush();
  double rx = cx / 2., ry = cy / 2.;
  for (int y = 0; y < cy; y++)
    for (int x = 0; x < cx; x++) {
      double ex = (x + .5 - rx) / rx, ey = (y + .5 - ry) / ry, d = sqrt(ex * ex + ey * ey);
      double dIn = 1. - (double)nWidth / min(rx, ry);
      if (d > 1.) continue;
      if (d < dIn) {
        if (clrFace != (COLORREF)-1) pBits[y * cx + x] = _AfxRGBToDib(clrFace);
        continue;
      }
      // The angle around the ring sets the mix; the edges are the border.
      double a = atan2(-(y + .5 - ry), x + .5 - rx) * 180. / 3.14159265358979 - nAngle;
      while (a < 0.) a += 360.;
      int nPercent = (int)(fabs(180. - a) * 100. / 180.);
      COLORREF clr = _AfxMix(colorStart, colorFinish, nPercent);
      if (colorBorder != (COLORREF)-1 && (d > 1. - 1.5 / min(rx, ry) || d < dIn + 1.5 / min(rx, ry)))
        clr = colorBorder;
      pBits[y * cx + x] = _AfxRGBToDib(clr);
    }
  m_dc.BitBlt(rect.left, rect.top, cx, cy, &dcMem, 0, 0, SRCCOPY);
  ::SelectObject(dcMem.m_hDC, hOld);
  ::DeleteObject(hbm);
  return TRUE;
}

/// Draws a shadow nDepth pixels deep at the right and bottom of rect,
/// outside it. pBmpSaveBottom and pBmpSaveRight, when given, keep what
/// was under the shadow; when they already hold bitmaps, those are put
/// back instead (which removes the shadow).
BOOL CDrawingManager::DrawShadow(CRect rect, int nDepth, int iMinBrightness, int iMaxBrightness,
                                 CBitmap* pBmpSaveBottom, CBitmap* pBmpSaveRight, COLORREF clrBase,
                                 BOOL bRightShadow) {
  if (nDepth <= 0 || rect.IsRectEmpty()) return FALSE;
  CRect rectRight(rect.right, rect.top + nDepth, rect.right + nDepth, rect.bottom + nDepth);
  CRect rectBottom(rect.left + nDepth, rect.bottom, rect.right, rect.bottom + nDepth);
  if (!bRightShadow) {
    rectRight.OffsetRect(-rect.Width() - nDepth, 0);
    rectBottom.OffsetRect(-nDepth, 0);
  }
  CDC dcMem;
  dcMem.CreateCompatibleDC(&m_dc);
  // Puts back what the shadow covered.
  if (pBmpSaveBottom != NULL && pBmpSaveBottom->GetSafeHandle() != NULL && pBmpSaveRight != NULL &&
      pBmpSaveRight->GetSafeHandle() != NULL) {
    CBitmap* pOld = dcMem.SelectObject(pBmpSaveRight);
    m_dc.BitBlt(rectRight.left, rectRight.top, rectRight.Width(), rectRight.Height(), &dcMem, 0, 0, SRCCOPY);
    dcMem.SelectObject(pBmpSaveBottom);
    m_dc.BitBlt(rectBottom.left, rectBottom.top, rectBottom.Width(), rectBottom.Height(), &dcMem, 0, 0, SRCCOPY);
    dcMem.SelectObject(pOld);
    return TRUE;
  }
  // Keeps what the shadow will cover.
  if (pBmpSaveBottom != NULL && pBmpSaveRight != NULL) {
    pBmpSaveRight->CreateCompatibleBitmap(&m_dc, rectRight.Width(), rectRight.Height());
    pBmpSaveBottom->CreateCompatibleBitmap(&m_dc, rectBottom.Width(), rectBottom.Height());
    CBitmap* pOld = dcMem.SelectObject(pBmpSaveRight);
    dcMem.BitBlt(0, 0, rectRight.Width(), rectRight.Height(), &m_dc, rectRight.left, rectRight.top, SRCCOPY);
    dcMem.SelectObject(pBmpSaveBottom);
    dcMem.BitBlt(0, 0, rectBottom.Width(), rectBottom.Height(), &m_dc, rectBottom.left, rectBottom.top, SRCCOPY);
    dcMem.SelectObject(pOld);
  }
  // Each strip darkens toward the window, from iMaxBrightness at the
  // window's edge to iMinBrightness at the outer edge.
  for (int pass = 0; pass < 2; pass++) {
    CRect r = pass == 0 ? rectRight : rectBottom;
    int cx = r.Width(), cy = r.Height();
    COLORREF* pBits = NULL;
    HBITMAP hbm = CreateBitmap_32(CSize(cx, cy), (void**)&pBits);
    if (hbm == NULL) return FALSE;
    HGDIOBJ hOld = ::SelectObject(dcMem.m_hDC, hbm);
    dcMem.BitBlt(0, 0, cx, cy, &m_dc, r.left, r.top, SRCCOPY);
    ::GdiFlush();
    for (int y = 0; y < cy; y++)
      for (int x = 0; x < cx; x++) {
        int nDist = pass == 0 ? (bRightShadow ? x : nDepth - 1 - x) : y;
        int nPercent = iMaxBrightness + (iMinBrightness - iMaxBrightness) * nDist / nDepth;
        SetAlphaPixel(pBits, CRect(0, 0, cx, cy), x, y, nPercent, nDepth, clrBase, pass == 0);
      }
    m_dc.BitBlt(r.left, r.top, cx, cy, &dcMem, 0, 0, SRCCOPY);
    ::SelectObject(dcMem.m_hDC, hOld);
    ::DeleteObject(hbm);
  }
  return TRUE;
}

// ---------------------------------------------------------------------
// Lines and shapes

/// Draws a one-pixel line in clrLine.
void CDrawingManager::DrawLine(int x1, int y1, int x2, int y2, COLORREF clrLine) {
  if (clrLine == (COLORREF)-1) return;
  CPen pen(PS_SOLID, 1, clrLine);
  CPen* pOld = m_dc.SelectObject(&pen);
  m_dc.MoveTo(x1, y1);
  m_dc.LineTo(x2, y2);
  m_dc.SelectObject(pOld);
}

/// Draws a smooth line: each pixel along it is blended by how much of
/// it the line covers (Wu's method).
void CDrawingManager::DrawLineA(double x1, double y1, double x2, double y2, COLORREF clrLine) {
  if (clrLine == (COLORREF)-1) return;
  BOOL bSteep = fabs(y2 - y1) > fabs(x2 - x1);
  if (bSteep) {
    double t = x1; x1 = y1; y1 = t;
    t = x2; x2 = y2; y2 = t;
  }
  if (x1 > x2) {
    double t = x1; x1 = x2; x2 = t;
    t = y1; y1 = y2; y2 = t;
  }
  double dx = x2 - x1, gradient = dx == 0. ? 1. : (y2 - y1) / dx;
  auto plot = [&](int x, int y, double c) {
    int px = bSteep ? y : x, py = bSteep ? x : y;
    m_dc.SetPixel(px, py, _AfxMix(clrLine, m_dc.GetPixel(px, py), (int)(c * 100.)));
  };
  double y = y1;
  for (int x = (int)floor(x1 + .5); x <= (int)floor(x2 + .5); x++, y += gradient) {
    double f = y - floor(y);
    plot(x, (int)floor(y), 1. - f);
    plot(x, (int)floor(y) + 1, f);
  }
}

/// Draws an ellipse filled with clrFill and outlined in clrLine.
void CDrawingManager::DrawEllipse(const CRect& rect, COLORREF clrFill, COLORREF clrLine) {
  CBrush br(clrFill == (COLORREF)-1 ? RGB(0, 0, 0) : clrFill);
  CPen pen(clrLine == (COLORREF)-1 ? PS_NULL : PS_SOLID, 1, clrLine == (COLORREF)-1 ? 0 : clrLine);
  CBrush* pOldBr = clrFill == (COLORREF)-1 ? (CBrush*)m_dc.SelectStockObject(NULL_BRUSH) : m_dc.SelectObject(&br);
  CPen* pOldPen = m_dc.SelectObject(&pen);
  m_dc.Ellipse(rect);
  m_dc.SelectObject(pOldPen);
  m_dc.SelectObject(pOldBr);
}

/// Draws a rectangle filled with clrFill and framed in clrLine.
void CDrawingManager::DrawRect(const CRect& rect, COLORREF clrFill, COLORREF clrLine) {
  if (clrFill != (COLORREF)-1) m_dc.FillSolidRect(rect, clrFill);
  if (clrLine != (COLORREF)-1) {
    CBrush br(clrLine);
    m_dc.FrameRect(rect, &br);
  }
}

typedef BOOL(WINAPI* PFN_ALPHABLEND)(HDC, int, int, int, int, HDC, int, int, int, int, BLENDFUNCTION);

/// Copies an area with its alpha channel (premultiplied) blended over the
/// destination. msimg32 does the work where it is. Windows 95 and NT 4
/// do not have it, so there the pixels are blended here.
/// @param pDstDC  The destination.
/// @param rectDst The area to draw in. It must be as large as rectSrc
///                when msimg32 is not there.
/// @param pSrcDC  The source, with a 32-bit bitmap selected.
/// @param rectSrc The area to copy.
void CDrawingManager::DrawAlpha(CDC* pDstDC, const CRect& rectDst, CDC* pSrcDC, const CRect& rectSrc) {
  static PFN_ALPHABLEND s_pfn = NULL;
  static BOOL s_bLooked = FALSE;
  if (!s_bLooked) {
    HMODULE hMod = ::LoadLibraryA("msimg32.dll");
    if (hMod != NULL) s_pfn = (PFN_ALPHABLEND)(void*)::GetProcAddress(hMod, "AlphaBlend");
    s_bLooked = TRUE;
  }
  if (s_pfn != NULL) {
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    s_pfn(pDstDC->m_hDC, rectDst.left, rectDst.top, rectDst.Width(), rectDst.Height(), pSrcDC->m_hDC,
          rectSrc.left, rectSrc.top, rectSrc.Width(), rectSrc.Height(), bf);
    return;
  }

  // The fallback: read both areas as 32-bit pixels, blend, write back.
  int cx = min(rectDst.Width(), rectSrc.Width()), cy = min(rectDst.Height(), rectSrc.Height());
  if (cx <= 0 || cy <= 0) return;
  BITMAPINFO bmi;
  memset(&bmi, 0, sizeof(bmi));
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bmi.bmiHeader.biWidth = cx;
  bmi.bmiHeader.biHeight = -cy;
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 32;
  bmi.bmiHeader.biCompression = BI_RGB;
  DWORD* pSrc = NULL;
  DWORD* pDst = NULL;
  HBITMAP hSrc = ::CreateDIBSection(NULL, &bmi, DIB_RGB_COLORS, (void**)&pSrc, NULL, 0);
  HBITMAP hDst = ::CreateDIBSection(NULL, &bmi, DIB_RGB_COLORS, (void**)&pDst, NULL, 0);
  if (hSrc != NULL && hDst != NULL) {
    CDC dc;
    dc.CreateCompatibleDC(pDstDC);
    HGDIOBJ hOld = ::SelectObject(dc.m_hDC, hSrc);
    ::BitBlt(dc.m_hDC, 0, 0, cx, cy, pSrcDC->m_hDC, rectSrc.left, rectSrc.top, SRCCOPY);
    ::SelectObject(dc.m_hDC, hDst);
    ::BitBlt(dc.m_hDC, 0, 0, cx, cy, pDstDC->m_hDC, rectDst.left, rectDst.top, SRCCOPY);
    ::GdiFlush();
    for (int i = 0; i < cx * cy; i++) {
      // Premultiplied: dst = src + dst * (255 - alpha) / 255, per channel.
      DWORD s = pSrc[i], d = pDst[i];
      DWORD nInv = 255 - (s >> 24);
      DWORD r = 0;
      for (int nShift = 0; nShift < 24; nShift += 8)
        r |= min(255u, ((s >> nShift) & 0xFF) + ((d >> nShift) & 0xFF) * nInv / 255) << nShift;
      pDst[i] = r;
    }
    ::BitBlt(pDstDC->m_hDC, rectDst.left, rectDst.top, cx, cy, dc.m_hDC, 0, 0, SRCCOPY);
    ::SelectObject(dc.m_hDC, hOld);
  }
  if (hSrc != NULL) ::DeleteObject(hSrc);
  if (hDst != NULL) ::DeleteObject(hDst);
}

/// Draws dcSrc's content turned a quarter, clockwise or not, into
/// rectDest (whose width is the source's height).
void CDrawingManager::DrawRotated(CRect rectDest, CDC& dcSrc, BOOL bClockWise) {
  int cx = rectDest.Width(), cy = rectDest.Height();
  if (cx <= 0 || cy <= 0) return;
  // The source is cy wide and cx high.
  DWORD *pSrc = NULL, *pDst = NULL;
  HBITMAP hbmSrc = CreateBitmap_32(CSize(cy, -cx), (void**)&pSrc);
  HBITMAP hbmDst = CreateBitmap_32(CSize(cx, -cy), (void**)&pDst);
  if (hbmSrc == NULL || hbmDst == NULL) {
    if (hbmSrc != NULL) ::DeleteObject(hbmSrc);
    if (hbmDst != NULL) ::DeleteObject(hbmDst);
    return;
  }
  CDC dcMem;
  dcMem.CreateCompatibleDC(&m_dc);
  HGDIOBJ hOld = ::SelectObject(dcMem.m_hDC, hbmSrc);
  dcMem.BitBlt(0, 0, cy, cx, &dcSrc, 0, 0, SRCCOPY);
  ::GdiFlush();
  for (int y = 0; y < cx; y++)
    for (int x = 0; x < cy; x++) {
      int dx = bClockWise ? cx - 1 - y : y, dy = bClockWise ? x : cy - 1 - x;
      pDst[dy * cx + dx] = pSrc[y * cy + x];
    }
  ::SelectObject(dcMem.m_hDC, hbmDst);
  m_dc.BitBlt(rectDest.left, rectDest.top, cx, cy, &dcMem, 0, 0, SRCCOPY);
  ::SelectObject(dcMem.m_hDC, hOld);
  ::DeleteObject(hbmSrc);
  ::DeleteObject(hbmDst);
}
