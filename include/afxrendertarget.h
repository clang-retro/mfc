// afxrendertarget.h - the Direct2D classes (MFC 10): render targets
// (CHwndRenderTarget for a window, CDCRenderTarget for a DC,
// CBitmapRenderTarget), the resources they draw with (brushes, bitmaps,
// DirectWrite text formats and layouts, geometries, meshes, layers), the
// helper structures (CD2DPointF, CD2DRectF, ...), and _AFX_D2D_STATE,
// which keeps the Direct2D, DirectWrite and WIC factories.
//
// A window draws with Direct2D after CWnd::EnableD2DSupport: its
// WM_PAINT becomes AFX_WM_DRAW2D with the render target in the lParam.
// Direct2D is there from Windows 7 (and Vista with the platform update);
// before that, or where it cannot make a render target, the window paints
// with GDI as before.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXRENDERTARGET_H__
#define __AFXRENDERTARGET_H__

#ifndef __AFXWIN_H__
#include <afxwin.h>
#endif
#include <afxtempl.h>
#include <d2d1.h>
#include <d2d1helper.h>
#include <dwrite.h>
#include <wincodec.h>

class CRenderTarget;
class CHwndRenderTarget;
class CDCRenderTarget;
class CBitmapRenderTarget;
class CD2DPathGeometry;

// ---------------------------------------------------------------------
// The factories

class _AFX_D2D_STATE {
public:
  _AFX_D2D_STATE();
  virtual ~_AFX_D2D_STATE();

  // Makes the factories, once; FALSE without Direct2D.
  BOOL InitD2D(D2D1_FACTORY_TYPE d2dFactoryType = D2D1_FACTORY_TYPE_SINGLE_THREADED,
               DWRITE_FACTORY_TYPE writeFactoryType = DWRITE_FACTORY_TYPE_SHARED);
  void ReleaseD2DRefs();
  BOOL IsD2DInitialized() const { return m_bD2DInitialized; }
  // TRUE when the factories are the program's fallback (AfxSetD2DFallback).
  BOOL IsD2DFallback() const { return m_bFallback; }
  ID2D1Factory* GetDirect2dFactory();
  IDWriteFactory* GetWriteFactory();
  IWICImagingFactory* GetWICFactory();

protected:
  ID2D1Factory* m_pDirect2dFactory;
  IDWriteFactory* m_pWriteFactory;
  IWICImagingFactory* m_pWicFactory;
  HINSTANCE m_hinstD2DDLL;
  HINSTANCE m_hinstDWriteDLL;
  BOOL m_bD2DInitialized;
  BOOL m_bComInitialized;
  BOOL m_bFallback;
};

_AFX_D2D_STATE* AFXAPI AfxGetD2DState();

// A Direct2D and DirectWrite of the program's own (softgfx's, say) for
// where the system has none, or cannot make a render target (no
// Direct2D device): the same signatures as D2D1CreateFactory and
// DWriteCreateFactory. Set before the first window turns on Direct2D.
typedef HRESULT(WINAPI* PFN_AFX_D2D1CREATEFACTORY)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void**);
typedef HRESULT(WINAPI* PFN_AFX_DWRITECREATEFACTORY)(DWRITE_FACTORY_TYPE, REFIID, IUnknown**);
void AFXAPI AfxSetD2DFallback(PFN_AFX_D2D1CREATEFACTORY pfnD2D1CreateFactory,
                              PFN_AFX_DWRITECREATEFACTORY pfnDWriteCreateFactory);
// And a WIC of its own (softgfx's SgfxWICCreateImagingFactory) for
// where the system has none (Windows XP before SP3, Wine without
// windowscodecs): CD2DBitmap decodes images with it.
typedef HRESULT(WINAPI* PFN_AFX_WICCREATEIMAGINGFACTORY)(REFIID, void**);
void AFXAPI AfxSetWICFallback(PFN_AFX_WICCREATEIMAGINGFACTORY pfnWICCreateImagingFactory);

// AFX_WM_DRAW2D: lParam the CHwndRenderTarget (or CDCRenderTarget);
// nonzero if the window drew. AFX_WM_RECREATED2DRESOURCES: the render
// target was made again, and with it the resources.
extern UINT AFX_WM_DRAW2D;
extern UINT AFX_WM_RECREATED2DRESOURCES;

// ---------------------------------------------------------------------
// The helper structures

class CD2DPointF : public D2D1_POINT_2F {
public:
  CD2DPointF(const CPoint& pt) {
    x = (FLOAT)pt.x;
    y = (FLOAT)pt.y;
  }
  CD2DPointF(const D2D1_POINT_2F& pt) {
    x = pt.x;
    y = pt.y;
  }
  CD2DPointF(const D2D1_POINT_2F* pt) {
    x = pt != NULL ? pt->x : 0;
    y = pt != NULL ? pt->y : 0;
  }
  CD2DPointF(FLOAT fX = 0., FLOAT fY = 0.) {
    x = fX;
    y = fY;
  }
  operator CPoint() { return CPoint((LONG)x, (LONG)y); }
};

class CD2DPointU : public D2D1_POINT_2U {
public:
  CD2DPointU(const CPoint& pt) {
    x = (UINT32)pt.x;
    y = (UINT32)pt.y;
  }
  CD2DPointU(const D2D1_POINT_2U& pt) {
    x = pt.x;
    y = pt.y;
  }
  CD2DPointU(const D2D1_POINT_2U* pt) {
    x = pt != NULL ? pt->x : 0;
    y = pt != NULL ? pt->y : 0;
  }
  CD2DPointU(UINT32 uX = 0, UINT32 uY = 0) {
    x = uX;
    y = uY;
  }
  operator CPoint() { return CPoint((LONG)x, (LONG)y); }
};

