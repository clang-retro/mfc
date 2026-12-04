// d2d.cpp - the Direct2D classes (MFC 10): the factories, the resources
// (brushes, bitmaps, text formats and layouts, geometries, meshes,
// layers), the render targets, and a window's Direct2D painting
// (CWnd::EnableD2DSupport), which sends AFX_WM_DRAW2D in place of WM_PAINT.
//
// Direct2D and DirectWrite are loaded when they are first wanted, so a
// program that uses the library still starts where they are not there
// (Windows XP); there the window paints with GDI. A target that cannot be
// made (no Direct2D device) is the same.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <afxwin.h>

#if !defined(_AFX_WIN16) && !defined(_WINPORT)

#include <afxrendertarget.h>
#include "afximpl.h"

static const IID _afxIidD2D1Factory = {0x06152247, 0x6f50, 0x465a, {0x92, 0x45, 0x11, 0x8b, 0xfd, 0x3b, 0x60, 0x07}};
static const IID _afxIidDWriteFactory = {0xb859ee5a, 0xd838, 0x4b5b, {0xa2, 0xe8, 0x1a, 0xdc, 0x7d, 0x93, 0xdb, 0x48}};
static const CLSID _afxClsidWICImagingFactory = {0xcacaf262, 0x9370, 0x4615, {0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a}};
static const IID _afxIidWICImagingFactory = {0xec5ec8a9, 0xc395, 0x4314, {0x9c, 0x77, 0x54, 0xd7, 0xa9, 0x35, 0xff, 0x70}};
static const GUID _afxWICPixelFormat32bppPBGRA = {0x6fddc324, 0x4e03, 0x4bfe, {0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x10}};

// D2DERR_RECREATE_TARGET: the device went away; make the target again.
#define _AFX_D2DERR_RECREATE_TARGET ((HRESULT)0x8899000CL)

template <class T>
static void _AfxD2DRelease(T*& p) {
  if (p != NULL) {
    p->Release();
    p = NULL;
  }
}

UINT AFX_WM_DRAW2D = ::RegisterWindowMessage(_T("AFX_WM_DRAW2D"));
UINT AFX_WM_RECREATED2DRESOURCES = ::RegisterWindowMessage(_T("AFX_WM_RECREATED2DRESOURCES"));

// ---------------------------------------------------------------------
// _AFX_D2D_STATE

typedef PFN_AFX_D2D1CREATEFACTORY _AFX_PFN_D2D1CREATEFACTORY;
typedef PFN_AFX_DWRITECREATEFACTORY _AFX_PFN_DWRITECREATEFACTORY;

static _AFX_PFN_D2D1CREATEFACTORY _afxPfnD2DFallback = NULL;
static _AFX_PFN_DWRITECREATEFACTORY _afxPfnDWriteFallback = NULL;
static PFN_AFX_WICCREATEIMAGINGFACTORY _afxPfnWICFallback = NULL;

void AFXAPI AfxSetWICFallback(PFN_AFX_WICCREATEIMAGINGFACTORY pfnWICCreateImagingFactory) {
  _afxPfnWICFallback = pfnWICCreateImagingFactory;
}

void AFXAPI AfxSetD2DFallback(PFN_AFX_D2D1CREATEFACTORY pfnD2D1CreateFactory,
                              PFN_AFX_DWRITECREATEFACTORY pfnDWriteCreateFactory) {
  _afxPfnD2DFallback = pfnD2D1CreateFactory;
  _afxPfnDWriteFallback = pfnDWriteCreateFactory;
}

// Whether the factory can draw: a DC target, bound to a 1x1 bitmap,
// through one BeginDraw and EndDraw. Without a Direct2D device (Wine with
// no GPU) the target cannot be made.
static BOOL _AfxD2DFactoryCanDraw(ID2D1Factory* pFactory) {
  D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
      D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
  ID2D1DCRenderTarget* pTarget = NULL;
  if (FAILED(pFactory->CreateDCRenderTarget(&props, &pTarget)) || pTarget == NULL) return FALSE;
  BOOL bOK = FALSE;
  HDC hdcScreen = ::GetDC(NULL);
  HDC hdc = ::CreateCompatibleDC(hdcScreen);
  HBITMAP hbm = ::CreateCompatibleBitmap(hdcScreen, 1, 1);
  ::ReleaseDC(NULL, hdcScreen);
  if (hdc != NULL && hbm != NULL) {
    HGDIOBJ hOld = ::SelectObject(hdc, hbm);
    RECT rc = {0, 0, 1, 1};
    if (SUCCEEDED(pTarget->BindDC(hdc, &rc))) {
      pTarget->BeginDraw();
      bOK = SUCCEEDED(pTarget->EndDraw());
    }
    ::SelectObject(hdc, hOld);
  }
  if (hbm != NULL) ::DeleteObject(hbm);
  if (hdc != NULL) ::DeleteDC(hdc);
  pTarget->Release();
  return bOK;
}

_AFX_D2D_STATE::_AFX_D2D_STATE()
    : m_pDirect2dFactory(NULL), m_pWriteFactory(NULL), m_pWicFactory(NULL), m_hinstD2DDLL(NULL),
      m_hinstDWriteDLL(NULL), m_bD2DInitialized(FALSE), m_bComInitialized(FALSE), m_bFallback(FALSE) {}

_AFX_D2D_STATE::~_AFX_D2D_STATE() { ReleaseD2DRefs(); }

BOOL _AFX_D2D_STATE::InitD2D(D2D1_FACTORY_TYPE d2dFactoryType, DWRITE_FACTORY_TYPE writeFactoryType) {
  if (m_bD2DInitialized) return TRUE;
  // The system's Direct2D, if it can draw here.
  if (m_hinstD2DDLL == NULL) m_hinstD2DDLL = ::LoadLibraryA("d2d1.dll");
  if (m_hinstD2DDLL != NULL) {
    _AFX_PFN_D2D1CREATEFACTORY pfnD2D =
        (_AFX_PFN_D2D1CREATEFACTORY)(void*)::GetProcAddress(m_hinstD2DDLL, "D2D1CreateFactory");
    if (pfnD2D == NULL || FAILED(pfnD2D(d2dFactoryType, _afxIidD2D1Factory, NULL, (void**)&m_pDirect2dFactory)))
      m_pDirect2dFactory = NULL;
  }
  // Else the program's own: where there is no system Direct2D, or it
  // cannot draw here. If the program's cannot be made either, the
  // system's stays (its geometries and text still work).
  if (_afxPfnD2DFallback != NULL && (m_pDirect2dFactory == NULL || !_AfxD2DFactoryCanDraw(m_pDirect2dFactory))) {
    ID2D1Factory* pFallback = NULL;
    if (SUCCEEDED(_afxPfnD2DFallback(d2dFactoryType, _afxIidD2D1Factory, NULL, (void**)&pFallback)) &&
        pFallback != NULL) {
      TRACE(_T("Direct2D: using the program's fallback.\n"));
      _AfxD2DRelease(m_pDirect2dFactory);
      m_pDirect2dFactory = pFallback;
      m_bFallback = TRUE;
    }
  }
  if (m_pDirect2dFactory == NULL) return FALSE;
  // DirectWrite: with the program's Direct2D, the program's first (its
  // render targets know its text objects); else the system's. Without
  // either, only the text does not draw.
  if (m_bFallback && _afxPfnDWriteFallback != NULL &&
      FAILED(_afxPfnDWriteFallback(writeFactoryType, _afxIidDWriteFactory, (IUnknown**)&m_pWriteFactory)))
    m_pWriteFactory = NULL;
  if (m_pWriteFactory == NULL) {
    if (m_hinstDWriteDLL == NULL) m_hinstDWriteDLL = ::LoadLibraryA("dwrite.dll");
    if (m_hinstDWriteDLL != NULL) {
      _AFX_PFN_DWRITECREATEFACTORY pfnDWrite =
          (_AFX_PFN_DWRITECREATEFACTORY)(void*)::GetProcAddress(m_hinstDWriteDLL, "DWriteCreateFactory");
      if (pfnDWrite == NULL ||
          FAILED(pfnDWrite(writeFactoryType, _afxIidDWriteFactory, (IUnknown**)&m_pWriteFactory)))
        m_pWriteFactory = NULL;
    }
  }
  if (m_pWriteFactory == NULL && !m_bFallback && _afxPfnDWriteFallback != NULL &&
      FAILED(_afxPfnDWriteFallback(writeFactoryType, _afxIidDWriteFactory, (IUnknown**)&m_pWriteFactory)))
    m_pWriteFactory = NULL;
  HRESULT hr = ::CoCreateInstance(_afxClsidWICImagingFactory, NULL, CLSCTX_INPROC_SERVER, _afxIidWICImagingFactory,
                                  (void**)&m_pWicFactory);
  if (hr == CO_E_NOTINITIALIZED && SUCCEEDED(::CoInitialize(NULL))) {
    m_bComInitialized = TRUE;
    hr = ::CoCreateInstance(_afxClsidWICImagingFactory, NULL, CLSCTX_INPROC_SERVER, _afxIidWICImagingFactory,
                            (void**)&m_pWicFactory);
  }
  if (FAILED(hr)) m_pWicFactory = NULL;
  // Else the program's own WIC.
  if (m_pWicFactory == NULL && _afxPfnWICFallback != NULL &&
      FAILED(_afxPfnWICFallback(_afxIidWICImagingFactory, (void**)&m_pWicFactory)))
    m_pWicFactory = NULL;
  m_bD2DInitialized = TRUE;
  return TRUE;
}

void _AFX_D2D_STATE::ReleaseD2DRefs() {
  _AfxD2DRelease(m_pWicFactory);
  _AfxD2DRelease(m_pWriteFactory);
  _AfxD2DRelease(m_pDirect2dFactory);
  if (m_bComInitialized) {
    ::CoUninitialize();
    m_bComInitialized = FALSE;
  }
  // The libraries stay loaded: what a program still holds from them
  // would otherwise point nowhere.
  m_bD2DInitialized = FALSE;
  m_bFallback = FALSE;
}

ID2D1Factory* _AFX_D2D_STATE::GetDirect2dFactory() {
  InitD2D();
  return m_pDirect2dFactory;
}

IDWriteFactory* _AFX_D2D_STATE::GetWriteFactory() {
  InitD2D();
  return m_pWriteFactory;
}

IWICImagingFactory* _AFX_D2D_STATE::GetWICFactory() {
  InitD2D();
  return m_pWicFactory;
}

static _AFX_D2D_STATE* _afxD2DState = NULL;

_AFX_D2D_STATE* AFXAPI AfxGetD2DState() {
  if (_afxD2DState == NULL) _afxD2DState = new _AFX_D2D_STATE;
  return _afxD2DState;
}

// ---------------------------------------------------------------------
// CD2DResource

IMPLEMENT_DYNAMIC(CD2DResource, CObject)

// Geometries and DirectWrite text belong to the factories, not to a
// target: they stay when the target is made again.
static BOOL _AfxD2DIsTargetResource(CD2DResource* p) {
  return !p->IsKindOf(RUNTIME_CLASS(CD2DGeometry)) && !p->IsKindOf(RUNTIME_CLASS(CD2DTextFormat)) &&
         !p->IsKindOf(RUNTIME_CLASS(CD2DTextLayout));
}

CD2DResource::CD2DResource(CRenderTarget* pParentTarget, BOOL bAutoDestroy)
    : m_bIsAutoDestroy(bAutoDestroy), m_pParentTarget(pParentTarget) {
  if (m_pParentTarget != NULL) m_pParentTarget->m_lstResources.AddTail(this);
}

CD2DResource::~CD2DResource() {
  if (m_pParentTarget != NULL) {
    POSITION pos = m_pParentTarget->m_lstResources.Find(this);
    if (pos != NULL) m_pParentTarget->m_lstResources.RemoveAt(pos);
  }
}

HRESULT CD2DResource::ReCreate(CRenderTarget* pRenderTarget) {
  Destroy();
  return Create(pRenderTarget);
}

// ---------------------------------------------------------------------
// CD2DLayer

