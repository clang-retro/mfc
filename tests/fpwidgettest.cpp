// fpwidgettest.cpp - the Feature Pack's later widgets: CDrawingManager,
// the color classes (CMFCColorBar as a control and as the popup of a
// CMFCColorButton, CMFCColorPickerCtrl, CMFCColorDialog), and the panes,
// dialogs and views that the other parts of this file test.
#include <afxwinappex.h>
#include <afxcontrolbars.h>
#include "testutil.h"

#ifndef WM_MOUSELEAVE
#define WM_MOUSELEAVE 0x02A3
#endif

#define IDC_COLORBAR 1001
#define IDC_COLORBTN 1002
#define IDC_PICKER 1003
#define IDC_HEX 1004
#define IDC_LUM 1005

// ---------------------------------------------------------------------
// The host window, which records the commands it gets.

class CHostWnd : public CFrameWnd {
public:
  UINT m_nLastCmd, m_nLastCode;
  int m_nCmds;
  CHostWnd() : m_nLastCmd(0), m_nLastCode(0), m_nCmds(0) {}
  virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam) {
    m_nLastCmd = LOWORD(wParam);
    m_nLastCode = HIWORD(wParam);
    m_nCmds++;
    return CFrameWnd::OnCommand(wParam, lParam);
  }
};

// A click at a point of a window, as the mouse gives it.
static void TestClick(CWnd* pWnd, CPoint pt) {
  pWnd->SendMessage(WM_MOUSEMOVE, 0, MAKELPARAM(pt.x, pt.y));
  pWnd->SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(pt.x, pt.y));
  pWnd->SendMessage(WM_LBUTTONUP, 0, MAKELPARAM(pt.x, pt.y));
}

static BOOL Near(int a, int b, int nTolerance = 2) { return abs(a - b) <= nTolerance; }
static BOOL NearColor(COLORREF a, COLORREF b, int nTolerance = 2) {
  return Near(GetRValue(a), GetRValue(b), nTolerance) && Near(GetGValue(a), GetGValue(b), nTolerance) &&
         Near(GetBValue(a), GetBValue(b), nTolerance);
}

// ---------------------------------------------------------------------
// CDrawingManager