class CD2DSizeF : public D2D1_SIZE_F {
public:
  CD2DSizeF(const CSize& size) {
    width = (FLOAT)size.cx;
    height = (FLOAT)size.cy;
  }
  CD2DSizeF(const D2D1_SIZE_F& size) {
    width = size.width;
    height = size.height;
  }
  CD2DSizeF(const D2D1_SIZE_F* size) {
    width = size != NULL ? size->width : 0;
    height = size != NULL ? size->height : 0;
  }
  CD2DSizeF(FLOAT cx = 0., FLOAT cy = 0.) {
    width = cx;
    height = cy;
  }
  BOOL IsNull() const { return width == 0 && height == 0; }
  operator CSize() { return CSize((LONG)width, (LONG)height); }
};

class CD2DSizeU : public D2D1_SIZE_U {
public:
  CD2DSizeU(const CSize& size) {
    width = (UINT32)size.cx;
    height = (UINT32)size.cy;
  }
  CD2DSizeU(const D2D1_SIZE_U& size) {
    width = size.width;
    height = size.height;
  }
  CD2DSizeU(const D2D1_SIZE_U* size) {
    width = size != NULL ? size->width : 0;
    height = size != NULL ? size->height : 0;
  }
  CD2DSizeU(UINT32 cx = 0, UINT32 cy = 0) {
    width = cx;
    height = cy;
  }
  BOOL IsNull() const { return width == 0 && height == 0; }
  operator CSize() { return CSize((LONG)width, (LONG)height); }
};

class CD2DRectF : public D2D1_RECT_F {
public:
  CD2DRectF(const CRect& rect) {
    left = (FLOAT)rect.left;
    top = (FLOAT)rect.top;
    right = (FLOAT)rect.right;
    bottom = (FLOAT)rect.bottom;
  }
  CD2DRectF(const D2D1_RECT_F& rect) {
    left = rect.left;
    top = rect.top;
    right = rect.right;
    bottom = rect.bottom;
  }
  CD2DRectF(const D2D1_RECT_F* rect) {
    left = rect != NULL ? rect->left : 0;
    top = rect != NULL ? rect->top : 0;
    right = rect != NULL ? rect->right : 0;
    bottom = rect != NULL ? rect->bottom : 0;
  }
  CD2DRectF(FLOAT fLeft = 0., FLOAT fTop = 0., FLOAT fRight = 0., FLOAT fBottom = 0.) {
    left = fLeft;
    top = fTop;
    right = fRight;
    bottom = fBottom;
  }
  BOOL IsNull() const { return left == 0 && top == 0 && right == 0 && bottom == 0; }
  operator CRect() { return CRect((LONG)left, (LONG)top, (LONG)right, (LONG)bottom); }
};

class CD2DRectU : public D2D1_RECT_U {
public:
  CD2DRectU(const CRect& rect) {
    left = (UINT32)rect.left;
    top = (UINT32)rect.top;
    right = (UINT32)rect.right;
    bottom = (UINT32)rect.bottom;
  }
  CD2DRectU(const D2D1_RECT_U& rect) {
    left = rect.left;
    top = rect.top;
    right = rect.right;
    bottom = rect.bottom;
  }
  CD2DRectU(const D2D1_RECT_U* rect) {
    left = rect != NULL ? rect->left : 0;
    top = rect != NULL ? rect->top : 0;
    right = rect != NULL ? rect->right : 0;
    bottom = rect != NULL ? rect->bottom : 0;
  }
  CD2DRectU(UINT32 uLeft = 0, UINT32 uTop = 0, UINT32 uRight = 0, UINT32 uBottom = 0) {
    left = uLeft;
    top = uTop;
    right = uRight;
    bottom = uBottom;
  }
  BOOL IsNull() const { return left == 0 && top == 0 && right == 0 && bottom == 0; }
  operator CRect() { return CRect((LONG)left, (LONG)top, (LONG)right, (LONG)bottom); }
};

class CD2DRoundedRect : public D2D1_ROUNDED_RECT {
public:
  CD2DRoundedRect(const CD2DRectF& rectIn, const CD2DSizeF& sizeRadius) {
    rect = rectIn;
    radiusX = sizeRadius.width;
    radiusY = sizeRadius.height;
  }
  CD2DRoundedRect(const D2D1_ROUNDED_RECT& rectIn) {
    rect = rectIn.rect;
    radiusX = rectIn.radiusX;
    radiusY = rectIn.radiusY;
  }
  CD2DRoundedRect(const D2D1_ROUNDED_RECT* rectIn) {
    rect = rectIn != NULL ? rectIn->rect : CD2DRectF();
    radiusX = rectIn != NULL ? rectIn->radiusX : 0;
    radiusY = rectIn != NULL ? rectIn->radiusY : 0;
  }
};

class CD2DEllipse : public D2D1_ELLIPSE {
public:
  CD2DEllipse(const CD2DRectF& rect) {
    point.x = (rect.left + rect.right) / 2;
    point.y = (rect.top + rect.bottom) / 2;
    radiusX = (rect.right - rect.left) / 2;
    radiusY = (rect.bottom - rect.top) / 2;
  }
  CD2DEllipse(const D2D1_ELLIPSE& ellipse) {
    point = ellipse.point;
    radiusX = ellipse.radiusX;
    radiusY = ellipse.radiusY;
  }
  CD2DEllipse(const D2D1_ELLIPSE* ellipse) {
    point = ellipse != NULL ? ellipse->point : CD2DPointF();
    radiusX = ellipse != NULL ? ellipse->radiusX : 0;
    radiusY = ellipse != NULL ? ellipse->radiusY : 0;
  }
  CD2DEllipse(const CD2DPointF& ptCenter, const CD2DSizeF& sizeRadius) {
    point = ptCenter;
    radiusX = sizeRadius.width;
    radiusY = sizeRadius.height;
  }
};

