// d2dtest.cpp - the Direct2D classes: the helper structures; the
// factories, and the program's fallback for where Direct2D cannot draw;
// a path geometry (bounds, hit tests, counts); DirectWrite text formats
// and layouts; the resources of a target (made with it, deleted with
// it); and a window with Direct2D turned on, which paints either through
// AFX_WM_DRAW2D or, with no Direct2D device (Windows XP, Wine without a
// GPU), with GDI as before.
#include <afxwin.h>
#include <afxrendertarget.h>
#include <math.h>
#include "testutil.h"

static BOOL Near(double a, double b, double eps = 0.01) { return fabs(a - b) <= eps; }

static void TestHelpers() {
  TestLog("helpers...");
  CD2DRectF rc(CRect(1, 2, 30, 40));
  CHECK(rc.left == 1.f && rc.top == 2.f && rc.right == 30.f && rc.bottom == 40.f);
  CHECK(!rc.IsNull() && CD2DRectF().IsNull());
  CHECK((CRect)rc == CRect(1, 2, 30, 40));
  CD2DEllipse ellipse(CD2DRectF(0, 0, 20, 10));
  CHECK(ellipse.point.x == 10.f && ellipse.point.y == 5.f && ellipse.radiusX == 10.f && ellipse.radiusY == 5.f);
  CD2DRoundedRect rr(rc, CD2DSizeF(3, 4));
  CHECK(rr.rect.right == 30.f && rr.radiusX == 3.f && rr.radiusY == 4.f);
  CD2DSizeU size(CSize(7, 8));
  CHECK(size.width == 7 && size.height == 8 && (CSize)size == CSize(7, 8));
  D2D1_COLOR_F color = CRenderTarget::COLORREF_TO_D2DCOLOR(RGB(255, 0, 51), 0);
  CHECK(Near(color.r, 1.0) && Near(color.g, 0.0) && Near(color.b, 0.2) && Near(color.a, 0.0));
  CD2DBrushProperties props(0.5f);
  CHECK(props.opacity == 0.5f && props.transform._11 == 1.f && props.transform._12 == 0.f);
}

static int g_nFallback = 0;

// A fallback that cannot be made: the system's Direct2D stays.
static HRESULT WINAPI FallbackD2D(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void** ppv) {
  g_nFallback++;
  *ppv = NULL;
  return E_NOTIMPL;
}

static int g_nWICFallback = 0;

// A WIC of the program's: not asked where the system has one.
static HRESULT WINAPI FallbackWIC(REFIID, void** ppv) {
  g_nWICFallback++;
  *ppv = NULL;
  return E_NOTIMPL;
}

static void TestFactories() {
  TestLog("factories...");
  AfxSetD2DFallback(FallbackD2D, NULL);
  AfxSetWICFallback(FallbackWIC);
  _AFX_D2D_STATE* pState = AfxGetD2DState();
  CHECK(pState != NULL && pState == AfxGetD2DState());
  BOOL bD2D = pState->InitD2D();
  TestLog("  Direct2D %s, fallback asked %d time(s)", bD2D ? "there" : "not there", g_nFallback);
  CHECK(pState->IsD2DInitialized() == bD2D);
  CHECK(!pState->IsD2DFallback());
  CHECK(g_nFallback <= 1);
  CHECK((pState->GetDirect2dFactory() != NULL) == bD2D);
  CHECK(pState->InitD2D() == bD2D);
  CHECK(g_nFallback <= 1);  // once
  if (bD2D) {
    TestLog("  WIC %s, fallback asked %d time(s)", pState->GetWICFactory() != NULL ? "there" : "not there",
            g_nWICFallback);
    CHECK(pState->GetWICFactory() != NULL ? g_nWICFallback == 0 : g_nWICFallback == 1);
  }
  AfxSetD2DFallback(NULL, NULL);
  AfxSetWICFallback(NULL);
}