static void TestDrawingManager() {
  TestLog("drawing manager...");
  // HSL and HSV both ways.
  double H, S, L, V;
  CDrawingManager::RGBtoHSL(RGB(255, 0, 0), &H, &S, &L);
  CHECK(Near((int)(H * 360), 0) && Near((int)(S * 100), 100) && Near((int)(L * 100), 50));
  CDrawingManager::RGBtoHSL(RGB(0, 0, 255), &H, &S, &L);
  CHECK(Near((int)(H * 360 + .5), 240));
  CHECK(CDrawingManager::HLStoRGB_ONE(H, L, S) == RGB(0, 0, 255));
  CHECK(CDrawingManager::HLStoRGB_TWO(120., .5, 1.) == RGB(0, 255, 0));
  CDrawingManager::RGBtoHSV(RGB(0, 128, 0), &H, &S, &V);
  CHECK(Near((int)H, 120) && Near((int)(S * 100), 100) && Near((int)(V * 255), 128));
  CHECK(NearColor(CDrawingManager::HSVtoRGB(H, S, V), RGB(0, 128, 0), 1));
  static const COLORREF kColors[] = {RGB(12, 200, 99), RGB(250, 10, 128), RGB(77, 77, 77), RGB(1, 2, 3)};
  for (int i = 0; i < 4; i++) {
    CDrawingManager::RGBtoHSL(kColors[i], &H, &S, &L);
    CHECK(NearColor(CDrawingManager::HLStoRGB_ONE(H, L, S), kColors[i], 1));
    CDrawingManager::RGBtoHSV(kColors[i], &H, &S, &V);
    CHECK(NearColor(CDrawingManager::HSVtoRGB(H, S, V), kColors[i], 1));
  }
  CHECK(CDrawingManager::PixelAlpha(RGB(100, 200, 50), 50) == RGB(50, 100, 25));
  CHECK(CDrawingManager::PixelAlpha(RGB(200, 200, 200), RGB(0, 0, 0), 25) == RGB(50, 50, 50));
  CHECK(CDrawingManager::SmartMixColors(RGB(0, 0, 0), RGB(200, 100, 50)) == RGB(100, 50, 25));
  COLORREF clrLight = CDrawingManager::ColorMakeLighter(RGB(0, 0, 128), .5);
  COLORREF clrDark = CDrawingManager::ColorMakeDarker(RGB(0, 0, 128), .5);
  CHECK(GetBValue(clrLight) > 128 && GetBValue(clrDark) < 128);

  // Drawing in a memory bitmap.
  CWindowDC dcScreen(NULL);
  CDC dc;
  dc.CreateCompatibleDC(&dcScreen);
  CBitmap bmp;
  bmp.CreateCompatibleBitmap(&dcScreen, 100, 100);
  CBitmap* pOld = dc.SelectObject(&bmp);
  CDrawingManager dm(dc);
  // Horizontal bands: the start color at the bottom, the end at the top.
  dm.FillGradient(CRect(0, 0, 100, 100), RGB(0, 0, 0), RGB(200, 200, 200), TRUE);
  CHECK(NearColor(dc.GetPixel(50, 99), RGB(0, 0, 0)));
  CHECK(NearColor(dc.GetPixel(50, 0), RGB(200, 200, 200)));
  CHECK(Near(GetRValue(dc.GetPixel(50, 50)), 100, 4));
  // Left to right, with the first half flat.
  dm.FillGradient(CRect(0, 0, 100, 100), RGB(255, 0, 0), RGB(0, 0, 255), FALSE, 50, 0);
  CHECK(dc.GetPixel(10, 50) == RGB(255, 0, 0) && dc.GetPixel(49, 50) == RGB(255, 0, 0));
  CHECK(NearColor(dc.GetPixel(99, 50), RGB(0, 0, 255)));
  dm.FillGradient2(CRect(0, 0, 100, 100), RGB(0, 0, 0), RGB(0, 255, 0), 45);
  CHECK(GetGValue(dc.GetPixel(95, 5)) > GetGValue(dc.GetPixel(5, 95)));
  // Highlight, gray and mirror.
  dc.FillSolidRect(0, 0, 100, 100, RGB(100, 100, 100));
  dc.FillSolidRect(0, 0, 10, 10, RGB(255, 0, 255));
  dm.HighlightRect(CRect(0, 0, 100, 100), 150, RGB(255, 0, 255));
  CHECK(dc.GetPixel(50, 50) == RGB(150, 150, 150));
  CHECK(dc.GetPixel(5, 5) == RGB(255, 0, 255));
  dc.FillSolidRect(0, 0, 100, 100, RGB(255, 0, 0));
  dm.GrayRect(CRect(0, 0, 50, 100));
  COLORREF clrGray = dc.GetPixel(10, 10);
  CHECK(GetRValue(clrGray) == GetGValue(clrGray) && GetGValue(clrGray) == GetBValue(clrGray));
  CHECK(dc.GetPixel(60, 10) == RGB(255, 0, 0));
  dc.FillSolidRect(0, 0, 100, 100, RGB(255, 255, 255));
  dc.FillSolidRect(0, 0, 20, 100, RGB(0, 0, 0));
  dm.MirrorRect(CRect(0, 0, 100, 100), TRUE);
  CHECK(dc.GetPixel(95, 50) == RGB(0, 0, 0) && dc.GetPixel(5, 50) == RGB(255, 255, 255));
  // A shadow darkens the right and bottom edges outside the rectangle.
  dc.FillSolidRect(0, 0, 100, 100, RGB(200, 200, 200));
  CBitmap bmpBottom, bmpRight;
  CHECK(dm.DrawShadow(CRect(10, 10, 60, 60), 6, 100, 50, &bmpBottom, &bmpRight));
  CHECK(GetRValue(dc.GetPixel(60, 35)) < 200);
  CHECK(GetRValue(dc.GetPixel(35, 60)) < 200);
  CHECK(dc.GetPixel(80, 80) == RGB(200, 200, 200));
  // The saved bitmaps put the background back.
  CHECK(dm.DrawShadow(CRect(10, 10, 60, 60), 6, 100, 50, &bmpBottom, &bmpRight));
  CHECK(dc.GetPixel(60, 35) == RGB(200, 200, 200));
  dm.DrawRect(CRect(0, 0, 10, 10), RGB(0, 255, 0), RGB(0, 0, 255));
  CHECK(dc.GetPixel(5, 5) == RGB(0, 255, 0) && dc.GetPixel(0, 5) == RGB(0, 0, 255));
  dm.DrawLine(0, 20, 50, 20, RGB(1, 2, 3));
  CHECK(dc.GetPixel(25, 20) == RGB(1, 2, 3));
  dc.SelectObject(pOld);
}