class CD2DBrushProperties : public D2D1_BRUSH_PROPERTIES {
public:
  CD2DBrushProperties(FLOAT opacity = 1.) {
    CommonInit();
    this->opacity = opacity;
  }
  CD2DBrushProperties(D2D1_MATRIX_3X2_F trans, FLOAT opacity = 1.) {
    this->opacity = opacity;
    transform = trans;
  }

protected:
  void CommonInit() {
    opacity = 1.;
    transform = D2D1::IdentityMatrix();
  }
};

// ---------------------------------------------------------------------
// Resources: made for a render target, made again with it.

class CD2DResource : public CObject {
  DECLARE_DYNAMIC(CD2DResource)
public:
  CD2DResource(CRenderTarget* pParentTarget, BOOL bAutoDestroy);
  virtual ~CD2DResource();

  virtual BOOL IsValid() const = 0;
  virtual HRESULT Create(CRenderTarget* pRenderTarget) = 0;
  virtual void Destroy() = 0;
  virtual HRESULT ReCreate(CRenderTarget* pRenderTarget);
  BOOL IsAutoDestroy() const { return m_bIsAutoDestroy; }

protected:
  BOOL m_bIsAutoDestroy;
  CRenderTarget* m_pParentTarget;
  friend class CRenderTarget;
};

class CD2DLayer : public CD2DResource {
  DECLARE_DYNAMIC(CD2DLayer)
public:
  CD2DLayer(CRenderTarget* pParentTarget, BOOL bAutoDestroy = TRUE);
  virtual ~CD2DLayer();
  ID2D1Layer* Get() { return m_pLayer; }
  operator ID2D1Layer*() { return m_pLayer; }
  void Attach(ID2D1Layer* pResource);
  ID2D1Layer* Detach();
  CD2DSizeF GetSize() const;
  virtual BOOL IsValid() const { return m_pLayer != NULL; }
  virtual HRESULT Create(CRenderTarget* pRenderTarget);
  virtual void Destroy();

protected:
  ID2D1Layer* m_pLayer;
};

class CD2DBitmap : public CD2DResource {
  DECLARE_DYNAMIC(CD2DBitmap)
public:
  // From a bitmap resource (lpszType NULL: an RT_BITMAP; else a PNG, JPEG,
  // ... of that type), a file, or a GDI bitmap; sizeDest 0 keeps its size.
  CD2DBitmap(CRenderTarget* pParentTarget, UINT uiResID, LPCTSTR lpszType = NULL,
             CD2DSizeU sizeDest = CD2DSizeU(0, 0), BOOL bAutoDestroy = TRUE);
  CD2DBitmap(CRenderTarget* pParentTarget, LPCTSTR lpszPath, CD2DSizeU sizeDest = CD2DSizeU(0, 0),
             BOOL bAutoDestroy = TRUE);
  CD2DBitmap(CRenderTarget* pParentTarget, HBITMAP hbmpSrc, CD2DSizeU sizeDest = CD2DSizeU(0, 0),
             BOOL bAutoDestroy = TRUE);
  virtual ~CD2DBitmap();

  ID2D1Bitmap* Get() { return m_pBitmap; }
  operator ID2D1Bitmap*() { return m_pBitmap; }
  void Attach(ID2D1Bitmap* pResource);
  ID2D1Bitmap* Detach();

  HRESULT CopyFromBitmap(const CD2DBitmap* pBitmap, const CD2DPointU* destPoint = NULL,
                         const CD2DRectU* srcRect = NULL);
  HRESULT CopyFromRenderTarget(const CRenderTarget* pRenderTarget, const CD2DPointU* destPoint = NULL,
                               const CD2DRectU* srcRect = NULL);
  HRESULT CopyFromMemory(const void* srcData, UINT32 pitch, const CD2DRectU* destRect = NULL);
  CD2DSizeF GetDPI() const;
  D2D1_PIXEL_FORMAT GetPixelFormat() const;
  CD2DSizeU GetPixelSize() const;
  CD2DSizeF GetSize() const;

  virtual BOOL IsValid() const { return m_pBitmap != NULL; }
  virtual HRESULT Create(CRenderTarget* pRenderTarget);
  virtual void Destroy();

protected:
  CD2DBitmap(CRenderTarget* pParentTarget, BOOL bAutoDestroy = TRUE);
  void CommonInit();

  ID2D1Bitmap* m_pBitmap;
  UINT m_uiResID;
  LPCTSTR m_lpszType;
  CString m_strPath;
  HBITMAP m_hBmpSrc;
  CD2DSizeU m_sizeDest;
  BOOL m_bAutoDestroyHBMP;
  friend class CBitmapRenderTarget;
};

class CD2DBrush : public CD2DResource {
  DECLARE_DYNAMIC(CD2DBrush)
public:
  CD2DBrush(CRenderTarget* pParentTarget, CD2DBrushProperties* pBrushProperties = NULL, BOOL bAutoDestroy = TRUE);
  virtual ~CD2DBrush();

  ID2D1Brush* Get() { return m_pBrush; }
  operator ID2D1Brush*() { return m_pBrush; }
  void Attach(ID2D1Brush* pResource);
  ID2D1Brush* Detach();
  void SetOpacity(FLOAT opacity);
  FLOAT GetOpacity() const;
  void SetTransform(const D2D1_MATRIX_3X2_F* transform);
  void GetTransform(D2D1_MATRIX_3X2_F* transform) const;