static void TestGeometry() {
  TestLog("geometry...");
  if (AfxGetD2DState()->GetDirect2dFactory() == NULL) return;
  D2D1_MATRIX_3X2_F identity = D2D1::IdentityMatrix();
  CD2DPathGeometry path(NULL);
  CHECK(!path.IsValid());
  {
    CD2DGeometrySink sink(path);
    CHECK(sink.IsValid());
    sink.BeginFigure(CD2DPointF(0, 0), D2D1_FIGURE_BEGIN_FILLED);
    sink.AddLine(CD2DPointF(100, 0));
    CArray<CD2DPointF, CD2DPointF> pts;
    pts.Add(CD2DPointF(100, 50));
    pts.Add(CD2DPointF(0, 50));
    sink.AddLines(pts);
    sink.EndFigure(D2D1_FIGURE_END_CLOSED);
    CHECK(sink.Close());
    CHECK(!sink.IsValid());
  }
  CHECK(path.IsValid());
  CHECK(path.GetFigureCount() == 1);
  CHECK(path.GetSegmentCount() >= 3);  // 4 where the closing line counts
  CD2DRectF bounds = path.GetBounds(identity);
  CHECK(Near(bounds.left, 0) && Near(bounds.top, 0) && Near(bounds.right, 100) && Near(bounds.bottom, 50));
  BOOL bIn = FALSE;
  CHECK(path.FillContainsPoint(CD2DPointF(50, 25), identity, &bIn) && bIn);
  CHECK(path.FillContainsPoint(CD2DPointF(150, 25), identity, &bIn) && !bIn);
  FLOAT area = 0;
  if (path.ComputeArea(identity, area)) CHECK(Near(area, 5000, 1));
  path.Destroy();
  CHECK(!path.IsValid() && path.GetFigureCount() == -1);
}

static void TestText() {
  TestLog("text...");
  if (AfxGetD2DState()->GetWriteFactory() == NULL) {
    TestLog("  no DirectWrite");
    return;
  }
  CD2DTextFormat format(NULL, _T("Arial"), 14.f);
  CHECK(format.IsValid());
  CHECK(format.GetFontFamilyName() == _T("Arial"));
  CHECK(format.Get()->GetFontSize() == 14.f);
  CD2DTextLayout layout(NULL, _T("Hello, world"), format, CD2DSizeF(200, 50));
  CHECK(layout.IsValid());
  CHECK(layout.GetFontFamilyName(0) == _T("Arial"));
  DWRITE_TEXT_RANGE range = {0, 5};
  CHECK(layout.SetFontFamilyName(L"Courier New", range));
  CHECK(layout.GetFontFamilyName(1) == _T("Courier New"));
  CHECK(layout.GetFontFamilyName(7) == _T("Arial"));
}

// Counts the brushes that are deleted.
static int g_nBrushesDeleted = 0;
class CCountedBrush : public CD2DSolidColorBrush {
public:
  CCountedBrush(CRenderTarget* pTarget, BOOL bAutoDestroy)
      : CD2DSolidColorBrush(pTarget, RGB(0, 0, 255), 255, NULL, bAutoDestroy) {}
  virtual ~CCountedBrush() { g_nBrushesDeleted++; }
};

static void TestResources() {
  TestLog("resources...");
  g_nBrushesDeleted = 0;
  CHwndRenderTarget* pTarget = new CHwndRenderTarget;
  CHECK(!pTarget->IsValid());
  CCountedBrush* pAuto = new CCountedBrush(pTarget, TRUE);
  CCountedBrush kept(pTarget, FALSE);
  CD2DLinearGradientBrush* pLinear = new CD2DLinearGradientBrush(
      pTarget, NULL, 0, D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(10, 0)));
  CHECK(pTarget->m_lstResources.GetCount() == 3);
  // No target yet: nothing can be made, the values stay.
  CHECK(!pTarget->VerifyResource(pAuto));
  CHECK(FAILED(pAuto->Create(pTarget)));
  pAuto->SetOpacity(0.5f);
  CHECK(pAuto->GetOpacity() == 0.5f);
  D2D1_COLOR_F color = pAuto->GetColor();
  CHECK(color.b == 1.f && color.r == 0.f);
  pLinear->SetEndPoint(CD2DPointF(20, 5));
  CHECK(pLinear->GetEndPoint().x == 20.f && pLinear->GetEndPoint().y == 5.f);
  // A resource deleted by the program leaves the list.
  CCountedBrush* pGone = new CCountedBrush(pTarget, TRUE);
  CHECK(pTarget->m_lstResources.GetCount() == 4);
  delete pGone;
  CHECK(pTarget->m_lstResources.GetCount() == 3 && g_nBrushesDeleted == 1);
  // The target deletes the ones that delete themselves; the others are
  // let go.
  delete pTarget;
  CHECK(g_nBrushesDeleted == 2);
  CHECK(!kept.IsValid());
}