IMPLEMENT_DYNAMIC(CD2DLayer, CD2DResource)

CD2DLayer::CD2DLayer(CRenderTarget* pParentTarget, BOOL bAutoDestroy)
    : CD2DResource(pParentTarget, bAutoDestroy), m_pLayer(NULL) {}

CD2DLayer::~CD2DLayer() { Destroy(); }

void CD2DLayer::Attach(ID2D1Layer* pResource) {
  Destroy();
  m_pLayer = pResource;
}

ID2D1Layer* CD2DLayer::Detach() {
  ID2D1Layer* p = m_pLayer;
  m_pLayer = NULL;
  return p;
}

CD2DSizeF CD2DLayer::GetSize() const { return m_pLayer != NULL ? CD2DSizeF(m_pLayer->GetSize()) : CD2DSizeF(); }

HRESULT CD2DLayer::Create(CRenderTarget* pRenderTarget) {
  if (m_pLayer != NULL) return S_OK;
  if (pRenderTarget == NULL || pRenderTarget->GetRenderTarget() == NULL) return E_FAIL;
  return pRenderTarget->GetRenderTarget()->CreateLayer(NULL, &m_pLayer);
}

void CD2DLayer::Destroy() { _AfxD2DRelease(m_pLayer); }

// ---------------------------------------------------------------------
// CD2DBitmap

IMPLEMENT_DYNAMIC(CD2DBitmap, CD2DResource)

void CD2DBitmap::CommonInit() {
  m_pBitmap = NULL;
  m_uiResID = 0;
  m_lpszType = NULL;
  m_hBmpSrc = NULL;
  m_bAutoDestroyHBMP = FALSE;
}

CD2DBitmap::CD2DBitmap(CRenderTarget* pParentTarget, BOOL bAutoDestroy) : CD2DResource(pParentTarget, bAutoDestroy) {
  CommonInit();
}

CD2DBitmap::CD2DBitmap(CRenderTarget* pParentTarget, UINT uiResID, LPCTSTR lpszType, CD2DSizeU sizeDest,
                       BOOL bAutoDestroy)
    : CD2DResource(pParentTarget, bAutoDestroy) {
  CommonInit();
  m_uiResID = uiResID;
  m_lpszType = lpszType;
  m_sizeDest = sizeDest;
}

CD2DBitmap::CD2DBitmap(CRenderTarget* pParentTarget, LPCTSTR lpszPath, CD2DSizeU sizeDest, BOOL bAutoDestroy)
    : CD2DResource(pParentTarget, bAutoDestroy) {
  CommonInit();
  m_strPath = lpszPath;
  m_sizeDest = sizeDest;
}

CD2DBitmap::CD2DBitmap(CRenderTarget* pParentTarget, HBITMAP hbmpSrc, CD2DSizeU sizeDest, BOOL bAutoDestroy)
    : CD2DResource(pParentTarget, bAutoDestroy) {
  CommonInit();
  m_hBmpSrc = hbmpSrc;
  m_sizeDest = sizeDest;
}

CD2DBitmap::~CD2DBitmap() {
  Destroy();
  if (m_bAutoDestroyHBMP && m_hBmpSrc != NULL) ::DeleteObject(m_hBmpSrc);
}

void CD2DBitmap::Attach(ID2D1Bitmap* pResource) {
  Destroy();
  m_pBitmap = pResource;
}

ID2D1Bitmap* CD2DBitmap::Detach() {
  ID2D1Bitmap* p = m_pBitmap;
  m_pBitmap = NULL;
  return p;
}

HRESULT CD2DBitmap::CopyFromBitmap(const CD2DBitmap* pBitmap, const CD2DPointU* destPoint, const CD2DRectU* srcRect) {
  if (m_pBitmap == NULL || pBitmap == NULL || pBitmap->m_pBitmap == NULL) return E_FAIL;
  return m_pBitmap->CopyFromBitmap(destPoint, pBitmap->m_pBitmap, srcRect);
}

HRESULT CD2DBitmap::CopyFromRenderTarget(const CRenderTarget* pRenderTarget, const CD2DPointU* destPoint,
                                         const CD2DRectU* srcRect) {
  if (m_pBitmap == NULL || pRenderTarget == NULL) return E_FAIL;
  ID2D1RenderTarget* pTarget = const_cast<CRenderTarget*>(pRenderTarget)->GetRenderTarget();
  if (pTarget == NULL) return E_FAIL;
  return m_pBitmap->CopyFromRenderTarget(destPoint, pTarget, srcRect);
}

HRESULT CD2DBitmap::CopyFromMemory(const void* srcData, UINT32 pitch, const CD2DRectU* destRect) {
  if (m_pBitmap == NULL) return E_FAIL;
  return m_pBitmap->CopyFromMemory(destRect, srcData, pitch);
}

CD2DSizeF CD2DBitmap::GetDPI() const {
  FLOAT x = 0, y = 0;
  if (m_pBitmap != NULL) m_pBitmap->GetDpi(&x, &y);
  return CD2DSizeF(x, y);
}

D2D1_PIXEL_FORMAT CD2DBitmap::GetPixelFormat() const {
  if (m_pBitmap != NULL) return m_pBitmap->GetPixelFormat();
  D2D1_PIXEL_FORMAT fmt = {DXGI_FORMAT_UNKNOWN, D2D1_ALPHA_MODE_UNKNOWN};
  return fmt;
}

CD2DSizeU CD2DBitmap::GetPixelSize() const {
  return m_pBitmap != NULL ? CD2DSizeU(m_pBitmap->GetPixelSize()) : CD2DSizeU();
}

CD2DSizeF CD2DBitmap::GetSize() const { return m_pBitmap != NULL ? CD2DSizeF(m_pBitmap->GetSize()) : CD2DSizeF(); }