  virtual BOOL IsValid() const { return m_pBrush != NULL; }
  virtual void Destroy();

protected:
  ID2D1Brush* m_pBrush;
  CD2DBrushProperties* m_pBrushProperties;
};

class CD2DSolidColorBrush : public CD2DBrush {
  DECLARE_DYNAMIC(CD2DSolidColorBrush)
public:
  CD2DSolidColorBrush(CRenderTarget* pParentTarget, D2D1_COLOR_F color, CD2DBrushProperties* pBrushProperties = NULL,
                      BOOL bAutoDestroy = TRUE);
  CD2DSolidColorBrush(CRenderTarget* pParentTarget, COLORREF color, int nAlpha = 255,
                      CD2DBrushProperties* pBrushProperties = NULL, BOOL bAutoDestroy = TRUE);
  virtual ~CD2DSolidColorBrush();

  ID2D1SolidColorBrush* Get() { return m_pSolidColorBrush; }
  operator ID2D1SolidColorBrush*() { return m_pSolidColorBrush; }
  void Attach(ID2D1SolidColorBrush* pResource);
  ID2D1SolidColorBrush* Detach();
  void SetColor(D2D1_COLOR_F color);
  D2D1_COLOR_F GetColor() const;

  virtual HRESULT Create(CRenderTarget* pRenderTarget);
  virtual void Destroy();

protected:
  ID2D1SolidColorBrush* m_pSolidColorBrush;
  D2D1_COLOR_F m_colorSolid;
};

class CD2DGradientBrush : public CD2DBrush {
  DECLARE_DYNAMIC(CD2DGradientBrush)
public:
  CD2DGradientBrush(CRenderTarget* pParentTarget, const D2D1_GRADIENT_STOP* gradientStops, UINT gradientStopsCount,
                    D2D1_GAMMA colorInterpolationGamma = D2D1_GAMMA_2_2,
                    D2D1_EXTEND_MODE extendMode = D2D1_EXTEND_MODE_CLAMP,
                    CD2DBrushProperties* pBrushProperties = NULL, BOOL bAutoDestroy = TRUE);
  virtual ~CD2DGradientBrush();
  virtual void Destroy();

protected:
  HRESULT CreateGradientStops(CRenderTarget* pRenderTarget);
  CArray<D2D1_GRADIENT_STOP, D2D1_GRADIENT_STOP> m_arGradientStops;
  D2D1_GAMMA m_colorInterpolationGamma;
  D2D1_EXTEND_MODE m_extendMode;
  ID2D1GradientStopCollection* m_pGradientStops;
};

class CD2DLinearGradientBrush : public CD2DGradientBrush {
  DECLARE_DYNAMIC(CD2DLinearGradientBrush)
public:
  CD2DLinearGradientBrush(CRenderTarget* pParentTarget, const D2D1_GRADIENT_STOP* gradientStops,
                          UINT gradientStopsCount, D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES LinearGradientBrushProperties,
                          D2D1_GAMMA colorInterpolationGamma = D2D1_GAMMA_2_2,
                          D2D1_EXTEND_MODE extendMode = D2D1_EXTEND_MODE_CLAMP,
                          CD2DBrushProperties* pBrushProperties = NULL, BOOL bAutoDestroy = TRUE);
  virtual ~CD2DLinearGradientBrush();

  ID2D1LinearGradientBrush* Get() { return m_pLinearGradientBrush; }
  operator ID2D1LinearGradientBrush*() { return m_pLinearGradientBrush; }
  void Attach(ID2D1LinearGradientBrush* pResource);
  ID2D1LinearGradientBrush* Detach();
  void SetStartPoint(CD2DPointF point);
  void SetEndPoint(CD2DPointF point);
  CD2DPointF GetStartPoint() const;
  CD2DPointF GetEndPoint() const;

  virtual HRESULT Create(CRenderTarget* pRenderTarget);
  virtual void Destroy();

protected:
  ID2D1LinearGradientBrush* m_pLinearGradientBrush;
  D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES m_LinearGradientBrushProperties;
};

class CD2DRadialGradientBrush : public CD2DGradientBrush {
  DECLARE_DYNAMIC(CD2DRadialGradientBrush)
public:
  CD2DRadialGradientBrush(CRenderTarget* pParentTarget, const D2D1_GRADIENT_STOP* gradientStops,
                          UINT gradientStopsCount, D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES RadialGradientBrushProperties,
                          D2D1_GAMMA colorInterpolationGamma = D2D1_GAMMA_2_2,
                          D2D1_EXTEND_MODE extendMode = D2D1_EXTEND_MODE_CLAMP,
                          CD2DBrushProperties* pBrushProperties = NULL, BOOL bAutoDestroy = TRUE);
  virtual ~CD2DRadialGradientBrush();

  ID2D1RadialGradientBrush* Get() { return m_pRadialGradientBrush; }
  operator ID2D1RadialGradientBrush*() { return m_pRadialGradientBrush; }
  void Attach(ID2D1RadialGradientBrush* pResource);
  ID2D1RadialGradientBrush* Detach();
  void SetCenter(CD2DPointF point);
  CD2DPointF GetCenter() const;
  void SetGradientOriginOffset(CD2DPointF gradientOriginOffset);
  CD2DPointF GetGradientOriginOffset() const;
  void SetRadiusX(FLOAT radiusX);
  void SetRadiusY(FLOAT radiusY);
  FLOAT GetRadiusX() const;
  FLOAT GetRadiusY() const;