// ---------------------------------------------------------------------
// CMFCColorBar, CMFCColorButton and CMFCColorMenuButton

static void TestColorBar(CHostWnd* pHost) {
  TestLog("color bar...");
  CMFCColorBar bar;
  CList<COLORREF, COLORREF> lstDoc;
  lstDoc.AddTail(RGB(1, 2, 3));
  lstDoc.AddTail(RGB(4, 5, 6));
  bar.EnableAutomaticButton(_T("Automatic"), RGB(10, 20, 30));
  bar.EnableOtherButton(_T("More Colors..."), FALSE);
  bar.SetDocumentColors(_T("Document's colors"), lstDoc);
  CHECK(bar.CreateControl(pHost, CRect(10, 10, 170, 250), IDC_COLORBAR, 8));
  CHECK(bar.GetColors().GetSize() == 40);
  CHECK(bar.GetCommandID() == IDC_COLORBAR);
  CString strName;
  CHECK(CMFCColorBar::GetColorName(RGB(255, 0, 0), strName) && strName == _T("Red"));
  CMFCColorBar::SetColorName(RGB(1, 2, 3), _T("Ink"));
  CHECK(CMFCColorBar::GetColorName(RGB(1, 2, 3), strName) && strName == _T("Ink"));

  // A click on the red box (row 2, column 0) chooses red.
  pHost->m_nCmds = 0;
  TestClick(&bar, CPoint(4 + 9, 4 + 22 + 4 + 2 * 18 + 9));
  CHECK(bar.GetColor() == RGB(255, 0, 0));
  CHECK(pHost->m_nCmds == 1 && pHost->m_nLastCmd == IDC_COLORBAR);
  CHECK(CMFCColorMenuButton::GetColorByCmdID(IDC_COLORBAR) == RGB(255, 0, 0));
  // "Automatic" at the top.
  TestClick(&bar, CPoint(40, 10));
  CHECK(bar.GetColor() == (COLORREF)-1);
  // The keyboard: the first box, then right and down, then Enter.
  bar.SendMessage(WM_MOUSELEAVE);
  CHECK(bar.GetHighlightedColor() == (COLORREF)-1);
  bar.SendMessage(WM_KEYDOWN, VK_DOWN);
  CHECK(bar.GetHighlightedColor() == RGB(0, 0, 0));
  bar.SendMessage(WM_KEYDOWN, VK_RIGHT);
  CHECK(bar.GetHighlightedColor() == RGB(153, 51, 0));
  bar.SendMessage(WM_KEYDOWN, VK_DOWN);
  bar.SendMessage(WM_KEYDOWN, VK_RETURN);
  CHECK(bar.GetColor() == RGB(255, 102, 0));
  // A document color, below the standard ones.
  TestClick(&bar, CPoint(4 + 18 + 9, 4 + 22 + 4 + 5 * 18 + 4 + 16 + 9));
  CHECK(bar.GetColor() == RGB(4, 5, 6));
  TestPump();
  TestSaveWindowBitmap(pHost->m_hWnd, _T("fpwidgettest-colorbar.bmp"));
  bar.DestroyWindow();

  // ContextToSize: bigger boxes fill a bigger control.
  CMFCColorBar bar2;
  CHECK(bar2.CreateControl(pHost, CRect(10, 10, 330, 210), IDC_COLORBAR, 8));
  bar2.ContextToSize(TRUE, TRUE);
  TestClick(&bar2, CPoint(160 - 2, 4 + 20));  // column 3 of row 0, centered
  CHECK(bar2.GetColor() == RGB(0, 51, 0) || bar2.GetColor() == RGB(51, 51, 0));
  bar2.DestroyWindow();
}

