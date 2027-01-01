// afxdrawmanager.h - CDrawingManager, the Feature Pack's drawing helpers
// on a device context: gradients, shadows, highlights, gray and mirrored
// areas, lines and shapes, and the color conversions (HSL, HSV) and mixes
// that the visual managers and the controls use.
//
// Hue values: RGBtoHSL and HLStoRGB_ONE use 0 to 1, RGBtoHSV, HSVtoRGB
// and HLStoRGB_TWO use 0 to 360. Other values are 0 to 1.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXDRAWMANAGER_H__
#define __AFXDRAWMANAGER_H__

#ifndef __AFXWIN_H__
#include <afxwin.h>
#endif

class CDrawingManager : public CObject {
public:
  CDrawingManager(CDC& dc);
  virtual ~CDrawingManager();

  // ----- Areas.
  BOOL DrawShadow(CRect rect, int nDepth, int iMinBrightness = 100, int iMaxBrightness = 50,
                  CBitmap* pBmpSaveBottom = NULL, CBitmap* pBmpSaveRight = NULL, COLORREF clrBase = (COLORREF)-1,
                  BOOL bRightShadow = TRUE);
  BOOL HighlightRect(CRect rect, int nPercentage = -1, COLORREF clrTransparent = (COLORREF)-1, int nTolerance = 0,
                     COLORREF clrBlend = (COLORREF)-1);
  BOOL GrayRect(CRect rect, int nPercentage = -1, COLORREF clrTransparent = (COLORREF)-1,
                COLORREF clrDisabled = (COLORREF)-1);
  void MirrorRect(CRect rect, BOOL bHorz = TRUE);
  void FillGradient(CRect rect, COLORREF colorStart, COLORREF colorFinish, BOOL bHorz = TRUE,
                    int nStartFlatPercentage = 0, int nEndFlatPercentage = 0);
  void FillGradient2(CRect rect, COLORREF colorStart, COLORREF colorFinish, int nAngle = 0);
  void Fill4ColorsGradient(CRect rect, COLORREF colorStart1, COLORREF colorFinish1, COLORREF colorStart2,
                           COLORREF colorFinish2, BOOL bHorz = TRUE, int nPercentage = 50);
  BOOL DrawGradientRing(CRect rect, COLORREF colorStart, COLORREF colorFinish, COLORREF colorBorder, int nAngle,
                        int nWidth, COLORREF clrFace = (COLORREF)-1);

  // ----- Lines and shapes. (COLORREF)-1 leaves out the fill or the line.
  void DrawLine(int x1, int y1, int x2, int y2, COLORREF clrLine);
  void DrawLineA(double x1, double y1, double x2, double y2, COLORREF clrLine);
  void DrawEllipse(const CRect& rect, COLORREF clrFill, COLORREF clrLine);
  void DrawRect(const CRect& rect, COLORREF clrFill, COLORREF clrLine);
  void DrawAlpha(CDC* pDstDC, const CRect& rectDst, CDC* pSrcDC, const CRect& rectSrc);
  void DrawRotated(CRect rectDest, CDC& dcSrc, BOOL bClockWise);

  // ----- 32-bit bitmaps.
  static HBITMAP AFXAPI CreateBitmap_32(const CSize& size, void** pBits);
  static HBITMAP AFXAPI CreateBitmap_32(HBITMAP bitmap, COLORREF clrTransparent = (COLORREF)-1);
  static HBITMAP AFXAPI PrepareShadowMask(int nDepth, COLORREF clrBase, int iMinBrightness = 0,
                                          int iMaxBrightness = 100);

  // ----- Pixels and colors.
  static COLORREF AFXAPI PixelAlpha(COLORREF srcPixel, int percent);
  static COLORREF AFXAPI PixelAlpha(COLORREF srcPixel, double percentR, double percentG, double percentB);
  static COLORREF AFXAPI PixelAlpha(COLORREF srcPixel, COLORREF dstPixel, int percent);
  static void AFXAPI SetAlphaPixel(COLORREF* pBits, CRect rect, int x, int y, int percent, int iShadowSize,
                                   COLORREF clrBase = (COLORREF)-1, BOOL bIsRight = TRUE);
  static void AFXAPI SetPixel(COLORREF* pBits, int cx, int cy, int x, int y, COLORREF color);
  static COLORREF AFXAPI SmartMixColors(COLORREF color1, COLORREF color2, double dblLumRatio = 1., int k1 = 1,
                                        int k2 = 1);
  static void AFXAPI RGBtoHSL(COLORREF rgb, double* H, double* S, double* L);
  static void AFXAPI RGBtoHSV(COLORREF rgb, double* H, double* S, double* V);
  static COLORREF AFXAPI HLStoRGB_ONE(double H, double L, double S);
  static COLORREF AFXAPI HLStoRGB_TWO(double H, double L, double S);
  static COLORREF AFXAPI HSVtoRGB(double H, double S, double V);
  static double AFXAPI HuetoRGB(double m1, double m2, double h);
  static BYTE AFXAPI HueToRGB(float rm1, float rm2, float rh);
  static COLORREF AFXAPI ColorMakeLighter(COLORREF color, double dblRatio = 0.1);
  static COLORREF AFXAPI ColorMakeDarker(COLORREF color, double dblRatio = 0.1);
  static COLORREF AFXAPI ColorMakePale(COLORREF color, double dblLum = .97);

protected:
  // Runs pfn over each pixel of rect, through a 32-bit copy of the area.
  // pfn gets the pixel as 0x00RRGGBB and returns the new one.
  typedef COLORREF (*PIXELPROC)(COLORREF clr, void* pData);
  BOOL _ForEachPixel(const CRect& rect, PIXELPROC pfn, void* pData);

  CDC& m_dc;
};

#endif  // __AFXDRAWMANAGER_H__