  virtual HRESULT Create(CRenderTarget* pRenderTarget);
  virtual void Destroy();

protected:
  ID2D1RadialGradientBrush* m_pRadialGradientBrush;
  D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES m_RadialGradientBrushProperties;
};

class CD2DBitmapBrush : public CD2DBrush {
  DECLARE_DYNAMIC(CD2DBitmapBrush)
public:
  CD2DBitmapBrush(CRenderTarget* pParentTarget, D2D1_BITMAP_BRUSH_PROPERTIES* pBitmapBrushProperties = NULL,
                  CD2DBrushProperties* pBrushProperties = NULL, BOOL bAutoDestroy = TRUE);
  CD2DBitmapBrush(CRenderTarget* pParentTarget, UINT uiResID, LPCTSTR lpszType = NULL,
                  CD2DSizeU sizeDest = CD2DSizeU(0, 0), D2D1_BITMAP_BRUSH_PROPERTIES* pBitmapBrushProperties = NULL,
                  CD2DBrushProperties* pBrushProperties = NULL, BOOL bAutoDestroy = TRUE);
  CD2DBitmapBrush(CRenderTarget* pParentTarget, LPCTSTR lpszImagePath, CD2DSizeU sizeDest = CD2DSizeU(0, 0),
                  D2D1_BITMAP_BRUSH_PROPERTIES* pBitmapBrushProperties = NULL,
                  CD2DBrushProperties* pBrushProperties = NULL, BOOL bAutoDestroy = TRUE);
  virtual ~CD2DBitmapBrush();

  ID2D1BitmapBrush* Get() { return m_pBitmapBrush; }
  operator ID2D1BitmapBrush*() { return m_pBitmapBrush; }
  void Attach(ID2D1BitmapBrush* pResource);
  ID2D1BitmapBrush* Detach();
  void SetBitmap(CD2DBitmap* pBitmap);
  CD2DBitmap* GetBitmap() { return m_pBitmap; }
  void SetExtendModeX(D2D1_EXTEND_MODE extendModeX);
  void SetExtendModeY(D2D1_EXTEND_MODE extendModeY);
  D2D1_EXTEND_MODE GetExtendModeX() const;
  D2D1_EXTEND_MODE GetExtendModeY() const;
  void SetInterpolationMode(D2D1_BITMAP_INTERPOLATION_MODE interpolationMode);
  D2D1_BITMAP_INTERPOLATION_MODE GetInterpolationMode() const;

  virtual HRESULT Create(CRenderTarget* pRenderTarget);
  virtual void Destroy();

protected:
  void CommonInit(D2D1_BITMAP_BRUSH_PROPERTIES* pBitmapBrushProperties);
  CD2DBitmap* m_pBitmap;
  ID2D1BitmapBrush* m_pBitmapBrush;
  D2D1_BITMAP_BRUSH_PROPERTIES* m_pBitmapBrushProperties;
  BOOL m_bOwnBitmap;  // m_pBitmap made by the brush, deleted with it
};

// DirectWrite text: made from the DirectWrite factory, not the target.
class CD2DTextFormat : public CD2DResource {
  DECLARE_DYNAMIC(CD2DTextFormat)
public:
  CD2DTextFormat(CRenderTarget* pParentTarget, const CString& strFontFamily, FLOAT fontSize,
                 DWRITE_FONT_WEIGHT fontWeight = DWRITE_FONT_WEIGHT_NORMAL,
                 DWRITE_FONT_STYLE fontStyle = DWRITE_FONT_STYLE_NORMAL,
                 DWRITE_FONT_STRETCH fontStretch = DWRITE_FONT_STRETCH_NORMAL, const CString& strFontLocale = _T(""),
                 IDWriteFontCollection* pFontCollection = NULL, BOOL bAutoDestroy = TRUE);
  virtual ~CD2DTextFormat();

  IDWriteTextFormat* Get() { return m_pTextFormat; }
  operator IDWriteTextFormat*() { return m_pTextFormat; }
  CString GetFontFamilyName() const;
  CString GetLocaleName() const;

  virtual BOOL IsValid() const { return m_pTextFormat != NULL; }
  virtual HRESULT Create(CRenderTarget*) { return S_OK; }
  virtual void Destroy();

protected:
  IDWriteTextFormat* m_pTextFormat;
};

class CD2DTextLayout : public CD2DResource {
  DECLARE_DYNAMIC(CD2DTextLayout)
public:
  CD2DTextLayout(CRenderTarget* pParentTarget, const CString& strText, CD2DTextFormat& textFormat,
                 const CD2DSizeF& sizeMax, BOOL bAutoDestroy = TRUE);
  virtual ~CD2DTextLayout();

  IDWriteTextLayout* Get() { return m_pTextLayout; }
  operator IDWriteTextLayout*() { return m_pTextLayout; }
  CString GetFontFamilyName(UINT32 currentPosition, DWRITE_TEXT_RANGE* textRange = NULL) const;
  CString GetLocaleName(UINT32 currentPosition, DWRITE_TEXT_RANGE* textRange = NULL) const;
  BOOL SetFontFamilyName(LPCWSTR pwzFontFamilyName, DWRITE_TEXT_RANGE textRange);
  BOOL SetLocaleName(LPCWSTR pwzLocaleName, DWRITE_TEXT_RANGE textRange);

  virtual BOOL IsValid() const { return m_pTextLayout != NULL; }
  virtual HRESULT Create(CRenderTarget*) { return S_OK; }
  virtual void Destroy();

protected:
  IDWriteTextLayout* m_pTextLayout;
};