static void TestColorButton(CHostWnd* pHost) {
  TestLog("color button popup...");
  CMFCColorButton btn;
  CHECK(btn.Create(_T(""), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, CRect(10, 10, 110, 34), pHost, IDC_COLORBTN));
  btn.SetColor(RGB(255, 0, 0));
  btn.EnableAutomaticButton(_T("Automatic"), RGB(0, 0, 0));
  btn.EnableOtherButton(_T("Other..."));
  // The popup's loop takes these: the first box, one right, Enter.
  btn.PostMessage(WM_KEYDOWN, VK_DOWN);
  btn.PostMessage(WM_KEYDOWN, VK_DOWN);
  btn.PostMessage(WM_KEYDOWN, VK_RIGHT);
  btn.PostMessage(WM_KEYDOWN, VK_RETURN);
  pHost->m_nCmds = 0;
  btn.SendMessage(WM_KEYDOWN, VK_DOWN);
  CHECK(btn.GetColor() != RGB(255, 0, 0));
  CHECK(pHost->m_nCmds == 1 && pHost->m_nLastCmd == IDC_COLORBTN);
  // Escape closes it and leaves the color.
  COLORREF clr = btn.GetColor();
  btn.PostMessage(WM_KEYDOWN, VK_ESCAPE);
  btn.SendMessage(WM_KEYDOWN, VK_DOWN);
  CHECK(btn.GetColor() == clr);
  // Up from the first box reaches "Automatic".
  btn.PostMessage(WM_KEYDOWN, VK_DOWN);
  btn.PostMessage(WM_KEYDOWN, VK_UP);
  btn.PostMessage(WM_KEYDOWN, VK_RETURN);
  btn.SendMessage(WM_KEYDOWN, VK_DOWN);
  CHECK(btn.GetColor() == (COLORREF)-1);
  btn.DestroyWindow();
}

// ---------------------------------------------------------------------
// CMFCColorPickerCtrl and CMFCColorDialog

static void TestColorPicker(CHostWnd* pHost) {
  TestLog("color picker...");
  CMFCColorPickerCtrl picker, hex, lum;
  CHECK(picker.Create(_T(""), WS_CHILD | WS_VISIBLE, CRect(10, 10, 210, 160), pHost, IDC_PICKER));
  picker.SetType(CMFCColorPickerCtrl::PICKER);
  picker.SetColor(RGB(255, 0, 0));
  CHECK(Near((int)(picker.GetLuminance() * 100), 50) && Near((int)(picker.GetSaturation() * 100), 100));
  // Top right: hue 1 (red again), full saturation.
  pHost->m_nCmds = 0;
  TestClick(&picker, CPoint(199, 0));
  CHECK(pHost->m_nCmds >= 1 && pHost->m_nLastCmd == IDC_PICKER && pHost->m_nLastCode == BN_CLICKED);
  CHECK(NearColor(picker.GetColor(), RGB(255, 0, 0), 3));
  // A third of the way: green.
  TestClick(&picker, CPoint(66, 0));
  CHECK(GetGValue(picker.GetColor()) > 200 && GetRValue(picker.GetColor()) < 60);
  // The bottom has no saturation: gray.
  TestClick(&picker, CPoint(100, 149));
  CHECK(NearColor(picker.GetColor(), RGB(128, 128, 128), 2));

  CHECK(hex.Create(_T(""), WS_CHILD | WS_VISIBLE, CRect(220, 10, 420, 190), pHost, IDC_HEX));
  hex.SetType(CMFCColorPickerCtrl::HEX);
  CHECK(hex.GetCellCount() == 127);
  // The center is white.
  TestClick(&hex, CPoint(100, 90));
  CHECK(hex.GetColor() == RGB(255, 255, 255));
  // Every cell picks its own color.
  CPoint pt = hex.GetCellCenter(5);
  TestClick(&hex, pt);
  CHECK(hex.GetColor() == hex.GetCellColor(5));
  hex.SendMessage(WM_KEYDOWN, VK_RIGHT);
  CHECK(hex.GetColor() == hex.GetCellColor(5) ? FALSE : TRUE);

  CHECK(lum.Create(_T(""), WS_CHILD | WS_VISIBLE, CRect(430, 10, 460, 190), pHost, IDC_LUM));
  lum.SetType(CMFCColorPickerCtrl::LUMINANCE);
  lum.SetColor(RGB(0, 0, 255));
  TestClick(&lum, CPoint(5, 4));
  CHECK(lum.GetColor() == RGB(255, 255, 255));
  TestClick(&lum, CPoint(5, 175));
  CHECK(lum.GetColor() == RGB(0, 0, 0));
  lum.SetLuminance(.5);
  CHECK(lum.GetColor() == RGB(0, 0, 255));
  TestPump();
  TestSaveWindowBitmap(pHost->m_hWnd, _T("fpwidgettest-picker.bmp"));
  picker.DestroyWindow();
  hex.DestroyWindow();
  lum.DestroyWindow();
}