// The image as WIC has it: a GDI bitmap, or a file or resource decoded.
static IWICBitmapSource* _AfxD2DLoadImage(IWICImagingFactory* pWic, UINT uiResID, LPCTSTR lpszType,
                                          const CString& strPath, HBITMAP hBmpSrc) {
  if (hBmpSrc != NULL || (strPath.IsEmpty() && lpszType == NULL)) {
    HBITMAP hbmp = hBmpSrc;
    if (hbmp == NULL) {
      HINSTANCE hInst = AfxFindResourceHandle(MAKEINTRESOURCE(uiResID), RT_BITMAP);
      hbmp = (HBITMAP)::LoadImage(hInst, MAKEINTRESOURCE(uiResID), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
      if (hbmp == NULL) return NULL;
    }
    IWICBitmap* pWicBitmap = NULL;
    HRESULT hr = pWic->CreateBitmapFromHBITMAP(hbmp, NULL, WICBitmapIgnoreAlpha, &pWicBitmap);
    if (hbmp != hBmpSrc) ::DeleteObject(hbmp);
    return SUCCEEDED(hr) ? pWicBitmap : NULL;
  }
  IWICBitmapDecoder* pDecoder = NULL;
  if (!strPath.IsEmpty()) {
    CStringW strPathW(strPath);
    if (FAILED(pWic->CreateDecoderFromFilename(strPathW, NULL, GENERIC_READ, WICDecodeMetadataCacheOnLoad,
                                               &pDecoder)))
      return NULL;
  } else {
    HINSTANCE hInst = AfxFindResourceHandle(MAKEINTRESOURCE(uiResID), lpszType);
    HRSRC hRsrc = ::FindResource(hInst, MAKEINTRESOURCE(uiResID), lpszType);
    HGLOBAL hGlobal = hRsrc != NULL ? ::LoadResource(hInst, hRsrc) : NULL;
    void* pData = hGlobal != NULL ? ::LockResource(hGlobal) : NULL;
    if (pData == NULL) return NULL;
    IWICStream* pStream = NULL;
    if (FAILED(pWic->CreateStream(&pStream))) return NULL;
    HRESULT hr = pStream->InitializeFromMemory((BYTE*)pData, ::SizeofResource(hInst, hRsrc));
    if (SUCCEEDED(hr))
      hr = pWic->CreateDecoderFromStream(pStream, NULL, WICDecodeMetadataCacheOnLoad, &pDecoder);
    pStream->Release();
    if (FAILED(hr)) return NULL;
  }
  IWICBitmapFrameDecode* pFrame = NULL;
  HRESULT hr = pDecoder->GetFrame(0, &pFrame);
  pDecoder->Release();
  return SUCCEEDED(hr) ? pFrame : NULL;
}

// The destination size for an image of cx by cy: sizeDest, one side 0
// keeping the shape of the image; both 0, the image's own.
static void _AfxD2DDestSize(UINT cx, UINT cy, const CD2DSizeU& sizeDest, UINT& cxDest, UINT& cyDest) {
  cxDest = sizeDest.width;
  cyDest = sizeDest.height;
  if (cxDest == 0 && cyDest == 0) {
    cxDest = cx;
    cyDest = cy;
  }
  if (cxDest == 0 && cy != 0) cxDest = (UINT)((UINT64)cx * cyDest / cy);
  if (cyDest == 0 && cx != 0) cyDest = (UINT)((UINT64)cy * cxDest / cx);
}

// A GDI bitmap made a Direct2D bitmap without WIC: drawn (and stretched)
// into a 32-bit DIB, which becomes the bitmap's pixels. For a WIC that
// cannot take an HBITMAP, or none.
static HRESULT _AfxD2DBitmapFromHBITMAP(ID2D1RenderTarget* pTarget, HBITMAP hbmp, const CD2DSizeU& sizeDest,
                                        ID2D1Bitmap** ppBitmap) {
  BITMAP bm;
  if (::GetObject(hbmp, sizeof(bm), &bm) == 0 || bm.bmWidth <= 0 || bm.bmHeight == 0) return E_FAIL;
  UINT cx, cy;
  _AfxD2DDestSize((UINT)bm.bmWidth, (UINT)abs(bm.bmHeight), sizeDest, cx, cy);
  if (cx == 0 || cy == 0) return E_FAIL;
  BITMAPINFO bmi;
  memset(&bmi, 0, sizeof(bmi));
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bmi.bmiHeader.biWidth = (LONG)cx;
  bmi.bmiHeader.biHeight = -(LONG)cy;  // top-down, as Direct2D wants
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 32;
  bmi.bmiHeader.biCompression = BI_RGB;
  void* pBits = NULL;
  HBITMAP hdib = ::CreateDIBSection(NULL, &bmi, DIB_RGB_COLORS, &pBits, NULL, 0);
  if (hdib == NULL || pBits == NULL) return E_OUTOFMEMORY;
  HDC hdcSrc = ::CreateCompatibleDC(NULL), hdcDst = ::CreateCompatibleDC(NULL);
  HGDIOBJ hOldSrc = ::SelectObject(hdcSrc, hbmp), hOldDst = ::SelectObject(hdcDst, hdib);
  ::SetStretchBltMode(hdcDst, HALFTONE);
  ::SetBrushOrgEx(hdcDst, 0, 0, NULL);
  BOOL bOK = ::StretchBlt(hdcDst, 0, 0, (int)cx, (int)cy, hdcSrc, 0, 0, bm.bmWidth, abs(bm.bmHeight), SRCCOPY);
  ::GdiFlush();
  ::SelectObject(hdcSrc, hOldSrc);
  ::SelectObject(hdcDst, hOldDst);
  ::DeleteDC(hdcSrc);
  ::DeleteDC(hdcDst);
  HRESULT hr = E_FAIL;
  if (bOK) {
    // GDI leaves the alpha 0: opaque, as WICBitmapIgnoreAlpha would.
    BYTE* p = (BYTE*)pBits;
    for (UINT i = 0; i < cx * cy; i++) p[i * 4 + 3] = 0xFF;
    D2D1_BITMAP_PROPERTIES props =
        D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
    hr = pTarget->CreateBitmap(D2D1::SizeU(cx, cy), pBits, cx * 4, &props, ppBitmap);
  }
  ::DeleteObject(hdib);
  return hr;
}

HRESULT CD2DBitmap::Create(CRenderTarget* pRenderTarget) {
  if (m_pBitmap != NULL) return S_OK;
  if (pRenderTarget == NULL || pRenderTarget->GetRenderTarget() == NULL) return E_FAIL;
  // A bitmap that was attached, not loaded, has nothing to load again.
  if (m_uiResID == 0 && m_strPath.IsEmpty() && m_hBmpSrc == NULL) return E_FAIL;
  IWICImagingFactory* pWic = AfxGetD2DState()->GetWICFactory();
  IWICBitmapSource* pSource =
      pWic != NULL ? _AfxD2DLoadImage(pWic, m_uiResID, m_lpszType, m_strPath, m_hBmpSrc) : NULL;
  if (pSource == NULL) {
    // A GDI bitmap still loads without WIC.
    if (m_hBmpSrc == NULL && !(m_strPath.IsEmpty() && m_lpszType == NULL)) return E_FAIL;
    HBITMAP hbmp = m_hBmpSrc;
    if (hbmp == NULL) {
      HINSTANCE hInst = AfxFindResourceHandle(MAKEINTRESOURCE(m_uiResID), RT_BITMAP);
      hbmp = (HBITMAP)::LoadImage(hInst, MAKEINTRESOURCE(m_uiResID), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
      if (hbmp == NULL) return E_FAIL;
    }
    HRESULT hr = _AfxD2DBitmapFromHBITMAP(pRenderTarget->GetRenderTarget(), hbmp, m_sizeDest, &m_pBitmap);
    if (hbmp != m_hBmpSrc) ::DeleteObject(hbmp);
    if (FAILED(hr)) m_pBitmap = NULL;
    return hr;
  }
  HRESULT hr = S_OK;
  if (!m_sizeDest.IsNull()) {
    UINT cx = 0, cy = 0, cxDest, cyDest;
    pSource->GetSize(&cx, &cy);
    _AfxD2DDestSize(cx, cy, m_sizeDest, cxDest, cyDest);
    IWICBitmapScaler* pScaler = NULL;
    hr = pWic->CreateBitmapScaler(&pScaler);
    if (SUCCEEDED(hr)) hr = pScaler->Initialize(pSource, cxDest, cyDest, WICBitmapInterpolationModeCubic);
    pSource->Release();
    if (FAILED(hr)) {
      if (pScaler != NULL) pScaler->Release();
      return hr;
    }
    pSource = pScaler;
  }
  IWICFormatConverter* pConverter = NULL;
  hr = pWic->CreateFormatConverter(&pConverter);
  if (SUCCEEDED(hr))
    hr = pConverter->Initialize(pSource, _afxWICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, NULL, 0.f,
                                WICBitmapPaletteTypeMedianCut);
  if (SUCCEEDED(hr)) hr = pRenderTarget->GetRenderTarget()->CreateBitmapFromWicBitmap(pConverter, NULL, &m_pBitmap);
  if (pConverter != NULL) pConverter->Release();
  pSource->Release();
  if (FAILED(hr)) m_pBitmap = NULL;
  return hr;
}

void CD2DBitmap::Destroy() { _AfxD2DRelease(m_pBitmap); }

// ---------------------------------------------------------------------
// Brushes. A typed brush holds its interface; m_pBrush is the same
// object, with a reference of its own.

IMPLEMENT_DYNAMIC(CD2DBrush, CD2DResource)

CD2DBrush::CD2DBrush(CRenderTarget* pParentTarget, CD2DBrushProperties* pBrushProperties, BOOL bAutoDestroy)
    : CD2DResource(pParentTarget, bAutoDestroy), m_pBrush(NULL),
      m_pBrushProperties(pBrushProperties != NULL ? new CD2DBrushProperties(*pBrushProperties) : NULL) {}

CD2DBrush::~CD2DBrush() {
  Destroy();
  delete m_pBrushProperties;
}

void CD2DBrush::Attach(ID2D1Brush* pResource) {
  Destroy();
  m_pBrush = pResource;
}

ID2D1Brush* CD2DBrush::Detach() {
  ID2D1Brush* p = m_pBrush;
  m_pBrush = NULL;
  return p;
}

void CD2DBrush::SetOpacity(FLOAT opacity) {
  if (m_pBrushProperties == NULL) m_pBrushProperties = new CD2DBrushProperties;
  m_pBrushProperties->opacity = opacity;
  if (m_pBrush != NULL) m_pBrush->SetOpacity(opacity);
}

FLOAT CD2DBrush::GetOpacity() const {
  if (m_pBrush != NULL) return m_pBrush->GetOpacity();
  return m_pBrushProperties != NULL ? m_pBrushProperties->opacity : 1.f;
}

void CD2DBrush::SetTransform(const D2D1_MATRIX_3X2_F* transform) {
  if (transform == NULL) return;
  if (m_pBrushProperties == NULL) m_pBrushProperties = new CD2DBrushProperties;
  m_pBrushProperties->transform = *transform;
  if (m_pBrush != NULL) m_pBrush->SetTransform(transform);
}

void CD2DBrush::GetTransform(D2D1_MATRIX_3X2_F* transform) const {
  if (transform == NULL) return;
  if (m_pBrush != NULL)
    m_pBrush->GetTransform(transform);
  else
    *transform = m_pBrushProperties != NULL ? m_pBrushProperties->transform : D2D1::IdentityMatrix();
}

void CD2DBrush::Destroy() { _AfxD2DRelease(m_pBrush); }

// Keeps a typed brush in m_pBrush too.
#define _AFX_D2D_SET_BRUSH(p)  \
  do {                         \
    _AfxD2DRelease(m_pBrush);  \
    m_pBrush = (p);            \
    if (m_pBrush != NULL)      \
      m_pBrush->AddRef();      \
  } while (0)

IMPLEMENT_DYNAMIC(CD2DSolidColorBrush, CD2DBrush)

CD2DSolidColorBrush::CD2DSolidColorBrush(CRenderTarget* pParentTarget, D2D1_COLOR_F color,
                                         CD2DBrushProperties* pBrushProperties, BOOL bAutoDestroy)
    : CD2DBrush(pParentTarget, pBrushProperties, bAutoDestroy), m_pSolidColorBrush(NULL), m_colorSolid(color) {}

CD2DSolidColorBrush::CD2DSolidColorBrush(CRenderTarget* pParentTarget, COLORREF color, int nAlpha,
                                         CD2DBrushProperties* pBrushProperties, BOOL bAutoDestroy)
    : CD2DBrush(pParentTarget, pBrushProperties, bAutoDestroy), m_pSolidColorBrush(NULL),
      m_colorSolid(CRenderTarget::COLORREF_TO_D2DCOLOR(color, nAlpha)) {}

CD2DSolidColorBrush::~CD2DSolidColorBrush() { Destroy(); }

void CD2DSolidColorBrush::Attach(ID2D1SolidColorBrush* pResource) {
  Destroy();
  m_pSolidColorBrush = pResource;
  _AFX_D2D_SET_BRUSH(pResource);
}

ID2D1SolidColorBrush* CD2DSolidColorBrush::Detach() {
  ID2D1SolidColorBrush* p = m_pSolidColorBrush;
  m_pSolidColorBrush = NULL;
  _AfxD2DRelease(m_pBrush);
  return p;
}

void CD2DSolidColorBrush::SetColor(D2D1_COLOR_F color) {
  m_colorSolid = color;
  if (m_pSolidColorBrush != NULL) m_pSolidColorBrush->SetColor(&color);
}

D2D1_COLOR_F CD2DSolidColorBrush::GetColor() const {
  return m_pSolidColorBrush != NULL ? m_pSolidColorBrush->GetColor() : m_colorSolid;
}

HRESULT CD2DSolidColorBrush::Create(CRenderTarget* pRenderTarget) {
  if (m_pSolidColorBrush != NULL) return S_OK;
  if (pRenderTarget == NULL || pRenderTarget->GetRenderTarget() == NULL) return E_FAIL;
  HRESULT hr =
      pRenderTarget->GetRenderTarget()->CreateSolidColorBrush(&m_colorSolid, m_pBrushProperties, &m_pSolidColorBrush);
  if (FAILED(hr)) m_pSolidColorBrush = NULL;
  _AFX_D2D_SET_BRUSH(m_pSolidColorBrush);
  return hr;
}

void CD2DSolidColorBrush::Destroy() {
  _AfxD2DRelease(m_pSolidColorBrush);
  CD2DBrush::Destroy();
}

IMPLEMENT_DYNAMIC(CD2DGradientBrush, CD2DBrush)

CD2DGradientBrush::CD2DGradientBrush(CRenderTarget* pParentTarget, const D2D1_GRADIENT_STOP* gradientStops,
                                     UINT gradientStopsCount, D2D1_GAMMA colorInterpolationGamma,
                                     D2D1_EXTEND_MODE extendMode, CD2DBrushProperties* pBrushProperties,
                                     BOOL bAutoDestroy)
    : CD2DBrush(pParentTarget, pBrushProperties, bAutoDestroy), m_colorInterpolationGamma(colorInterpolationGamma),
      m_extendMode(extendMode), m_pGradientStops(NULL) {
  for (UINT i = 0; gradientStops != NULL && i < gradientStopsCount; i++) m_arGradientStops.Add(gradientStops[i]);
}

CD2DGradientBrush::~CD2DGradientBrush() { Destroy(); }

HRESULT CD2DGradientBrush::CreateGradientStops(CRenderTarget* pRenderTarget) {
  _AfxD2DRelease(m_pGradientStops);
  if (pRenderTarget == NULL || pRenderTarget->GetRenderTarget() == NULL) return E_FAIL;
  HRESULT hr = pRenderTarget->GetRenderTarget()->CreateGradientStopCollection(
      m_arGradientStops.GetData(), (UINT)m_arGradientStops.GetSize(), m_colorInterpolationGamma, m_extendMode,
      &m_pGradientStops);
  if (FAILED(hr)) m_pGradientStops = NULL;
  return hr;
}

void CD2DGradientBrush::Destroy() {
  _AfxD2DRelease(m_pGradientStops);
  CD2DBrush::Destroy();
}

IMPLEMENT_DYNAMIC(CD2DLinearGradientBrush, CD2DGradientBrush)

CD2DLinearGradientBrush::CD2DLinearGradientBrush(CRenderTarget* pParentTarget, const D2D1_GRADIENT_STOP* gradientStops,
                                                 UINT gradientStopsCount,
                                                 D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES LinearGradientBrushProperties,
                                                 D2D1_GAMMA colorInterpolationGamma, D2D1_EXTEND_MODE extendMode,
                                                 CD2DBrushProperties* pBrushProperties, BOOL bAutoDestroy)
    : CD2DGradientBrush(pParentTarget, gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode,
                        pBrushProperties, bAutoDestroy),
      m_pLinearGradientBrush(NULL), m_LinearGradientBrushProperties(LinearGradientBrushProperties) {}

CD2DLinearGradientBrush::~CD2DLinearGradientBrush() { Destroy(); }

void CD2DLinearGradientBrush::Attach(ID2D1LinearGradientBrush* pResource) {
  Destroy();
  m_pLinearGradientBrush = pResource;
  _AFX_D2D_SET_BRUSH(pResource);
}

ID2D1LinearGradientBrush* CD2DLinearGradientBrush::Detach() {
  ID2D1LinearGradientBrush* p = m_pLinearGradientBrush;
  m_pLinearGradientBrush = NULL;
  _AfxD2DRelease(m_pBrush);
  return p;
}

void CD2DLinearGradientBrush::SetStartPoint(CD2DPointF point) {
  m_LinearGradientBrushProperties.startPoint = point;
  if (m_pLinearGradientBrush != NULL) m_pLinearGradientBrush->SetStartPoint(point);
}

void CD2DLinearGradientBrush::SetEndPoint(CD2DPointF point) {
  m_LinearGradientBrushProperties.endPoint = point;
  if (m_pLinearGradientBrush != NULL) m_pLinearGradientBrush->SetEndPoint(point);
}

CD2DPointF CD2DLinearGradientBrush::GetStartPoint() const {
  return m_pLinearGradientBrush != NULL ? CD2DPointF(m_pLinearGradientBrush->GetStartPoint())
                                        : CD2DPointF(m_LinearGradientBrushProperties.startPoint);
}

CD2DPointF CD2DLinearGradientBrush::GetEndPoint() const {
  return m_pLinearGradientBrush != NULL ? CD2DPointF(m_pLinearGradientBrush->GetEndPoint())
                                        : CD2DPointF(m_LinearGradientBrushProperties.endPoint);
}

HRESULT CD2DLinearGradientBrush::Create(CRenderTarget* pRenderTarget) {
  if (m_pLinearGradientBrush != NULL) return S_OK;
  HRESULT hr = CreateGradientStops(pRenderTarget);
  if (FAILED(hr)) return hr;
  hr = pRenderTarget->GetRenderTarget()->CreateLinearGradientBrush(&m_LinearGradientBrushProperties,
                                                                    m_pBrushProperties, m_pGradientStops,
                                                                    &m_pLinearGradientBrush);
  if (FAILED(hr)) m_pLinearGradientBrush = NULL;
  _AFX_D2D_SET_BRUSH(m_pLinearGradientBrush);
  return hr;
}

void CD2DLinearGradientBrush::Destroy() {
  _AfxD2DRelease(m_pLinearGradientBrush);
  CD2DGradientBrush::Destroy();
}

IMPLEMENT_DYNAMIC(CD2DRadialGradientBrush, CD2DGradientBrush)

CD2DRadialGradientBrush::CD2DRadialGradientBrush(CRenderTarget* pParentTarget, const D2D1_GRADIENT_STOP* gradientStops,
                                                 UINT gradientStopsCount,
                                                 D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES RadialGradientBrushProperties,
                                                 D2D1_GAMMA colorInterpolationGamma, D2D1_EXTEND_MODE extendMode,
                                                 CD2DBrushProperties* pBrushProperties, BOOL bAutoDestroy)
    : CD2DGradientBrush(pParentTarget, gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode,
                        pBrushProperties, bAutoDestroy),
      m_pRadialGradientBrush(NULL), m_RadialGradientBrushProperties(RadialGradientBrushProperties) {}

CD2DRadialGradientBrush::~CD2DRadialGradientBrush() { Destroy(); }

void CD2DRadialGradientBrush::Attach(ID2D1RadialGradientBrush* pResource) {
  Destroy();
  m_pRadialGradientBrush = pResource;
  _AFX_D2D_SET_BRUSH(pResource);
}

ID2D1RadialGradientBrush* CD2DRadialGradientBrush::Detach() {
  ID2D1RadialGradientBrush* p = m_pRadialGradientBrush;
  m_pRadialGradientBrush = NULL;
  _AfxD2DRelease(m_pBrush);
  return p;
}

void CD2DRadialGradientBrush::SetCenter(CD2DPointF point) {
  m_RadialGradientBrushProperties.center = point;
  if (m_pRadialGradientBrush != NULL) m_pRadialGradientBrush->SetCenter(point);
}

CD2DPointF CD2DRadialGradientBrush::GetCenter() const {
  return m_pRadialGradientBrush != NULL ? CD2DPointF(m_pRadialGradientBrush->GetCenter())
                                        : CD2DPointF(m_RadialGradientBrushProperties.center);
}

void CD2DRadialGradientBrush::SetGradientOriginOffset(CD2DPointF gradientOriginOffset) {
  m_RadialGradientBrushProperties.gradientOriginOffset = gradientOriginOffset;
  if (m_pRadialGradientBrush != NULL) m_pRadialGradientBrush->SetGradientOriginOffset(gradientOriginOffset);
}

CD2DPointF CD2DRadialGradientBrush::GetGradientOriginOffset() const {
  return m_pRadialGradientBrush != NULL ? CD2DPointF(m_pRadialGradientBrush->GetGradientOriginOffset())
                                        : CD2DPointF(m_RadialGradientBrushProperties.gradientOriginOffset);
}

void CD2DRadialGradientBrush::SetRadiusX(FLOAT radiusX) {
  m_RadialGradientBrushProperties.radiusX = radiusX;
  if (m_pRadialGradientBrush != NULL) m_pRadialGradientBrush->SetRadiusX(radiusX);
}

void CD2DRadialGradientBrush::SetRadiusY(FLOAT radiusY) {
  m_RadialGradientBrushProperties.radiusY = radiusY;
  if (m_pRadialGradientBrush != NULL) m_pRadialGradientBrush->SetRadiusY(radiusY);
}

FLOAT CD2DRadialGradientBrush::GetRadiusX() const {
  return m_pRadialGradientBrush != NULL ? m_pRadialGradientBrush->GetRadiusX()
                                        : m_RadialGradientBrushProperties.radiusX;
}

FLOAT CD2DRadialGradientBrush::GetRadiusY() const {
  return m_pRadialGradientBrush != NULL ? m_pRadialGradientBrush->GetRadiusY()
                                        : m_RadialGradientBrushProperties.radiusY;
}

HRESULT CD2DRadialGradientBrush::Create(CRenderTarget* pRenderTarget) {
  if (m_pRadialGradientBrush != NULL) return S_OK;
  HRESULT hr = CreateGradientStops(pRenderTarget);
  if (FAILED(hr)) return hr;
  hr = pRenderTarget->GetRenderTarget()->CreateRadialGradientBrush(&m_RadialGradientBrushProperties,
                                                                    m_pBrushProperties, m_pGradientStops,
                                                                    &m_pRadialGradientBrush);
  if (FAILED(hr)) m_pRadialGradientBrush = NULL;
  _AFX_D2D_SET_BRUSH(m_pRadialGradientBrush);
  return hr;
}

void CD2DRadialGradientBrush::Destroy() {
  _AfxD2DRelease(m_pRadialGradientBrush);
  CD2DGradientBrush::Destroy();
}

IMPLEMENT_DYNAMIC(CD2DBitmapBrush, CD2DBrush)

void CD2DBitmapBrush::CommonInit(D2D1_BITMAP_BRUSH_PROPERTIES* pBitmapBrushProperties) {
  m_pBitmapBrush = NULL;
  m_pBitmap = NULL;
  m_bOwnBitmap = FALSE;
  m_pBitmapBrushProperties = new D2D1_BITMAP_BRUSH_PROPERTIES;
  if (pBitmapBrushProperties != NULL) {
    *m_pBitmapBrushProperties = *pBitmapBrushProperties;
  } else {
    m_pBitmapBrushProperties->extendModeX = D2D1_EXTEND_MODE_CLAMP;
    m_pBitmapBrushProperties->extendModeY = D2D1_EXTEND_MODE_CLAMP;
    m_pBitmapBrushProperties->interpolationMode = D2D1_BITMAP_INTERPOLATION_MODE_LINEAR;
  }
}

CD2DBitmapBrush::CD2DBitmapBrush(CRenderTarget* pParentTarget, D2D1_BITMAP_BRUSH_PROPERTIES* pBitmapBrushProperties,
                                 CD2DBrushProperties* pBrushProperties, BOOL bAutoDestroy)
    : CD2DBrush(pParentTarget, pBrushProperties, bAutoDestroy) {
  CommonInit(pBitmapBrushProperties);
}

// The brush's own bitmap is not deleted by the target; the brush deletes
// it.
CD2DBitmapBrush::CD2DBitmapBrush(CRenderTarget* pParentTarget, UINT uiResID, LPCTSTR lpszType, CD2DSizeU sizeDest,
                                 D2D1_BITMAP_BRUSH_PROPERTIES* pBitmapBrushProperties,
                                 CD2DBrushProperties* pBrushProperties, BOOL bAutoDestroy)
    : CD2DBrush(pParentTarget, pBrushProperties, bAutoDestroy) {
  CommonInit(pBitmapBrushProperties);
  m_pBitmap = new CD2DBitmap(pParentTarget, uiResID, lpszType, sizeDest, FALSE);
  m_bOwnBitmap = TRUE;
}

CD2DBitmapBrush::CD2DBitmapBrush(CRenderTarget* pParentTarget, LPCTSTR lpszImagePath, CD2DSizeU sizeDest,
                                 D2D1_BITMAP_BRUSH_PROPERTIES* pBitmapBrushProperties,
                                 CD2DBrushProperties* pBrushProperties, BOOL bAutoDestroy)
    : CD2DBrush(pParentTarget, pBrushProperties, bAutoDestroy) {
  CommonInit(pBitmapBrushProperties);
  m_pBitmap = new CD2DBitmap(pParentTarget, lpszImagePath, sizeDest, FALSE);
  m_bOwnBitmap = TRUE;
}

CD2DBitmapBrush::~CD2DBitmapBrush() {
  Destroy();
  if (m_bOwnBitmap) delete m_pBitmap;
  delete m_pBitmapBrushProperties;
}

void CD2DBitmapBrush::Attach(ID2D1BitmapBrush* pResource) {
  Destroy();
  m_pBitmapBrush = pResource;
  _AFX_D2D_SET_BRUSH(pResource);
}

ID2D1BitmapBrush* CD2DBitmapBrush::Detach() {
  ID2D1BitmapBrush* p = m_pBitmapBrush;
  m_pBitmapBrush = NULL;
  _AfxD2DRelease(m_pBrush);
  return p;
}

void CD2DBitmapBrush::SetBitmap(CD2DBitmap* pBitmap) {
  if (pBitmap == m_pBitmap) return;
  if (m_bOwnBitmap) delete m_pBitmap;
  m_pBitmap = pBitmap;
  m_bOwnBitmap = FALSE;
  if (m_pBitmapBrush != NULL) {
    if (m_pBitmap != NULL && m_pParentTarget != NULL) m_pParentTarget->VerifyResource(m_pBitmap);
    m_pBitmapBrush->SetBitmap(m_pBitmap != NULL ? m_pBitmap->Get() : NULL);
  }
}

void CD2DBitmapBrush::SetExtendModeX(D2D1_EXTEND_MODE extendModeX) {
  m_pBitmapBrushProperties->extendModeX = extendModeX;
  if (m_pBitmapBrush != NULL) m_pBitmapBrush->SetExtendModeX(extendModeX);
}

void CD2DBitmapBrush::SetExtendModeY(D2D1_EXTEND_MODE extendModeY) {
  m_pBitmapBrushProperties->extendModeY = extendModeY;
  if (m_pBitmapBrush != NULL) m_pBitmapBrush->SetExtendModeY(extendModeY);
}

D2D1_EXTEND_MODE CD2DBitmapBrush::GetExtendModeX() const { return m_pBitmapBrushProperties->extendModeX; }

D2D1_EXTEND_MODE CD2DBitmapBrush::GetExtendModeY() const { return m_pBitmapBrushProperties->extendModeY; }

void CD2DBitmapBrush::SetInterpolationMode(D2D1_BITMAP_INTERPOLATION_MODE interpolationMode) {
  m_pBitmapBrushProperties->interpolationMode = interpolationMode;
  if (m_pBitmapBrush != NULL) m_pBitmapBrush->SetInterpolationMode(interpolationMode);
}

D2D1_BITMAP_INTERPOLATION_MODE CD2DBitmapBrush::GetInterpolationMode() const {
  return m_pBitmapBrushProperties->interpolationMode;
}

HRESULT CD2DBitmapBrush::Create(CRenderTarget* pRenderTarget) {
  if (m_pBitmapBrush != NULL) return S_OK;
  if (pRenderTarget == NULL || pRenderTarget->GetRenderTarget() == NULL) return E_FAIL;
  ID2D1Bitmap* pBitmap = NULL;
  if (m_pBitmap != NULL) {
    if (!m_pBitmap->IsValid()) m_pBitmap->Create(pRenderTarget);
    pBitmap = m_pBitmap->Get();
  }
  HRESULT hr = pRenderTarget->GetRenderTarget()->CreateBitmapBrush(pBitmap, m_pBitmapBrushProperties,
                                                                    m_pBrushProperties, &m_pBitmapBrush);
  if (FAILED(hr)) m_pBitmapBrush = NULL;
  _AFX_D2D_SET_BRUSH(m_pBitmapBrush);
  return hr;
}

void CD2DBitmapBrush::Destroy() {
  _AfxD2DRelease(m_pBitmapBrush);
  CD2DBrush::Destroy();
}

// ---------------------------------------------------------------------
// DirectWrite text

IMPLEMENT_DYNAMIC(CD2DTextFormat, CD2DResource)

CD2DTextFormat::CD2DTextFormat(CRenderTarget* pParentTarget, const CString& strFontFamily, FLOAT fontSize,
                               DWRITE_FONT_WEIGHT fontWeight, DWRITE_FONT_STYLE fontStyle,
                               DWRITE_FONT_STRETCH fontStretch, const CString& strFontLocale,
                               IDWriteFontCollection* pFontCollection, BOOL bAutoDestroy)
    : CD2DResource(pParentTarget, bAutoDestroy), m_pTextFormat(NULL) {
  IDWriteFactory* pFactory = AfxGetD2DState()->GetWriteFactory();
  if (pFactory == NULL) return;
  CStringW strFamilyW(strFontFamily), strLocaleW(strFontLocale);
  if (FAILED(pFactory->CreateTextFormat(strFamilyW, pFontCollection, fontWeight, fontStyle, fontStretch, fontSize,
                                        strLocaleW, &m_pTextFormat)))
    m_pTextFormat = NULL;
}

CD2DTextFormat::~CD2DTextFormat() { Destroy(); }

CString CD2DTextFormat::GetFontFamilyName() const {
  if (m_pTextFormat == NULL) return CString();
  UINT32 n = m_pTextFormat->GetFontFamilyNameLength() + 1;
  CStringW str;
  HRESULT hr = m_pTextFormat->GetFontFamilyName(str.GetBuffer(n), n);
  str.ReleaseBuffer();
  return SUCCEEDED(hr) ? CString(str) : CString();
}

CString CD2DTextFormat::GetLocaleName() const {
  if (m_pTextFormat == NULL) return CString();
  UINT32 n = m_pTextFormat->GetLocaleNameLength() + 1;
  CStringW str;
  HRESULT hr = m_pTextFormat->GetLocaleName(str.GetBuffer(n), n);
  str.ReleaseBuffer();
  return SUCCEEDED(hr) ? CString(str) : CString();
}

void CD2DTextFormat::Destroy() { _AfxD2DRelease(m_pTextFormat); }

IMPLEMENT_DYNAMIC(CD2DTextLayout, CD2DResource)

CD2DTextLayout::CD2DTextLayout(CRenderTarget* pParentTarget, const CString& strText, CD2DTextFormat& textFormat,
                               const CD2DSizeF& sizeMax, BOOL bAutoDestroy)
    : CD2DResource(pParentTarget, bAutoDestroy), m_pTextLayout(NULL) {
  IDWriteFactory* pFactory = AfxGetD2DState()->GetWriteFactory();
  if (pFactory == NULL || textFormat.Get() == NULL) return;
  CStringW strW(strText);
  if (FAILED(pFactory->CreateTextLayout(strW, (UINT32)strW.GetLength(), textFormat.Get(), sizeMax.width,
                                        sizeMax.height, &m_pTextLayout)))
    m_pTextLayout = NULL;
}

CD2DTextLayout::~CD2DTextLayout() { Destroy(); }

CString CD2DTextLayout::GetFontFamilyName(UINT32 currentPosition, DWRITE_TEXT_RANGE* textRange) const {
  if (m_pTextLayout == NULL) return CString();
  UINT32 n = 0;
  if (FAILED(m_pTextLayout->GetFontFamilyNameLength(currentPosition, &n, NULL))) return CString();
  CStringW str;
  HRESULT hr = m_pTextLayout->GetFontFamilyName(currentPosition, str.GetBuffer(n + 1), n + 1, textRange);
  str.ReleaseBuffer();
  return SUCCEEDED(hr) ? CString(str) : CString();
}

CString CD2DTextLayout::GetLocaleName(UINT32 currentPosition, DWRITE_TEXT_RANGE* textRange) const {
  if (m_pTextLayout == NULL) return CString();
  UINT32 n = 0;
  if (FAILED(m_pTextLayout->GetLocaleNameLength(currentPosition, &n, NULL))) return CString();
  CStringW str;
  HRESULT hr = m_pTextLayout->GetLocaleName(currentPosition, str.GetBuffer(n + 1), n + 1, textRange);
  str.ReleaseBuffer();
  return SUCCEEDED(hr) ? CString(str) : CString();
}

BOOL CD2DTextLayout::SetFontFamilyName(LPCWSTR pwzFontFamilyName, DWRITE_TEXT_RANGE textRange) {
  return m_pTextLayout != NULL && SUCCEEDED(m_pTextLayout->SetFontFamilyName(pwzFontFamilyName, textRange));
}

BOOL CD2DTextLayout::SetLocaleName(LPCWSTR pwzLocaleName, DWRITE_TEXT_RANGE textRange) {
  return m_pTextLayout != NULL && SUCCEEDED(m_pTextLayout->SetLocaleName(pwzLocaleName, textRange));
}

void CD2DTextLayout::Destroy() { _AfxD2DRelease(m_pTextLayout); }

// ---------------------------------------------------------------------
// Geometries

IMPLEMENT_DYNAMIC(CD2DGeometry, CD2DResource)

CD2DGeometry::CD2DGeometry(CRenderTarget* pParentTarget, BOOL bAutoDestroy)
    : CD2DResource(pParentTarget, bAutoDestroy), m_pGeometry(NULL) {}

CD2DGeometry::~CD2DGeometry() { Destroy(); }

void CD2DGeometry::Attach(ID2D1Geometry* pResource) {
  Destroy();
  m_pGeometry = pResource;
}

ID2D1Geometry* CD2DGeometry::Detach() {
  ID2D1Geometry* p = m_pGeometry;
  m_pGeometry = NULL;
  return p;
}

BOOL CD2DGeometry::CombineWithGeometry(CD2DGeometry& inputGeometry, D2D1_COMBINE_MODE combineMode,
                                       const D2D1_MATRIX_3X2_F& inputGeometryTransform,
                                       ID2D1SimplifiedGeometrySink* geometrySink, FLOAT flatteningTolerance) {
  return m_pGeometry != NULL && inputGeometry.Get() != NULL &&
         SUCCEEDED(m_pGeometry->CombineWithGeometry(inputGeometry.Get(), combineMode, &inputGeometryTransform,
                                                    flatteningTolerance, geometrySink));
}

D2D1_GEOMETRY_RELATION CD2DGeometry::CompareWithGeometry(CD2DGeometry& inputGeometry,
                                                         const D2D1_MATRIX_3X2_F& inputGeometryTransform,
                                                         FLOAT flatteningTolerance) {
  D2D1_GEOMETRY_RELATION relation = D2D1_GEOMETRY_RELATION_UNKNOWN;
  if (m_pGeometry != NULL && inputGeometry.Get() != NULL)
    m_pGeometry->CompareWithGeometry(inputGeometry.Get(), &inputGeometryTransform, flatteningTolerance, &relation);
  return relation;
}

BOOL CD2DGeometry::ComputeArea(const D2D1_MATRIX_3X2_F& worldTransform, FLOAT& area, FLOAT flatteningTolerance) {
  return m_pGeometry != NULL && SUCCEEDED(m_pGeometry->ComputeArea(&worldTransform, flatteningTolerance, &area));
}

BOOL CD2DGeometry::ComputeLength(const D2D1_MATRIX_3X2_F& worldTransform, FLOAT& length, FLOAT flatteningTolerance) {
  return m_pGeometry != NULL && SUCCEEDED(m_pGeometry->ComputeLength(&worldTransform, flatteningTolerance, &length));
}

BOOL CD2DGeometry::ComputePointAtLength(FLOAT length, const D2D1_MATRIX_3X2_F& worldTransform, CD2DPointF& point,
                                        CD2DPointF& unitTangentVector, FLOAT flatteningTolerance) {
  return m_pGeometry != NULL && SUCCEEDED(m_pGeometry->ComputePointAtLength(length, &worldTransform,
                                                                            flatteningTolerance, &point,
                                                                            &unitTangentVector));
}

BOOL CD2DGeometry::FillContainsPoint(CD2DPointF point, const D2D1_MATRIX_3X2_F& worldTransform, BOOL* contains,
                                     FLOAT flatteningTolerance) {
  return m_pGeometry != NULL && contains != NULL &&
         SUCCEEDED(m_pGeometry->FillContainsPoint(point, &worldTransform, flatteningTolerance, contains));
}

BOOL CD2DGeometry::StrokeContainsPoint(CD2DPointF point, FLOAT strokeWidth, ID2D1StrokeStyle* strokeStyle,
                                       const D2D1_MATRIX_3X2_F& worldTransform, BOOL* contains,
                                       FLOAT flatteningTolerance) {
  return m_pGeometry != NULL && contains != NULL &&
         SUCCEEDED(m_pGeometry->StrokeContainsPoint(point, strokeWidth, strokeStyle, &worldTransform,
                                                    flatteningTolerance, contains));
}

CD2DRectF CD2DGeometry::GetBounds(const D2D1_MATRIX_3X2_F& worldTransform) const {
  CD2DRectF rect;
  if (m_pGeometry != NULL) m_pGeometry->GetBounds(&worldTransform, &rect);
  return rect;
}

CD2DRectF CD2DGeometry::GetWidenedBounds(FLOAT strokeWidth, ID2D1StrokeStyle* strokeStyle,
                                         const D2D1_MATRIX_3X2_F& worldTransform, FLOAT flatteningTolerance) const {
  CD2DRectF rect;
  if (m_pGeometry != NULL)
    m_pGeometry->GetWidenedBounds(strokeWidth, strokeStyle, &worldTransform, flatteningTolerance, &rect);
  return rect;
}

BOOL CD2DGeometry::Outline(const D2D1_MATRIX_3X2_F& worldTransform, ID2D1SimplifiedGeometrySink* geometrySink,
                           FLOAT flatteningTolerance) {
  return m_pGeometry != NULL && SUCCEEDED(m_pGeometry->Outline(&worldTransform, flatteningTolerance, geometrySink));
}

BOOL CD2DGeometry::Simplify(D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption,
                            const D2D1_MATRIX_3X2_F& worldTransform, ID2D1SimplifiedGeometrySink* geometrySink,
                            FLOAT flatteningTolerance) {
  return m_pGeometry != NULL && SUCCEEDED(m_pGeometry->Simplify(simplificationOption, &worldTransform,
                                                                flatteningTolerance, geometrySink));
}

BOOL CD2DGeometry::Tessellate(const D2D1_MATRIX_3X2_F& worldTransform, ID2D1TessellationSink* tessellationSink,
                              FLOAT flatteningTolerance) {
  return m_pGeometry != NULL &&
         SUCCEEDED(m_pGeometry->Tessellate(&worldTransform, flatteningTolerance, tessellationSink));
}

BOOL CD2DGeometry::Widen(FLOAT strokeWidth, ID2D1StrokeStyle* strokeStyle, const D2D1_MATRIX_3X2_F& worldTransform,
                         ID2D1SimplifiedGeometrySink* geometrySink, FLOAT flatteningTolerance) {
  return m_pGeometry != NULL && SUCCEEDED(m_pGeometry->Widen(strokeWidth, strokeStyle, &worldTransform,
                                                             flatteningTolerance, geometrySink));
}

void CD2DGeometry::Destroy() { _AfxD2DRelease(m_pGeometry); }

IMPLEMENT_DYNAMIC(CD2DPathGeometry, CD2DGeometry)

CD2DPathGeometry::CD2DPathGeometry(CRenderTarget* pParentTarget, BOOL bAutoDestroy)
    : CD2DGeometry(pParentTarget, bAutoDestroy), m_pPathGeometry(NULL) {}

CD2DPathGeometry::~CD2DPathGeometry() { Destroy(); }

// Made from the factory: it needs no target.
HRESULT CD2DPathGeometry::Create(CRenderTarget*) {
  if (m_pPathGeometry != NULL) return S_OK;
  ID2D1Factory* pFactory = AfxGetD2DState()->GetDirect2dFactory();
  if (pFactory == NULL) return E_FAIL;
  HRESULT hr = pFactory->CreatePathGeometry(&m_pPathGeometry);
  if (FAILED(hr)) return hr;
  _AfxD2DRelease(m_pGeometry);
  m_pGeometry = m_pPathGeometry;
  m_pGeometry->AddRef();
  return S_OK;
}

ID2D1GeometrySink* CD2DPathGeometry::Open() {
  if (m_pPathGeometry == NULL && FAILED(Create(m_pParentTarget))) return NULL;
  ID2D1GeometrySink* pSink = NULL;
  if (FAILED(m_pPathGeometry->Open(&pSink))) return NULL;
  return pSink;
}

BOOL CD2DPathGeometry::Stream(ID2D1GeometrySink* geometrySink) {
  return m_pPathGeometry != NULL && SUCCEEDED(m_pPathGeometry->Stream(geometrySink));
}

int CD2DPathGeometry::GetFigureCount() const {
  UINT32 n = 0;
  if (m_pPathGeometry == NULL || FAILED(m_pPathGeometry->GetFigureCount(&n))) return -1;
  return (int)n;
}

int CD2DPathGeometry::GetSegmentCount() const {
  UINT32 n = 0;
  if (m_pPathGeometry == NULL || FAILED(m_pPathGeometry->GetSegmentCount(&n))) return -1;
  return (int)n;
}

void CD2DPathGeometry::Destroy() {
  _AfxD2DRelease(m_pPathGeometry);
  CD2DGeometry::Destroy();
}

CD2DGeometrySink::CD2DGeometrySink(CD2DPathGeometry& pathGeometry) : m_pSink(pathGeometry.Open()) {}

CD2DGeometrySink::~CD2DGeometrySink() {
  if (m_pSink != NULL) {
    m_pSink->Close();
    m_pSink->Release();
  }
}

void CD2DGeometrySink::BeginFigure(CD2DPointF startPoint, D2D1_FIGURE_BEGIN figureBegin) {
  if (m_pSink != NULL) m_pSink->BeginFigure(startPoint, figureBegin);
}

void CD2DGeometrySink::EndFigure(D2D1_FIGURE_END figureEnd) {
  if (m_pSink != NULL) m_pSink->EndFigure(figureEnd);
}

void CD2DGeometrySink::AddArc(const D2D1_ARC_SEGMENT& arc) {
  if (m_pSink != NULL) m_pSink->AddArc(&arc);
}

void CD2DGeometrySink::AddBezier(const D2D1_BEZIER_SEGMENT& bezier) {
  if (m_pSink != NULL) m_pSink->AddBezier(&bezier);
}

void CD2DGeometrySink::AddBeziers(const CArray<D2D1_BEZIER_SEGMENT, D2D1_BEZIER_SEGMENT>& beziers) {
  if (m_pSink != NULL && beziers.GetSize() > 0) m_pSink->AddBeziers(beziers.GetData(), (UINT32)beziers.GetSize());
}

void CD2DGeometrySink::AddLine(CD2DPointF point) {
  if (m_pSink != NULL) m_pSink->AddLine(point);
}

void CD2DGeometrySink::AddLines(const CArray<CD2DPointF, CD2DPointF>& points) {
  if (m_pSink == NULL || points.GetSize() == 0) return;
  CArray<D2D1_POINT_2F, D2D1_POINT_2F> pts;
  pts.SetSize(points.GetSize());
  for (INT_PTR i = 0; i < points.GetSize(); i++) pts[i] = points[i];
  m_pSink->AddLines(pts.GetData(), (UINT32)pts.GetSize());
}

void CD2DGeometrySink::AddQuadraticBezier(const D2D1_QUADRATIC_BEZIER_SEGMENT& bezier) {
  if (m_pSink != NULL) m_pSink->AddQuadraticBezier(&bezier);
}

void CD2DGeometrySink::AddQuadraticBeziers(
    const CArray<D2D1_QUADRATIC_BEZIER_SEGMENT, D2D1_QUADRATIC_BEZIER_SEGMENT>& beziers) {
  if (m_pSink != NULL && beziers.GetSize() > 0)
    m_pSink->AddQuadraticBeziers(beziers.GetData(), (UINT32)beziers.GetSize());
}

void CD2DGeometrySink::SetFillMode(D2D1_FILL_MODE fillMode) {
  if (m_pSink != NULL) m_pSink->SetFillMode(fillMode);
}

void CD2DGeometrySink::SetSegmentFlags(D2D1_PATH_SEGMENT vertexFlags) {
  if (m_pSink != NULL) m_pSink->SetSegmentFlags(vertexFlags);
}

BOOL CD2DGeometrySink::Close() {
  if (m_pSink == NULL) return FALSE;
  HRESULT hr = m_pSink->Close();
  m_pSink->Release();
  m_pSink = NULL;
  return SUCCEEDED(hr);
}

// ---------------------------------------------------------------------
// CD2DMesh

IMPLEMENT_DYNAMIC(CD2DMesh, CD2DResource)

CD2DMesh::CD2DMesh(CRenderTarget* pParentTarget, BOOL bAutoDestroy)
    : CD2DResource(pParentTarget, bAutoDestroy), m_pMesh(NULL) {}

CD2DMesh::~CD2DMesh() { Destroy(); }

void CD2DMesh::Attach(ID2D1Mesh* pResource) {
  Destroy();
  m_pMesh = pResource;
}

ID2D1Mesh* CD2DMesh::Detach() {
  ID2D1Mesh* p = m_pMesh;
  m_pMesh = NULL;
  return p;
}

ID2D1TessellationSink* CD2DMesh::Open() {
  if (m_pMesh == NULL && m_pParentTarget != NULL) Create(m_pParentTarget);
  ID2D1TessellationSink* pSink = NULL;
  if (m_pMesh == NULL || FAILED(m_pMesh->Open(&pSink))) return NULL;
  return pSink;
}

HRESULT CD2DMesh::Create(CRenderTarget* pRenderTarget) {
  if (m_pMesh != NULL) return S_OK;
  if (pRenderTarget == NULL || pRenderTarget->GetRenderTarget() == NULL) return E_FAIL;
  return pRenderTarget->GetRenderTarget()->CreateMesh(&m_pMesh);
}

void CD2DMesh::Destroy() { _AfxD2DRelease(m_pMesh); }

// ---------------------------------------------------------------------
// CRenderTarget

IMPLEMENT_DYNAMIC(CRenderTarget, CObject)

CRenderTarget::CRenderTarget() : m_bCannotCreate(FALSE), m_pRenderTarget(NULL), m_pTextFormatDefault(NULL) {}

CRenderTarget::~CRenderTarget() {
  CRenderTarget::Destroy(TRUE);
  delete m_pTextFormatDefault;
}

void CRenderTarget::Attach(ID2D1RenderTarget* pRenderTarget) {
  _AfxD2DRelease(m_pRenderTarget);
  m_pRenderTarget = pRenderTarget;
}

ID2D1RenderTarget* CRenderTarget::Detach() {
  ID2D1RenderTarget* p = m_pRenderTarget;
  m_pRenderTarget = NULL;
  return p;
}

BOOL CRenderTarget::Destroy(BOOL bDeleteResources) {
  if (bDeleteResources) {
    // The resources let go of this target. Those that the target does
    // not delete are let go first: a resource the target deletes may
    // delete one of them (a bitmap brush its bitmap).
    CTypedPtrArray<CPtrArray, CD2DResource*> arDelete;
    while (!m_lstResources.IsEmpty()) {
      CD2DResource* pRes = (CD2DResource*)m_lstResources.RemoveHead();
      pRes->m_pParentTarget = NULL;
      if (pRes->IsAutoDestroy())
        arDelete.Add(pRes);
      else if (_AfxD2DIsTargetResource(pRes))
        pRes->Destroy();
    }
    for (INT_PTR i = 0; i < arDelete.GetSize(); i++) delete arDelete[i];
  } else {
    for (POSITION pos = m_lstResources.GetHeadPosition(); pos != NULL;) {
      CD2DResource* pRes = (CD2DResource*)m_lstResources.GetNext(pos);
      if (_AfxD2DIsTargetResource(pRes)) pRes->Destroy();
    }
  }
  _AfxD2DRelease(m_pRenderTarget);
  return TRUE;
}

void CRenderTarget::_ReCreateResources() {
  for (POSITION pos = m_lstResources.GetHeadPosition(); pos != NULL;) {
    CD2DResource* pRes = (CD2DResource*)m_lstResources.GetNext(pos);
    if (_AfxD2DIsTargetResource(pRes) && !pRes->IsValid()) pRes->Create(this);
  }
}

BOOL CRenderTarget::VerifyResource(CD2DResource* pResource) {
  if (pResource == NULL) return FALSE;
  if (!pResource->IsValid()) pResource->Create(this);
  return pResource->IsValid();
}

void CRenderTarget::BeginDraw() {
  if (m_pRenderTarget != NULL) m_pRenderTarget->BeginDraw();
}

HRESULT CRenderTarget::EndDraw() { return m_pRenderTarget != NULL ? m_pRenderTarget->EndDraw() : E_FAIL; }

HRESULT CRenderTarget::Flush(D2D1_TAG* tag1, D2D1_TAG* tag2) {
  return m_pRenderTarget != NULL ? m_pRenderTarget->Flush(tag1, tag2) : E_FAIL;
}

void CRenderTarget::Clear(D2D1_COLOR_F color) {
  if (m_pRenderTarget != NULL) m_pRenderTarget->Clear(&color);
}

void CRenderTarget::DrawLine(const CD2DPointF& ptFrom, const CD2DPointF& ptTo, CD2DBrush* pBrush, FLOAT fStrokeWidth,
                             ID2D1StrokeStyle* strokeStyle) {
  if (m_pRenderTarget != NULL && VerifyResource(pBrush))
    m_pRenderTarget->DrawLine(ptFrom, ptTo, pBrush->Get(), fStrokeWidth, strokeStyle);
}

void CRenderTarget::DrawRectangle(const CD2DRectF& rect, CD2DBrush* pBrush, FLOAT fStrokeWidth,
                                  ID2D1StrokeStyle* strokeStyle) {
  if (m_pRenderTarget != NULL && VerifyResource(pBrush))
    m_pRenderTarget->DrawRectangle(&rect, pBrush->Get(), fStrokeWidth, strokeStyle);
}

void CRenderTarget::FillRectangle(const CD2DRectF& rect, CD2DBrush* pBrush) {
  if (m_pRenderTarget != NULL && VerifyResource(pBrush)) m_pRenderTarget->FillRectangle(&rect, pBrush->Get());
}

void CRenderTarget::DrawRoundedRectangle(const CD2DRoundedRect& rectRounded, CD2DBrush* pBrush, FLOAT fStrokeWidth,
                                         ID2D1StrokeStyle* strokeStyle) {
  if (m_pRenderTarget != NULL && VerifyResource(pBrush))
    m_pRenderTarget->DrawRoundedRectangle(&rectRounded, pBrush->Get(), fStrokeWidth, strokeStyle);
}

void CRenderTarget::FillRoundedRectangle(const CD2DRoundedRect& rectRounded, CD2DBrush* pBrush) {
  if (m_pRenderTarget != NULL && VerifyResource(pBrush))
    m_pRenderTarget->FillRoundedRectangle(&rectRounded, pBrush->Get());
}

void CRenderTarget::DrawEllipse(const CD2DEllipse& ellipse, CD2DBrush* pBrush, FLOAT fStrokeWidth,
                                ID2D1StrokeStyle* strokeStyle) {
  if (m_pRenderTarget != NULL && VerifyResource(pBrush))
    m_pRenderTarget->DrawEllipse(&ellipse, pBrush->Get(), fStrokeWidth, strokeStyle);
}

void CRenderTarget::FillEllipse(const CD2DEllipse& ellipse, CD2DBrush* pBrush) {
  if (m_pRenderTarget != NULL && VerifyResource(pBrush)) m_pRenderTarget->FillEllipse(&ellipse, pBrush->Get());
}

void CRenderTarget::DrawGeometry(CD2DGeometry* pGeometry, CD2DBrush* pBrush, FLOAT fStrokeWidth,
                                 ID2D1StrokeStyle* strokeStyle) {
  if (m_pRenderTarget != NULL && VerifyResource(pGeometry) && VerifyResource(pBrush))
    m_pRenderTarget->DrawGeometry(pGeometry->Get(), pBrush->Get(), fStrokeWidth, strokeStyle);
}

void CRenderTarget::FillGeometry(CD2DGeometry* pGeometry, CD2DBrush* pBrush, CD2DBrush* pOpacityBrush) {
  if (m_pRenderTarget == NULL || !VerifyResource(pGeometry) || !VerifyResource(pBrush)) return;
  ID2D1Brush* pOpacity = pOpacityBrush != NULL && VerifyResource(pOpacityBrush) ? pOpacityBrush->Get() : NULL;
  m_pRenderTarget->FillGeometry(pGeometry->Get(), pBrush->Get(), pOpacity);
}

void CRenderTarget::FillMesh(CD2DMesh* pMesh, CD2DBrush* pBrush) {
  if (m_pRenderTarget != NULL && VerifyResource(pMesh) && VerifyResource(pBrush))
    m_pRenderTarget->FillMesh(pMesh->Get(), pBrush->Get());
}

void CRenderTarget::FillOpacityMask(CD2DBitmap* pOpacityMask, CD2DBrush* pBrush, D2D1_OPACITY_MASK_CONTENT content,
                                    const CD2DRectF& rectDest, const CD2DRectF& rectSrc) {
  if (m_pRenderTarget != NULL && VerifyResource(pOpacityMask) && VerifyResource(pBrush))
    m_pRenderTarget->FillOpacityMask(pOpacityMask->Get(), pBrush->Get(), content,
                                     rectDest.IsNull() ? NULL : &rectDest, rectSrc.IsNull() ? NULL : &rectSrc);
}

void CRenderTarget::DrawBitmap(CD2DBitmap* pBitmap, const CD2DRectF& rectDest, float fOpacity,
                               D2D1_BITMAP_INTERPOLATION_MODE interpolationMode, const CD2DRectF* pRectSrc) {
  if (m_pRenderTarget != NULL && VerifyResource(pBitmap))
    m_pRenderTarget->DrawBitmap(pBitmap->Get(), &rectDest, fOpacity, interpolationMode, pRectSrc);
}

// The text format for DrawText without one: the message box font.
static CD2DTextFormat* _AfxD2DDefaultTextFormat() {
  NONCLIENTMETRICS ncm;
  memset(&ncm, 0, sizeof(ncm));
  // Before Vista the structure is one int shorter.
  ncm.cbSize = (UINT)((BYTE*)&ncm.lfMessageFont - (BYTE*)&ncm) + sizeof(LOGFONT);
  CString strFamily = _T("Segoe UI");
  FLOAT fSize = 12.f;
  if (::SystemParametersInfo(SPI_GETNONCLIENTMETRICS, ncm.cbSize, &ncm, 0)) {
    if (ncm.lfMessageFont.lfFaceName[0] != 0) strFamily = ncm.lfMessageFont.lfFaceName;
    if (ncm.lfMessageFont.lfHeight != 0) fSize = (FLOAT)abs(ncm.lfMessageFont.lfHeight);
  }
  return new CD2DTextFormat(NULL, strFamily, fSize);
}

void CRenderTarget::DrawText(const CString& strText, const CD2DRectF& rect, CD2DBrush* pForegroundBrush,
                             CD2DTextFormat* textFormat, D2D1_DRAW_TEXT_OPTIONS options,
                             DWRITE_MEASURING_MODE measuringMode) {
  if (m_pRenderTarget == NULL || !VerifyResource(pForegroundBrush)) return;
  if (textFormat == NULL) {
    if (m_pTextFormatDefault == NULL) m_pTextFormatDefault = _AfxD2DDefaultTextFormat();
    textFormat = m_pTextFormatDefault;
  }
  if (textFormat->Get() == NULL) return;
  CStringW strW(strText);
  m_pRenderTarget->DrawText(strW, (UINT)strW.GetLength(), textFormat->Get(), &rect, pForegroundBrush->Get(), options,
                            measuringMode);
}

void CRenderTarget::DrawTextLayout(const CD2DPointF& ptOrigin, CD2DTextLayout* textLayout,
                                   CD2DBrush* pBrushForeground, D2D1_DRAW_TEXT_OPTIONS options) {
  if (m_pRenderTarget != NULL && textLayout != NULL && textLayout->Get() != NULL && VerifyResource(pBrushForeground))
    m_pRenderTarget->DrawTextLayout(ptOrigin, textLayout->Get(), pBrushForeground->Get(), options);
}

void CRenderTarget::DrawGlyphRun(const CD2DPointF& ptBaseLineOrigin, const DWRITE_GLYPH_RUN& glyphRun,
                                 CD2DBrush* pForegroundBrush, DWRITE_MEASURING_MODE measuringMode) {
  if (m_pRenderTarget != NULL && VerifyResource(pForegroundBrush))
    m_pRenderTarget->DrawGlyphRun(ptBaseLineOrigin, &glyphRun, pForegroundBrush->Get(), measuringMode);
}

void CRenderTarget::PushAxisAlignedClip(const CD2DRectF& rectClip, D2D1_ANTIALIAS_MODE mode) {
  if (m_pRenderTarget != NULL) m_pRenderTarget->PushAxisAlignedClip(&rectClip, mode);
}

void CRenderTarget::PopAxisAlignedClip() {
  if (m_pRenderTarget != NULL) m_pRenderTarget->PopAxisAlignedClip();
}

void CRenderTarget::PushLayer(const D2D1_LAYER_PARAMETERS& layerParameters, CD2DLayer& layer) {
  if (m_pRenderTarget != NULL && VerifyResource(&layer)) m_pRenderTarget->PushLayer(&layerParameters, layer.Get());
}

void CRenderTarget::PopLayer() {
  if (m_pRenderTarget != NULL) m_pRenderTarget->PopLayer();
}

void CRenderTarget::SaveDrawingState(ID2D1DrawingStateBlock& drawingStateBlock) const {
  if (m_pRenderTarget != NULL) m_pRenderTarget->SaveDrawingState(&drawingStateBlock);
}

void CRenderTarget::RestoreDrawingState(ID2D1DrawingStateBlock& drawingStateBlock) {
  if (m_pRenderTarget != NULL) m_pRenderTarget->RestoreDrawingState(&drawingStateBlock);
}

void CRenderTarget::SetTransform(const D2D1_MATRIX_3X2_F* transform) {
  if (m_pRenderTarget != NULL && transform != NULL) m_pRenderTarget->SetTransform(transform);
}

void CRenderTarget::SetTransform(const D2D1_MATRIX_3X2_F& transform) { SetTransform(&transform); }

void CRenderTarget::GetTransform(D2D1_MATRIX_3X2_F* transform) {
  if (transform == NULL) return;
  if (m_pRenderTarget != NULL)
    m_pRenderTarget->GetTransform(transform);
  else
    *transform = D2D1::IdentityMatrix();
}

void CRenderTarget::SetAntialiasMode(D2D1_ANTIALIAS_MODE antialiasMode) {
  if (m_pRenderTarget != NULL) m_pRenderTarget->SetAntialiasMode(antialiasMode);
}

D2D1_ANTIALIAS_MODE CRenderTarget::GetAntialiasMode() const {
  return m_pRenderTarget != NULL ? m_pRenderTarget->GetAntialiasMode() : D2D1_ANTIALIAS_MODE_PER_PRIMITIVE;
}

void CRenderTarget::SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE textAntialiasMode) {
  if (m_pRenderTarget != NULL) m_pRenderTarget->SetTextAntialiasMode(textAntialiasMode);
}

D2D1_TEXT_ANTIALIAS_MODE CRenderTarget::GetTextAntialiasMode() const {
  return m_pRenderTarget != NULL ? m_pRenderTarget->GetTextAntialiasMode() : D2D1_TEXT_ANTIALIAS_MODE_DEFAULT;
}

void CRenderTarget::SetTextRenderingParams(IDWriteRenderingParams* textRenderingParams) {
  if (m_pRenderTarget != NULL) m_pRenderTarget->SetTextRenderingParams(textRenderingParams);
}

// The caller releases what comes back.
IDWriteRenderingParams* CRenderTarget::GetTextRenderingParams() {
  IDWriteRenderingParams* p = NULL;
  if (m_pRenderTarget != NULL) m_pRenderTarget->GetTextRenderingParams(&p);
  return p;
}

void CRenderTarget::SetTags(D2D1_TAG tag1, D2D1_TAG tag2) {
  if (m_pRenderTarget != NULL) m_pRenderTarget->SetTags(tag1, tag2);
}

void CRenderTarget::GetTags(D2D1_TAG* tag1, D2D1_TAG* tag2) const {
  if (m_pRenderTarget != NULL) m_pRenderTarget->GetTags(tag1, tag2);
}

void CRenderTarget::SetDpi(const CD2DSizeF& sizeDPI) {
  if (m_pRenderTarget != NULL) m_pRenderTarget->SetDpi(sizeDPI.width, sizeDPI.height);
}

CD2DSizeF CRenderTarget::GetDpi() const {
  FLOAT x = 0, y = 0;
  if (m_pRenderTarget != NULL) m_pRenderTarget->GetDpi(&x, &y);
  return CD2DSizeF(x, y);
}

CD2DSizeF CRenderTarget::GetSize() const {
  return m_pRenderTarget != NULL ? CD2DSizeF(m_pRenderTarget->GetSize()) : CD2DSizeF();
}

CD2DSizeU CRenderTarget::GetPixelSize() const {
  return m_pRenderTarget != NULL ? CD2DSizeU(m_pRenderTarget->GetPixelSize()) : CD2DSizeU();
}

D2D1_PIXEL_FORMAT CRenderTarget::GetPixelFormat() const {
  if (m_pRenderTarget != NULL) return m_pRenderTarget->GetPixelFormat();
  D2D1_PIXEL_FORMAT fmt = {DXGI_FORMAT_UNKNOWN, D2D1_ALPHA_MODE_UNKNOWN};
  return fmt;
}

UINT32 CRenderTarget::GetMaximumBitmapSize() const {
  return m_pRenderTarget != NULL ? m_pRenderTarget->GetMaximumBitmapSize() : 0;
}

BOOL CRenderTarget::IsSupported(const D2D1_RENDER_TARGET_PROPERTIES& renderTargetProperties) const {
  return m_pRenderTarget != NULL && m_pRenderTarget->IsSupported(&renderTargetProperties);
}

BOOL CRenderTarget::CreateCompatibleRenderTarget(CBitmapRenderTarget& bitmapTarget, CD2DSizeF sizeDesired,
                                                 CD2DSizeU sizeDesiredPixels, D2D1_PIXEL_FORMAT* desiredFormat,
                                                 D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS options) {
  if (m_pRenderTarget == NULL) return FALSE;
  ID2D1BitmapRenderTarget* p = NULL;
  if (FAILED(m_pRenderTarget->CreateCompatibleRenderTarget(sizeDesired.IsNull() ? NULL : &sizeDesired,
                                                           sizeDesiredPixels.IsNull() ? NULL : &sizeDesiredPixels,
                                                           desiredFormat, options, &p)))
    return FALSE;
  bitmapTarget.Attach(p);
  return TRUE;
}

D2D1_COLOR_F CRenderTarget::COLORREF_TO_D2DCOLOR(COLORREF color, int nAlpha) {
  return D2D1::ColorF(GetRValue(color) / 255.f, GetGValue(color) / 255.f, GetBValue(color) / 255.f, nAlpha / 255.f);
}

// ---------------------------------------------------------------------
// CHwndRenderTarget

IMPLEMENT_DYNAMIC(CHwndRenderTarget, CRenderTarget)

CHwndRenderTarget::CHwndRenderTarget(HWND hwnd) : m_pHwndRenderTarget(NULL) {
  if (hwnd != NULL) Create(hwnd);
}

CHwndRenderTarget::~CHwndRenderTarget() { CHwndRenderTarget::Destroy(TRUE); }

BOOL CHwndRenderTarget::Create(HWND hWnd) {
  if (m_pHwndRenderTarget != NULL) return TRUE;
  ID2D1Factory* pFactory = AfxGetD2DState()->GetDirect2dFactory();
  if (pFactory == NULL || !::IsWindow(hWnd)) return FALSE;
  RECT rc;
  ::GetClientRect(hWnd, &rc);
  D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties();
  D2D1_HWND_RENDER_TARGET_PROPERTIES hwndProps =
      D2D1::HwndRenderTargetProperties(hWnd, D2D1::SizeU(rc.right - rc.left, rc.bottom - rc.top));
  ID2D1HwndRenderTarget* p = NULL;
  if (FAILED(pFactory->CreateHwndRenderTarget(&props, &hwndProps, &p)) || p == NULL) return FALSE;
  Attach(p);
  return TRUE;
}

BOOL CHwndRenderTarget::ReCreate(HWND hWnd) {
  Destroy(FALSE);
  if (!Create(hWnd)) return FALSE;
  _ReCreateResources();
  return TRUE;
}

void CHwndRenderTarget::Attach(ID2D1HwndRenderTarget* pTarget) {
  _AfxD2DRelease(m_pHwndRenderTarget);
  m_pHwndRenderTarget = pTarget;
  if (pTarget != NULL) pTarget->AddRef();
  CRenderTarget::Attach(pTarget);
}

ID2D1HwndRenderTarget* CHwndRenderTarget::Detach() {
  ID2D1HwndRenderTarget* p = m_pHwndRenderTarget;
  m_pHwndRenderTarget = NULL;
  _AfxD2DRelease(m_pRenderTarget);
  return p;
}

HWND CHwndRenderTarget::GetHwnd() const { return m_pHwndRenderTarget != NULL ? m_pHwndRenderTarget->GetHwnd() : NULL; }

D2D1_WINDOW_STATE CHwndRenderTarget::CheckWindowState() const {
  return m_pHwndRenderTarget != NULL ? m_pHwndRenderTarget->CheckWindowState() : D2D1_WINDOW_STATE_NONE;
}

BOOL CHwndRenderTarget::Resize(const CD2DSizeU& size) {
  return m_pHwndRenderTarget != NULL && SUCCEEDED(m_pHwndRenderTarget->Resize(&size));
}

BOOL CHwndRenderTarget::Destroy(BOOL bDeleteResources) {
  _AfxD2DRelease(m_pHwndRenderTarget);
  return CRenderTarget::Destroy(bDeleteResources);
}

// ---------------------------------------------------------------------
// CDCRenderTarget

IMPLEMENT_DYNAMIC(CDCRenderTarget, CRenderTarget)

CDCRenderTarget::CDCRenderTarget() : m_pDCRenderTarget(NULL) {}

CDCRenderTarget::~CDCRenderTarget() { CDCRenderTarget::Destroy(TRUE); }

BOOL CDCRenderTarget::Create(const D2D1_RENDER_TARGET_PROPERTIES& props) {
  if (m_pDCRenderTarget != NULL) return TRUE;
  ID2D1Factory* pFactory = AfxGetD2DState()->GetDirect2dFactory();
  if (pFactory == NULL) return FALSE;
  ID2D1DCRenderTarget* p = NULL;
  if (FAILED(pFactory->CreateDCRenderTarget(&props, &p)) || p == NULL) return FALSE;
  Attach(p);
  return TRUE;
}

BOOL CDCRenderTarget::BindDC(const CDC& dc, const CRect& rect) {
  return m_pDCRenderTarget != NULL && SUCCEEDED(m_pDCRenderTarget->BindDC(dc.GetSafeHdc(), &rect));
}

void CDCRenderTarget::Attach(ID2D1DCRenderTarget* pTarget) {
  _AfxD2DRelease(m_pDCRenderTarget);
  m_pDCRenderTarget = pTarget;
  if (pTarget != NULL) pTarget->AddRef();
  CRenderTarget::Attach(pTarget);
}

ID2D1DCRenderTarget* CDCRenderTarget::Detach() {
  ID2D1DCRenderTarget* p = m_pDCRenderTarget;
  m_pDCRenderTarget = NULL;
  _AfxD2DRelease(m_pRenderTarget);
  return p;
}

BOOL CDCRenderTarget::Destroy(BOOL bDeleteResources) {
  _AfxD2DRelease(m_pDCRenderTarget);
  return CRenderTarget::Destroy(bDeleteResources);
}

// ---------------------------------------------------------------------
// CBitmapRenderTarget

IMPLEMENT_DYNAMIC(CBitmapRenderTarget, CRenderTarget)

CBitmapRenderTarget::CBitmapRenderTarget() : m_pBitmapRenderTarget(NULL) {}

CBitmapRenderTarget::~CBitmapRenderTarget() { CBitmapRenderTarget::Destroy(TRUE); }

BOOL CBitmapRenderTarget::GetBitmap(CD2DBitmap& bitmap) {
  ID2D1Bitmap* p = NULL;
  if (m_pBitmapRenderTarget == NULL || FAILED(m_pBitmapRenderTarget->GetBitmap(&p))) return FALSE;
  bitmap.Attach(p);
  return TRUE;
}

void CBitmapRenderTarget::Attach(ID2D1BitmapRenderTarget* pTarget) {
  _AfxD2DRelease(m_pBitmapRenderTarget);
  m_pBitmapRenderTarget = pTarget;
  if (pTarget != NULL) pTarget->AddRef();
  CRenderTarget::Attach(pTarget);
}

ID2D1BitmapRenderTarget* CBitmapRenderTarget::Detach() {
  ID2D1BitmapRenderTarget* p = m_pBitmapRenderTarget;
  m_pBitmapRenderTarget = NULL;
  _AfxD2DRelease(m_pRenderTarget);
  return p;
}

BOOL CBitmapRenderTarget::Destroy(BOOL bDeleteResources) {
  _AfxD2DRelease(m_pBitmapRenderTarget);
  return CRenderTarget::Destroy(bDeleteResources);
}

// ---------------------------------------------------------------------
// A window's Direct2D painting

// Makes the window's target the first time it paints. FALSE (for good)
// when there is no Direct2D device: the window paints with GDI.
static BOOL _AfxD2DMakeTarget(CWnd* pWnd, CRenderTarget* pTarget) {
  if (pTarget->IsValid()) return TRUE;
  if (pTarget->m_bCannotCreate) return FALSE;
  BOOL bMade;
  if (CHwndRenderTarget* pHwnd = DYNAMIC_DOWNCAST(CHwndRenderTarget, pTarget)) {
    bMade = pHwnd->Create(pWnd->m_hWnd);
  } else {
    D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
    bMade = ((CDCRenderTarget*)pTarget)->Create(props);
  }
  if (!bMade) {
    TRACE(_T("Direct2D cannot make a render target here; the window paints with GDI.\n"));
    pTarget->m_bCannotCreate = TRUE;
    return FALSE;
  }
  pTarget->_ReCreateResources();
  return TRUE;
}

static BOOL AFXAPI _AfxD2DWndMsg(CWnd* pWnd, UINT message, WPARAM wParam, LPARAM lParam, LRESULT* pResult) {
  CRenderTarget* pTarget = pWnd->m_pRenderTarget;
  switch (message) {
    case WM_PAINT: {
      if (!_AfxD2DMakeTarget(pWnd, pTarget)) return FALSE;
      CHwndRenderTarget* pHwnd = DYNAMIC_DOWNCAST(CHwndRenderTarget, pTarget);
      if (pHwnd != NULL && (pHwnd->CheckWindowState() & D2D1_WINDOW_STATE_OCCLUDED)) {
        ::ValidateRect(pWnd->m_hWnd, NULL);
        *pResult = 0;
        return TRUE;
      }
      HDC hdc = NULL;
      CDC dc;
      if (pHwnd == NULL) {
        // A DC target draws on the window's DC, over its client area.
        CDCRenderTarget* pDCTarget = (CDCRenderTarget*)pTarget;
        hdc = ::GetDC(pWnd->m_hWnd);
        dc.Attach(hdc);
        CRect rc;
        pWnd->GetClientRect(&rc);
        if (!pDCTarget->BindDC(dc, rc)) {
          dc.Detach();
          ::ReleaseDC(pWnd->m_hWnd, hdc);
          return FALSE;
        }
      }
      pTarget->BeginDraw();
      LRESULT lDrew = pWnd->SendMessage(AFX_WM_DRAW2D, 0, (LPARAM)pTarget);
      HRESULT hr = pTarget->EndDraw();
      if (hdc != NULL) {
        dc.Detach();
        ::ReleaseDC(pWnd->m_hWnd, hdc);
      }
      if (hr == _AFX_D2DERR_RECREATE_TARGET) {
        // The device went away: a new target, the resources made again,
        // and the window draws once more.
        pTarget->Destroy(FALSE);
        if (_AfxD2DMakeTarget(pWnd, pTarget)) {
          pWnd->SendMessage(AFX_WM_RECREATED2DRESOURCES, 0, (LPARAM)pTarget);
          pWnd->Invalidate(FALSE);
        }
      }
      // A window that does not draw with Direct2D paints as before.
      if (lDrew == 0) return FALSE;
      ::ValidateRect(pWnd->m_hWnd, NULL);
      *pResult = 0;
      return TRUE;
    }
    case WM_SIZE:
      if (CHwndRenderTarget* pHwnd = DYNAMIC_DOWNCAST(CHwndRenderTarget, pTarget))
        pHwnd->Resize(CD2DSizeU(LOWORD(lParam), HIWORD(lParam)));
      return FALSE;
    case WM_DESTROY:
      // The device's resources go with the window; the objects stay, and
      // are made again if the window is.
      pTarget->Destroy(FALSE);
      pTarget->m_bCannotCreate = FALSE;
      return FALSE;
  }
  (void)wParam;
  return FALSE;
}

static void AFXAPI _AfxD2DWndDelete(CWnd* pWnd) {
  delete pWnd->m_pRenderTarget;
  pWnd->m_pRenderTarget = NULL;
}

static void AFXAPI _AfxD2DTerm() {
  if (_afxD2DState != NULL) {
    delete _afxD2DState;
    _afxD2DState = NULL;
  }
}

static const _AFX_D2D_HOOKS _afxD2DHooksImpl = {_AfxD2DWndMsg, _AfxD2DWndDelete, _AfxD2DTerm};

void CWnd::EnableD2DSupport(BOOL bEnable, BOOL bUseDCRenderTarget) {
  if (!bEnable) {
    _AfxD2DWndDelete(this);
    return;
  }
  if (m_pRenderTarget != NULL) return;
  if (!AfxGetD2DState()->InitD2D()) {
    TRACE(_T("Direct2D is not there; the window paints with GDI.\n"));
    return;
  }
  _afxD2DHooks = &_afxD2DHooksImpl;
  if (bUseDCRenderTarget)
    m_pRenderTarget = new CDCRenderTarget;
  else
    m_pRenderTarget = new CHwndRenderTarget;
  if (m_hWnd != NULL) Invalidate();
}

BOOL CWnd::IsD2DSupportEnabled() { return m_pRenderTarget != NULL && !m_pRenderTarget->m_bCannotCreate; }

CHwndRenderTarget* CWnd::GetRenderTarget() { return DYNAMIC_DOWNCAST(CHwndRenderTarget, m_pRenderTarget); }

CDCRenderTarget* CWnd::GetDCRenderTarget() { return DYNAMIC_DOWNCAST(CDCRenderTarget, m_pRenderTarget); }

#endif  // !_AFX_WIN16 && !_WINPORT