// Geometries: made from the Direct2D factory, not the target.
class CD2DGeometry : public CD2DResource {
  DECLARE_DYNAMIC(CD2DGeometry)
public:
  CD2DGeometry(CRenderTarget* pParentTarget, BOOL bAutoDestroy = TRUE);
  virtual ~CD2DGeometry();

  ID2D1Geometry* Get() { return m_pGeometry; }
  operator ID2D1Geometry*() { return m_pGeometry; }
  void Attach(ID2D1Geometry* pResource);
  ID2D1Geometry* Detach();

  BOOL CombineWithGeometry(CD2DGeometry& inputGeometry, D2D1_COMBINE_MODE combineMode,
                           const D2D1_MATRIX_3X2_F& inputGeometryTransform,
                           ID2D1SimplifiedGeometrySink* geometrySink,
                           FLOAT flatteningTolerance = D2D1_DEFAULT_FLATTENING_TOLERANCE);
  D2D1_GEOMETRY_RELATION CompareWithGeometry(CD2DGeometry& inputGeometry,
                                             const D2D1_MATRIX_3X2_F& inputGeometryTransform,
                                             FLOAT flatteningTolerance = D2D1_DEFAULT_FLATTENING_TOLERANCE);
  BOOL ComputeArea(const D2D1_MATRIX_3X2_F& worldTransform, FLOAT& area,
                   FLOAT flatteningTolerance = D2D1_DEFAULT_FLATTENING_TOLERANCE);
  BOOL ComputeLength(const D2D1_MATRIX_3X2_F& worldTransform, FLOAT& length,
                     FLOAT flatteningTolerance = D2D1_DEFAULT_FLATTENING_TOLERANCE);
  BOOL ComputePointAtLength(FLOAT length, const D2D1_MATRIX_3X2_F& worldTransform, CD2DPointF& point,
                            CD2DPointF& unitTangentVector,
                            FLOAT flatteningTolerance = D2D1_DEFAULT_FLATTENING_TOLERANCE);
  BOOL FillContainsPoint(CD2DPointF point, const D2D1_MATRIX_3X2_F& worldTransform, BOOL* contains,
                         FLOAT flatteningTolerance = D2D1_DEFAULT_FLATTENING_TOLERANCE);
  BOOL StrokeContainsPoint(CD2DPointF point, FLOAT strokeWidth, ID2D1StrokeStyle* strokeStyle,
                           const D2D1_MATRIX_3X2_F& worldTransform, BOOL* contains,
                           FLOAT flatteningTolerance = D2D1_DEFAULT_FLATTENING_TOLERANCE);
  CD2DRectF GetBounds(const D2D1_MATRIX_3X2_F& worldTransform) const;
  CD2DRectF GetWidenedBounds(FLOAT strokeWidth, ID2D1StrokeStyle* strokeStyle,
                             const D2D1_MATRIX_3X2_F& worldTransform,
                             FLOAT flatteningTolerance = D2D1_DEFAULT_FLATTENING_TOLERANCE) const;
  BOOL Outline(const D2D1_MATRIX_3X2_F& worldTransform, ID2D1SimplifiedGeometrySink* geometrySink,
               FLOAT flatteningTolerance = D2D1_DEFAULT_FLATTENING_TOLERANCE);
  BOOL Simplify(D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F& worldTransform,
                ID2D1SimplifiedGeometrySink* geometrySink,
                FLOAT flatteningTolerance = D2D1_DEFAULT_FLATTENING_TOLERANCE);
  BOOL Tessellate(const D2D1_MATRIX_3X2_F& worldTransform, ID2D1TessellationSink* tessellationSink,
                  FLOAT flatteningTolerance = D2D1_DEFAULT_FLATTENING_TOLERANCE);
  BOOL Widen(FLOAT strokeWidth, ID2D1StrokeStyle* strokeStyle, const D2D1_MATRIX_3X2_F& worldTransform,
             ID2D1SimplifiedGeometrySink* geometrySink,
             FLOAT flatteningTolerance = D2D1_DEFAULT_FLATTENING_TOLERANCE);

  virtual BOOL IsValid() const { return m_pGeometry != NULL; }
  virtual HRESULT Create(CRenderTarget*) { return S_OK; }
  virtual void Destroy();

protected:
  ID2D1Geometry* m_pGeometry;
};

class CD2DPathGeometry : public CD2DGeometry {
  DECLARE_DYNAMIC(CD2DPathGeometry)
public:
  CD2DPathGeometry(CRenderTarget* pParentTarget, BOOL bAutoDestroy = TRUE);
  virtual ~CD2DPathGeometry();

  ID2D1GeometrySink* Open();
  BOOL Stream(ID2D1GeometrySink* geometrySink);
  int GetFigureCount() const;
  int GetSegmentCount() const;

  virtual HRESULT Create(CRenderTarget* pRenderTarget);
  virtual void Destroy();

protected:
  ID2D1PathGeometry* m_pPathGeometry;
};

class CD2DGeometrySink {
public:
  CD2DGeometrySink(CD2DPathGeometry& pathGeometry);
  virtual ~CD2DGeometrySink();

  BOOL IsValid() const { return m_pSink != NULL; }
  ID2D1GeometrySink* Get() { return m_pSink; }
  operator ID2D1GeometrySink*() { return m_pSink; }