// Drives the dialog from its own OnInitDialog: types values in, checks
// that the other controls follow, and closes it.
class CTestColorDialog : public CMFCColorDialog {
public:
  CTestColorDialog(COLORREF clr, CWnd* pParent) : CMFCColorDialog(clr, 0, pParent) {}
  virtual BOOL OnInitDialog() {
    CMFCColorDialog::OnInitDialog();
    // The checks run once the dialog is on the screen.
    SetTimer(1, 200, NULL);
    return TRUE;
  }
  virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam) {
    if (message != WM_TIMER || wParam != 1) return CMFCColorDialog::WindowProc(message, wParam, lParam);
    KillTimer(1);
    CHECK(GetDlgItemInt(1010) == 0 && GetDlgItemInt(1012) == 128);
    SetActivePage(1);
    CHECK(GetActivePage() == 1);
    SetDlgItemInt(1010, 255);  // red
    CHECK(GetColor() == RGB(255, 64, 128));
    // HSL's luminance follows: (255 + 64) / 2.
    CHECK(Near((int)GetDlgItemInt(1015), 160, 2));
    SetDlgItemInt(1015, 0);  // the luminance to 0: black
    CHECK(GetColor() == RGB(0, 0, 0));
    SetNewColor(RGB(10, 20, 30));
    CHECK(GetDlgItemInt(1011) == 20);
    TestPump();
    TestSaveWindowBitmap(m_hWnd, _T("fpwidgettest-colordlg.bmp"));
    SetActivePage(0);
    TestPump();
    TestSaveWindowBitmap(m_hWnd, _T("fpwidgettest-colordlg-std.bmp"));
    PostMessage(WM_COMMAND, IDOK);
    return 0;
  }
};

static void TestColorDialog(CHostWnd* pHost) {
  TestLog("color dialog...");
  CTestColorDialog dlg(RGB(0, 64, 128), pHost);
  CHECK(dlg.DoModal() == IDOK);
  CHECK(dlg.GetColor() == RGB(10, 20, 30));
}

// ---------------------------------------------------------------------

class CTestApp : public CWinAppEx {
public:
  virtual BOOL InitInstance() {
    TestOpenLog(_T("fpwidgettest.log"));
    CWinAppEx::InitInstance();
    ::InitCommonControls();
    CHostWnd* pHost = new CHostWnd;
    if (!pHost->Create(NULL, _T("fpwidgettest"), WS_OVERLAPPEDWINDOW, CRect(0, 0, 640, 480))) {
      TestLog("Create failed");
      g_nFailures++;
      return FALSE;
    }
    m_pMainWnd = pHost;
    pHost->ShowWindow(SW_SHOW);
    pHost->UpdateWindow();

    TestDrawingManager();
    TestColorBar(pHost);
    TestColorButton(pHost);
    TestColorPicker(pHost);
    TestColorDialog(pHost);

    pHost->DestroyWindow();
    m_pMainWnd = NULL;
    return FALSE;
  }
  virtual int ExitInstance() {
    CWinAppEx::ExitInstance();
    return TestFinish();
  }
};

CTestApp theApp;