// A window that draws with Direct2D, or with GDI where it cannot.
class CD2DWnd : public CWnd {
public:
  int m_nDraw2D = 0, m_nPaint = 0;
  CD2DSolidColorBrush* m_pBrush = NULL;
  CD2DTextFormat* m_pFormat = NULL;
  afx_msg int OnCreate(LPCREATESTRUCT lpcs) {
    if (CWnd::OnCreate(lpcs) == -1) return -1;
    EnableD2DSupport();
    // Made with the target, when the window first paints.
    m_pBrush = new CD2DSolidColorBrush(GetRenderTarget(), RGB(0, 0, 255));
    return 0;
  }
  afx_msg LRESULT OnDraw2D(WPARAM, LPARAM lParam) {
    m_nDraw2D++;
    CHwndRenderTarget* pTarget = (CHwndRenderTarget*)lParam;
    CHECK(pTarget == GetRenderTarget() && pTarget->IsValid());
    pTarget->Clear(CRenderTarget::COLORREF_TO_D2DCOLOR(RGB(0, 0, 255)));
    pTarget->FillRectangle(CD2DRectF(0, 0, 10, 10), m_pBrush);
    CHECK(m_pBrush->IsValid());
    return TRUE;
  }
  afx_msg void OnPaint() {
    CPaintDC dc(this);
    m_nPaint++;
    CRect rc;
    GetClientRect(rc);
    dc.FillSolidRect(rc, RGB(0, 0, 255));
  }
  DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CD2DWnd, CWnd)
ON_WM_CREATE()
ON_WM_PAINT()
ON_REGISTERED_MESSAGE(AFX_WM_DRAW2D, OnDraw2D)
END_MESSAGE_MAP()

static void TestWindow() {
  TestLog("window...");
  CD2DWnd wnd;
  CHECK(wnd.CreateEx(0, AfxRegisterWndClass(0), _T("d2dtest"), WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                     CRect(0, 0, 200, 120), NULL, 0));
  BOOL bD2D = AfxGetD2DState()->IsD2DInitialized();
  CHECK((wnd.GetRenderTarget() != NULL) == bD2D);
  CHECK(wnd.GetDCRenderTarget() == NULL);
  wnd.UpdateWindow();
  TestPump();
  TestLog("  painted %d time(s) with Direct2D, %d with GDI; Direct2D %s", wnd.m_nDraw2D, wnd.m_nPaint,
          wnd.IsD2DSupportEnabled() ? "on" : "off");
  // One way or the other, never both.
  CHECK(wnd.m_nDraw2D + wnd.m_nPaint >= 1);
  CHECK(wnd.m_nDraw2D == 0 || wnd.m_nPaint == 0);
  CHECK(wnd.IsD2DSupportEnabled() == (wnd.m_nDraw2D > 0));
  // Either way the window is blue.
  CClientDC dc(&wnd);
  CHECK(dc.GetPixel(100, 50) == RGB(0, 0, 255));
  TestSaveWindowBitmap(wnd.m_hWnd, _T("d2dtest.bmp"));
  // Resized, it paints again the same way.
  int nDraw2D = wnd.m_nDraw2D, nPaint = wnd.m_nPaint;
  wnd.SetWindowPos(NULL, 0, 0, 260, 160, SWP_NOMOVE | SWP_NOZORDER);
  wnd.Invalidate();
  wnd.UpdateWindow();
  TestPump();
  CHECK(nDraw2D == 0 ? wnd.m_nPaint > nPaint : wnd.m_nDraw2D > nDraw2D);
  // Turned off, the window paints with GDI; the target took the brush.
  wnd.EnableD2DSupport(FALSE);
  wnd.m_pBrush = NULL;
  CHECK(!wnd.IsD2DSupportEnabled() && wnd.GetRenderTarget() == NULL);
  nPaint = wnd.m_nPaint;
  wnd.Invalidate();
  wnd.UpdateWindow();
  CHECK(wnd.m_nPaint == nPaint + 1);
  // Turned on again, then the window goes with its target.
  wnd.EnableD2DSupport();
  CHECK((wnd.GetRenderTarget() != NULL) == bD2D);
  wnd.DestroyWindow();
}

class CTestApp : public CWinApp {
public:
  virtual BOOL InitInstance() {
    TestOpenLog(_T("d2dtest.log"));
    ::CoInitialize(NULL);
    TestHelpers();
    TestFactories();
    TestGeometry();
    TestText();
    TestResources();
    TestWindow();
    ::CoUninitialize();
    return FALSE;
  }
  virtual int ExitInstance() {
    CWinApp::ExitInstance();
    return TestFinish();
  }
};

CTestApp theApp;