  void BeginFigure(CD2DPointF startPoint, D2D1_FIGURE_BEGIN figureBegin);
  void EndFigure(D2D1_FIGURE_END figureEnd);
  void AddArc(const D2D1_ARC_SEGMENT& arc);
  void AddBezier(const D2D1_BEZIER_SEGMENT& bezier);
  void AddBeziers(const CArray<D2D1_BEZIER_SEGMENT, D2D1_BEZIER_SEGMENT>& beziers);
  void AddLine(CD2DPointF point);
  void AddLines(const CArray<CD2DPointF, CD2DPointF>& points);
  void AddQuadraticBezier(const D2D1_QUADRATIC_BEZIER_SEGMENT& bezier);
  void AddQuadraticBeziers(const CArray<D2D1_QUADRATIC_BEZIER_SEGMENT, D2D1_QUADRATIC_BEZIER_SEGMENT>& beziers);
  void SetFillMode(D2D1_FILL_MODE fillMode);
  void SetSegmentFlags(D2D1_PATH_SEGMENT vertexFlags);
  BOOL Close();

protected:
  ID2D1GeometrySink* m_pSink;
};

class CD2DMesh : public CD2DResource {
  DECLARE_DYNAMIC(CD2DMesh)
public:
  CD2DMesh(CRenderTarget* pParentTarget, BOOL bAutoDestroy = TRUE);
  virtual ~CD2DMesh();
  ID2D1Mesh* Get() { return m_pMesh; }
  operator ID2D1Mesh*() { return m_pMesh; }
  void Attach(ID2D1Mesh* pResource);
  ID2D1Mesh* Detach();
  ID2D1TessellationSink* Open();
  virtual BOOL IsValid() const { return m_pMesh != NULL; }
  virtual HRESULT Create(CRenderTarget* pRenderTarget);
  virtual void Destroy();

protected:
  ID2D1Mesh* m_pMesh;
};

// ---------------------------------------------------------------------
// Render targets

class CRenderTarget : public CObject {
  DECLARE_DYNAMIC(CRenderTarget)
public:
  CRenderTarget();
  virtual ~CRenderTarget();

  ID2D1RenderTarget* GetRenderTarget() { return m_pRenderTarget; }
  operator ID2D1RenderTarget*() { return m_pRenderTarget; }
  BOOL IsValid() const { return m_pRenderTarget != NULL; }
  void Attach(ID2D1RenderTarget* pRenderTarget);
  ID2D1RenderTarget* Detach();

  // Makes the resource if it is not there.
  BOOL VerifyResource(CD2DResource* pResource);

  void BeginDraw();
  HRESULT EndDraw();
  HRESULT Flush(D2D1_TAG* tag1 = NULL, D2D1_TAG* tag2 = NULL);
  void Clear(D2D1_COLOR_F color);

  void DrawLine(const CD2DPointF& ptFrom, const CD2DPointF& ptTo, CD2DBrush* pBrush, FLOAT fStrokeWidth = 1.0,
                ID2D1StrokeStyle* strokeStyle = NULL);
  void DrawRectangle(const CD2DRectF& rect, CD2DBrush* pBrush, FLOAT fStrokeWidth = 1.0,
                     ID2D1StrokeStyle* strokeStyle = NULL);
  void FillRectangle(const CD2DRectF& rect, CD2DBrush* pBrush);
  void DrawRoundedRectangle(const CD2DRoundedRect& rectRounded, CD2DBrush* pBrush, FLOAT fStrokeWidth = 1.0,
                            ID2D1StrokeStyle* strokeStyle = NULL);
  void FillRoundedRectangle(const CD2DRoundedRect& rectRounded, CD2DBrush* pBrush);
  void DrawEllipse(const CD2DEllipse& ellipse, CD2DBrush* pBrush, FLOAT fStrokeWidth = 1.0,
                   ID2D1StrokeStyle* strokeStyle = NULL);
  void FillEllipse(const CD2DEllipse& ellipse, CD2DBrush* pBrush);
  void DrawGeometry(CD2DGeometry* pGeometry, CD2DBrush* pBrush, FLOAT fStrokeWidth = 1.0,
                    ID2D1StrokeStyle* strokeStyle = NULL);
  void FillGeometry(CD2DGeometry* pGeometry, CD2DBrush* pBrush, CD2DBrush* pOpacityBrush = NULL);
  void FillMesh(CD2DMesh* pMesh, CD2DBrush* pBrush);
  void FillOpacityMask(CD2DBitmap* pOpacityMask, CD2DBrush* pBrush, D2D1_OPACITY_MASK_CONTENT content,
                       const CD2DRectF& rectDest, const CD2DRectF& rectSrc);
  void DrawBitmap(CD2DBitmap* pBitmap, const CD2DRectF& rectDest, float fOpacity = 1.0,
                  D2D1_BITMAP_INTERPOLATION_MODE interpolationMode = D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
                  const CD2DRectF* pRectSrc = NULL);
  void DrawText(const CString& strText, const CD2DRectF& rect, CD2DBrush* pForegroundBrush,
                CD2DTextFormat* textFormat = NULL, D2D1_DRAW_TEXT_OPTIONS options = D2D1_DRAW_TEXT_OPTIONS_NONE,
                DWRITE_MEASURING_MODE measuringMode = DWRITE_MEASURING_MODE_NATURAL);
  void DrawTextLayout(const CD2DPointF& ptOrigin, CD2DTextLayout* textLayout, CD2DBrush* pBrushForeground,
                      D2D1_DRAW_TEXT_OPTIONS options = D2D1_DRAW_TEXT_OPTIONS_NONE);
  void DrawGlyphRun(const CD2DPointF& ptBaseLineOrigin, const DWRITE_GLYPH_RUN& glyphRun,
                    CD2DBrush* pForegroundBrush,
                    DWRITE_MEASURING_MODE measuringMode = DWRITE_MEASURING_MODE_NATURAL);

  void PushAxisAlignedClip(const CD2DRectF& rectClip,
                           D2D1_ANTIALIAS_MODE mode = D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
  void PopAxisAlignedClip();
  void PushLayer(const D2D1_LAYER_PARAMETERS& layerParameters, CD2DLayer& layer);
  void PopLayer();
  void SaveDrawingState(ID2D1DrawingStateBlock& drawingStateBlock) const;
  void RestoreDrawingState(ID2D1DrawingStateBlock& drawingStateBlock);

  void SetTransform(const D2D1_MATRIX_3X2_F* transform);
  void SetTransform(const D2D1_MATRIX_3X2_F& transform);
  void GetTransform(D2D1_MATRIX_3X2_F* transform);
  void SetAntialiasMode(D2D1_ANTIALIAS_MODE antialiasMode);
  D2D1_ANTIALIAS_MODE GetAntialiasMode() const;
  void SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE textAntialiasMode);
  D2D1_TEXT_ANTIALIAS_MODE GetTextAntialiasMode() const;
  void SetTextRenderingParams(IDWriteRenderingParams* textRenderingParams = NULL);
  IDWriteRenderingParams* GetTextRenderingParams();
  void SetTags(D2D1_TAG tag1, D2D1_TAG tag2);
  void GetTags(D2D1_TAG* tag1 = NULL, D2D1_TAG* tag2 = NULL) const;
  void SetDpi(const CD2DSizeF& sizeDPI);
  CD2DSizeF GetDpi() const;
  CD2DSizeF GetSize() const;
  CD2DSizeU GetPixelSize() const;
  D2D1_PIXEL_FORMAT GetPixelFormat() const;
  UINT32 GetMaximumBitmapSize() const;
  BOOL IsSupported(const D2D1_RENDER_TARGET_PROPERTIES& renderTargetProperties) const;
  BOOL CreateCompatibleRenderTarget(CBitmapRenderTarget& bitmapTarget, CD2DSizeF sizeDesired = CD2DSizeF(0., 0.),
                                    CD2DSizeU sizeDesiredPixels = CD2DSizeU(0, 0),
                                    D2D1_PIXEL_FORMAT* desiredFormat = NULL,
                                    D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS options =
                                        D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE);

  static D2D1_COLOR_F COLORREF_TO_D2DCOLOR(COLORREF color, int nAlpha = 255);

  // The resources that are made for this target.
  CObList m_lstResources;

  // Lets the resources go (deletes the ones that delete themselves) and
  // the target with them.
  virtual BOOL Destroy(BOOL bDeleteResources = TRUE);
  // The resources made again, for a new target.
  void _ReCreateResources();
  // TRUE once a window's target could not be made (no Direct2D device):
  // the window paints with GDI.
  BOOL m_bCannotCreate;

protected:
  ID2D1RenderTarget* m_pRenderTarget;
  CD2DTextFormat* m_pTextFormatDefault;
  friend class CD2DResource;
};

class CHwndRenderTarget : public CRenderTarget {
  DECLARE_DYNAMIC(CHwndRenderTarget)
public:
  CHwndRenderTarget(HWND hwnd = NULL);
  virtual ~CHwndRenderTarget();

  BOOL Create(HWND hWnd);
  BOOL ReCreate(HWND hWnd);
  ID2D1HwndRenderTarget* GetHwndRenderTarget() { return m_pHwndRenderTarget; }
  operator ID2D1HwndRenderTarget*() { return m_pHwndRenderTarget; }
  void Attach(ID2D1HwndRenderTarget* pTarget);
  ID2D1HwndRenderTarget* Detach();
  HWND GetHwnd() const;
  D2D1_WINDOW_STATE CheckWindowState() const;
  BOOL Resize(const CD2DSizeU& size);
  virtual BOOL Destroy(BOOL bDeleteResources = TRUE);

protected:
  ID2D1HwndRenderTarget* m_pHwndRenderTarget;
};

class CDCRenderTarget : public CRenderTarget {
  DECLARE_DYNAMIC(CDCRenderTarget)
public:
  CDCRenderTarget();
  virtual ~CDCRenderTarget();

  BOOL Create(const D2D1_RENDER_TARGET_PROPERTIES& props);
  BOOL BindDC(const CDC& dc, const CRect& rect);
  ID2D1DCRenderTarget* GetDCRenderTarget() { return m_pDCRenderTarget; }
  operator ID2D1DCRenderTarget*() { return m_pDCRenderTarget; }
  void Attach(ID2D1DCRenderTarget* pTarget);
  ID2D1DCRenderTarget* Detach();
  virtual BOOL Destroy(BOOL bDeleteResources = TRUE);

protected:
  ID2D1DCRenderTarget* m_pDCRenderTarget;
};

class CBitmapRenderTarget : public CRenderTarget {
  DECLARE_DYNAMIC(CBitmapRenderTarget)
public:
  CBitmapRenderTarget();
  virtual ~CBitmapRenderTarget();

  BOOL GetBitmap(CD2DBitmap& bitmap);
  ID2D1BitmapRenderTarget* GetBitmapRenderTarget() { return m_pBitmapRenderTarget; }
  operator ID2D1BitmapRenderTarget*() { return m_pBitmapRenderTarget; }
  void Attach(ID2D1BitmapRenderTarget* pTarget);
  ID2D1BitmapRenderTarget* Detach();
  virtual BOOL Destroy(BOOL bDeleteResources = TRUE);

protected:
  ID2D1BitmapRenderTarget* m_pBitmapRenderTarget;
};

#endif  // __AFXRENDERTARGET_H__
