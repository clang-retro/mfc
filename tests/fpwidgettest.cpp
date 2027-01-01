// fpwidgettest.cpp - the Feature Pack's later widgets: CDrawingManager,
// the color classes (CMFCColorBar as a control and as the popup of a
// CMFCColorButton, CMFCColorPickerCtrl, CMFCColorDialog), and the panes,
// dialogs and views that the other parts of this file test: the caption
// bar, the desktop alert, the tasks pane, the controls of toolbar
// buttons, the Outlook bar and CMFCPropertySheet in each look, CVSListBox and CTabView.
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
// A frame with a caption bar at the top and a tasks pane at the left.

#define IDC_CAPTIONBAR 1101
#define IDC_TASKSPANE 1102
#define ID_CAPTION_BUTTON 32801
#define ID_TASK_OPEN 32810
#define ID_TASK_SAVE 32811
#define ID_TASK_HIDDEN 32812
#define ID_TASK_LINK 32813
#define ID_ALERT_LINK 32820
#define ID_TB_FIND 32830
#define ID_TB_ZOOM 32831
#define ID_TB_FONT 32832
#define ID_TB_SIZE 32833
#define ID_TB_DATE 32834
#define IDC_OUTLOOK 1103
#define ID_OB_INBOX 32840
#define ID_OB_SENT 32841
#define ID_OB_MORE 32842
#define IDD_PAGE_GENERAL 201
#define IDD_PAGE_VIEW 202
#define IDD_PAGE_EDIT 203

class CPaneFrame : public CFrameWndEx {
public:
  CMFCToolBar m_wndToolBar;
  CMFCCaptionBar m_wndCaption;
  CMFCTasksPane m_wndTasks;
  CEdit m_wndEmbedded;
  UINT m_nLastCmd;
  int m_nCmds;
  BOOL m_bSaveEnabled;
  CPaneFrame() : m_nLastCmd(0), m_nCmds(0), m_bSaveEnabled(FALSE) {}
  virtual BOOL OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo) {
    // The save task has a handler that disables it, and a new name.
    if (nID == ID_TASK_SAVE && nCode == CN_UPDATE_COMMAND_UI) {
      ((CCmdUI*)pExtra)->Enable(m_bSaveEnabled);
      ((CCmdUI*)pExtra)->SetText(_T("Save the file"));
      return TRUE;
    }
    if (nID == ID_TASK_OPEN && nCode == CN_UPDATE_COMMAND_UI) {
      ((CCmdUI*)pExtra)->Enable(TRUE);
      return TRUE;
    }
    return CFrameWndEx::OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);
  }
  virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam) {
    if (lParam == 0) {
      m_nLastCmd = LOWORD(wParam);
      m_nCmds++;
    }
    return CFrameWndEx::OnCommand(wParam, lParam);
  }
  int OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CFrameWndEx::OnCreate(lpCreateStruct) == -1) return -1;
    if (!m_wndToolBar.Create(this, AFX_DEFAULT_TOOLBAR_STYLE, AFX_IDW_TOOLBAR)) return -1;
    m_wndToolBar.EnableDocking(CBRS_ALIGN_ANY);
    EnableDocking(CBRS_ALIGN_ANY);
    DockPane(&m_wndToolBar);
    if (!m_wndCaption.Create(WS_CHILD | WS_VISIBLE | CBRS_TOP, this, IDC_CAPTIONBAR, -1, TRUE)) return -1;
    m_wndCaption.SetButton(_T("Enable"), ID_CAPTION_BUTTON, CMFCCaptionBar::ALIGN_LEFT, FALSE);
    m_wndCaption.SetText(_T("The document is read-only."), CMFCCaptionBar::ALIGN_LEFT);
    m_wndCaption.SetIcon(::LoadIcon(NULL, IDI_INFORMATION), CMFCCaptionBar::ALIGN_LEFT);
    if (!m_wndTasks.Create(_T("Tasks"), this, CRect(0, 0, 200, 300), TRUE, IDC_TASKSPANE,
                           WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | CBRS_LEFT | CBRS_FLOAT_MULTI))
      return -1;
    m_wndTasks.EnableDocking(CBRS_ALIGN_ANY);
    DockPane(&m_wndTasks);
    return 0;
  }
  DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CPaneFrame, CFrameWndEx)
  ON_WM_CREATE()
END_MESSAGE_MAP()

// Finds a task's point in its pane: the middle of its text's start.
static CPoint TaskPoint(CMFCTasksPane& pane, int nGroup, int nTask) {
  CRect r = pane.GetTask(nGroup, nTask)->m_rect;
  return CPoint(r.left + 4, r.CenterPoint().y);
}

static void TestCaptionBar(CPaneFrame* pFrame) {
  CMFCCaptionBar& bar = pFrame->m_wndCaption;
  CHECK(bar.IsMessageBarMode());
  CHECK(bar.GetText() == _T("The document is read-only."));
  CRect rectBar;
  bar.GetClientRect(rectBar);
  TestLog("caption bar %dx%d", rectBar.Width(), rectBar.Height());
  CHECK(rectBar.Height() >= 16 && rectBar.Width() > 300);
  // The icon, the text and the button all go at the left, in that order.
  CRect rImg = bar.GetImageRect(), rText = bar.GetTextRect(), rBtn = bar.GetButtonRect();
  TestLog("image %d..%d text %d..%d button %d..%d close %d", rImg.left, rImg.right, rText.left, rText.right,
          rBtn.left, rBtn.right, bar.GetCloseButtonRect().left);
  CHECK(!rImg.IsRectEmpty() && !rText.IsRectEmpty() && !rBtn.IsRectEmpty());
  CHECK(rImg.right <= rText.left + 1);
  CHECK(!bar.GetCloseButtonRect().IsRectEmpty());
  CHECK(bar.GetCloseButtonRect().left >= rText.right - 1);
  TestSaveWindowBitmap(bar.m_hWnd, _T("fpwidgettest-captionbar.bmp"));

  // The button sends its command to the frame.
  int nCmds = pFrame->m_nCmds;
  TestClick(&bar, rBtn.CenterPoint());
  CHECK(pFrame->m_nCmds == nCmds + 1 && pFrame->m_nLastCmd == ID_CAPTION_BUTTON);
  // A disabled button does nothing.
  bar.EnableButton(FALSE);
  TestClick(&bar, rBtn.CenterPoint());
  CHECK(pFrame->m_nCmds == nCmds + 1);
  bar.EnableButton(TRUE);

  // The close button hides the bar, and the frame gives its place away.
  CRect rectView;
  pFrame->GetClientRect(rectView);
  TestClick(&bar, bar.GetCloseButtonRect().CenterPoint());
  TestPump();
  CHECK(!bar.IsWindowVisible());
  bar.ShowPane(TRUE, FALSE, FALSE);
  pFrame->RecalcLayout();
  TestPump();
  CHECK(bar.IsWindowVisible());
}

/// Lets the tasks pane's animation run to its end (at most 2 seconds).
static void WaitTasksAnimation(CMFCTasksPane& pane) {
  for (int i = 0; i < 200 && pane._IsAnimating(); i++) {
    ::Sleep(10);
    TestPump();
  }
}

static void TestTasksPane(CPaneFrame* pFrame) {
  CMFCTasksPane& pane = pFrame->m_wndTasks;
  int g0 = pane.AddGroup(_T("File tasks"), FALSE, TRUE);
  pane.AddTask(g0, _T("Open a file"), -1, ID_TASK_OPEN);
  pane.AddTask(g0, _T("Save"), -1, ID_TASK_SAVE);
  pane.AddSeparator(g0);
  pane.AddTask(g0, _T("Hidden task"), -1, ID_TASK_HIDDEN);
  pane.AddLabel(g0, _T("A label"), -1, TRUE);
  int g1 = pane.AddGroup(_T("Details"));
  pFrame->m_wndEmbedded.Create(WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, CRect(0, 0, 10, 10), &pane, 2001);
  pFrame->m_wndEmbedded.SetFont(&afxGlobalData.fontRegular);
  pFrame->m_wndEmbedded.SetWindowText(_T("An edit in a group"));
  pane.AddWindow(g1, pFrame->m_wndEmbedded.m_hWnd, 24);
  int nPage = pane.AddPage(_T("More"));
  int g2 = pane.AddGroup(nPage, _T("Other page"));
  pane.AddTask(g2, _T("A link on page 2"), -1, ID_TASK_LINK);
  int g3 = pane.AddGroup(_T("Bottom group"), TRUE);
  pane.AddTask(g3, _T("Go to page 2"), -1, ID_TASK_LINK);
  pane.EnableNavigationToolbar(TRUE);
  pFrame->RecalcLayout();
  TestPump();

  CHECK(pane.GetGroupCount() == 4 && pane.GetPagesCount() == 2);
  CHECK(pane.GetTaskCount(g0) == 5);
  int nGroup = -1, nTask = -1;
  CHECK(pane.GetTaskLocation((UINT)ID_TASK_HIDDEN, nGroup, nTask) && nGroup == g0 && nTask == 3);
  CHECK(pane.GetTaskLocation(pFrame->m_wndEmbedded.m_hWnd, nGroup, nTask) && nGroup == g1 && nTask == 0);
  CHECK(pane.GetTask(g0, 2)->IsSeparator() && pane.GetTask(g0, 4)->IsLabel());

  // The layout: groups top to bottom, the bottom group last, the tasks
  // inside their group, and the window where its task is.
  CMFCTasksPaneTaskGroup* p0 = pane.GetTaskGroup(g0);
  CMFCTasksPaneTaskGroup* p1 = pane.GetTaskGroup(g1);
  CMFCTasksPaneTaskGroup* p3 = pane.GetTaskGroup(g3);
  TestLog("groups: %d..%d, %d..%d, bottom %d", p0->m_rect.top, p0->m_rectGroup.bottom, p1->m_rect.top,
          p1->m_rectGroup.bottom, p3->m_rect.top);
  CHECK(p0->m_rect.top >= 24);
  CHECK(p0->m_rectGroup.top == p0->m_rect.bottom && p1->m_rect.top > p0->m_rectGroup.bottom);
  CHECK(p3->m_rect.top > p1->m_rectGroup.bottom);
  CHECK(pane.GetTaskGroup(g2)->m_rect.IsRectEmpty());
  CHECK(p0->m_rectGroup.PtInRect(pane.GetTask(g0, 1)->m_rect.CenterPoint()));
  CRect rEdit;
  pFrame->m_wndEmbedded.GetWindowRect(rEdit);
  pane.ScreenToClient(rEdit);
  CHECK(pFrame->m_wndEmbedded.IsWindowVisible() && rEdit == pane.GetTask(g1, 0)->m_rect);

  // The command handlers: save goes gray and takes a new name.
  pane.OnUpdateCmdUI(pFrame, TRUE);
  CHECK(!pane.GetTask(g0, 1)->m_bEnabled && pane.GetTask(g0, 1)->m_strName == _T("Save the file"));
  CHECK(pane.GetTask(g0, 0)->m_bEnabled);
  TestPump();
  TestSaveWindowBitmap(pane.m_hWnd, _T("fpwidgettest-taskspane.bmp"));

  // A click on a task sends its command; a disabled one does nothing.
  int nCmds = pFrame->m_nCmds;
  CHECK(pane.TaskHitTest(TaskPoint(pane, g0, 0)) == pane.GetTask(g0, 0));
  TestClick(&pane, TaskPoint(pane, g0, 0));
  CHECK(pFrame->m_nCmds == nCmds + 1 && pFrame->m_nLastCmd == ID_TASK_OPEN);
  TestClick(&pane, TaskPoint(pane, g0, 1));
  CHECK(pFrame->m_nCmds == nCmds + 1);
  // A label is not a link.
  CHECK(pane.TaskHitTest(TaskPoint(pane, g0, 4)) == NULL);

  // Hide a task: the ones under it move up.
  int yLabel = pane.GetTask(g0, 4)->m_rect.top;
  pane.ShowTask(g0, 3, FALSE);
  CHECK(pane.GetTask(g0, 3)->m_rect.IsRectEmpty() && pane.GetTask(g0, 4)->m_rect.top < yLabel);
  pane.ShowTaskByCmdId(ID_TASK_HIDDEN, TRUE);
  CHECK(pane.GetTask(g0, 4)->m_rect.top == yLabel);

  // A click on a caption collapses the group and hides its window. The
  // group closes a step at a time; the groups under it follow.
  CHECK(pane.IsAnimationEnabled());
  CHECK(pane.GroupCaptionHitTest(p1->m_rect.CenterPoint()) == p1);
  int cyOpen = p1->m_rectGroup.Height(), yBottomOpen = p3->m_rect.top;
  TestClick(&pane, p1->m_rect.CenterPoint());
  CHECK(p1->m_bIsCollapsed && !pFrame->m_wndEmbedded.IsWindowVisible() && pane._IsAnimating());
  for (int i = 0; i < 100 && p1->m_rectGroup.Height() >= cyOpen; i++) {
    ::Sleep(10);
    TestPump();
  }
  TestLog("tasks animation: %d of %d", p1->m_rectGroup.Height(), cyOpen);
  CHECK(p1->m_rectGroup.Height() < cyOpen && (p1->m_rectGroup.Height() > 0 || !pane._IsAnimating()));
  CHECK(p3->m_rect.top < yBottomOpen);
  WaitTasksAnimation(pane);
  CHECK(!pane._IsAnimating() && p1->m_rectGroup.Height() == 0);
  CHECK(p3->m_rect.top < p1->m_rect.bottom + 30);
  TestClick(&pane, p1->m_rect.CenterPoint());
  CHECK(!p1->m_bIsCollapsed && pane._IsAnimating() && !pFrame->m_wndEmbedded.IsWindowVisible());
  WaitTasksAnimation(pane);
  CHECK(pFrame->m_wndEmbedded.IsWindowVisible() && p1->m_rectGroup.Height() == cyOpen);
  CHECK(p3->m_rect.top == yBottomOpen);
  // Without animation the group closes at once.
  pane.EnableAnimation(FALSE);
  TestClick(&pane, p1->m_rect.CenterPoint());
  CHECK(p1->m_bIsCollapsed && !pane._IsAnimating() && p1->m_rectGroup.Height() == 0);
  TestClick(&pane, p1->m_rect.CenterPoint());
  CHECK(!p1->m_bIsCollapsed && pFrame->m_wndEmbedded.IsWindowVisible());
  pane.EnableAnimation(TRUE);

  // The pages and the history: page 2, back, forward, home.
  pane.SetActivePage(nPage);
  CHECK(pane.GetActivePage() == nPage && !pane.GetTaskGroup(g2)->m_rect.IsRectEmpty());
  CHECK(p0->m_rect.IsRectEmpty() && !pFrame->m_wndEmbedded.IsWindowVisible());
  CString strCaption;
  pane.GetWindowText(strCaption);
  CHECK(strCaption == _T("More"));
  CStringList lst;
  pane.GetPreviousPages(lst);
  CHECK(lst.GetCount() == 1);
  TestClick(&pane, pane.GetNavigationButtonRect(0).CenterPoint());
  CHECK(pane.GetActivePage() == 0);
  pane.GetNextPages(lst);
  CHECK(lst.GetCount() == 1 && lst.GetHead() == _T("More"));
  TestClick(&pane, pane.GetNavigationButtonRect(1).CenterPoint());
  CHECK(pane.GetActivePage() == nPage);
  TestClick(&pane, pane.GetNavigationButtonRect(2).CenterPoint());
  CHECK(pane.GetActivePage() == 0);
  pane.GetWindowText(strCaption);
  CHECK(strCaption == _T("Tasks"));

  // Scroll buttons when the groups do not fit: add tasks.
  CHECK(pane.GetScrollButtonRect(1).IsRectEmpty());
  for (int i = 0; i < 12; i++) pane.AddTask(g1, _T("Filler task"), -1, ID_TASK_OPEN);
  CHECK(pane.GetScrollButtonRect(1).IsRectEmpty() == FALSE);
  CHECK(pane.GetScrollButtonRect(0).IsRectEmpty());
  int yTop = p0->m_rect.top;
  TestClick(&pane, pane.GetScrollButtonRect(1).CenterPoint());
  CHECK(pane.GetScrollOffset() > 0 && p0->m_rect.top < yTop);
  CHECK(!pane.GetScrollButtonRect(0).IsRectEmpty());
  pane.SendMessage(WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), 0);
  CHECK(pane.GetScrollOffset() == 0 && p0->m_rect.top == yTop);
  TestSaveWindowBitmap(pane.m_hWnd, _T("fpwidgettest-taskspane-scroll.bmp"));
  pane.RemoveAllTasks(g1);
  CHECK(pane.GetScrollButtonRect(1).IsRectEmpty());

  // Remove the second page: its group goes too.
  pane.RemovePage(nPage);
  CHECK(pane.GetPagesCount() == 1 && pane.GetGroupCount() == 3);
  pane.RemoveGroup(pane.GetGroupCount() - 1);
  CHECK(pane.GetGroupCount() == 2);
}

// The controls of toolbar buttons: edit, spin edit, font, font size, date.
static void TestToolBarControls(CPaneFrame* pFrame) {
  CMFCToolBar& bar = pFrame->m_wndToolBar;
  bar.InsertButton(CMFCToolBarEditBoxButton(ID_TB_FIND, -1, ES_AUTOHSCROLL, 100));
  CMFCToolBarSpinEditBoxButton spin(ID_TB_ZOOM, -1, ES_AUTOHSCROLL | ES_NUMBER, 60);
  spin.SetRange(1, 10);
  bar.InsertButton(spin);
  bar.InsertButton(CMFCToolBarFontComboBox(ID_TB_FONT, -1, TRUETYPE_FONTTYPE | RASTER_FONTTYPE | DEVICE_FONTTYPE,
                                           DEFAULT_CHARSET, CBS_DROPDOWN, 140));
  bar.InsertButton(CMFCToolBarFontSizeComboBox(ID_TB_SIZE, -1, CBS_DROPDOWN, 50));
  bar.InsertButton(CMFCToolBarDateTimeCtrl(ID_TB_DATE, -1, DTS_SHORTDATEFORMAT, 110));
  bar.InsertButton(CMFCToolBarEditBoxButton(ID_TB_FIND, -1, ES_AUTOHSCROLL, 80));
  pFrame->RecalcLayout();
  TestPump();

  // The edit box: its text sends the command, and the other edit box of
  // the command follows. Text set by the program sends nothing.
  CMFCToolBarEditBoxButton* pFind = CMFCToolBarEditBoxButton::GetByCmd(ID_TB_FIND);
  CHECK(pFind != NULL && pFind->GetEditBox() != NULL && pFind->GetEditBox()->IsWindowVisible());
  CMFCToolBarEditBoxButton* pFind2 = DYNAMIC_DOWNCAST(CMFCToolBarEditBoxButton, bar.GetButton(bar.GetCount() - 1));
  CHECK(pFind2 != NULL && pFind2 != pFind);
  int nCmds = pFrame->m_nCmds;
  CHECK(CMFCToolBarEditBoxButton::SetContentsAll(ID_TB_FIND, _T("first")));
  CHECK(pFrame->m_nCmds == nCmds);
  CString str;
  pFind2->GetEditBox()->GetWindowText(str);
  CHECK(str == _T("first"));
  pFind->GetEditBox()->SetWindowText(_T("typed"));
  TestLog("edit: %d commands, last %u", pFrame->m_nCmds - nCmds, pFrame->m_nLastCmd);
  CHECK(pFrame->m_nCmds > nCmds && pFrame->m_nLastCmd == ID_TB_FIND);
  CHECK(pFind->GetContents() == _T("typed") && pFind2->GetContents() == _T("typed"));
  CHECK(CMFCToolBarEditBoxButton::GetContentsAll(ID_TB_FIND) == _T("typed"));
  // Its place: in the button, in the bar.
  CRect rEdit;
  pFind->GetEditBox()->GetWindowRect(rEdit);
  bar.ScreenToClient(rEdit);
  CHECK(pFind->Rect().PtInRect(rEdit.CenterPoint()));

  // The spin edit: the spin sets the number in the edit.
  CMFCToolBarSpinEditBoxButton* pSpin =
      DYNAMIC_DOWNCAST(CMFCToolBarSpinEditBoxButton, bar.GetButton(bar.CommandToIndex(ID_TB_ZOOM)));
  CHECK(pSpin != NULL && pSpin->GetSpinControl()->GetSafeHwnd() != NULL);
  int nMin = 0, nMax = 0;
  pSpin->GetRange(nMin, nMax);
  CHECK(nMin == 1 && nMax == 10);
  CHECK(pSpin->GetSpinControl()->IsWindowVisible());
  CRect rSpin;
  pSpin->GetSpinControl()->GetWindowRect(rSpin);
  pSpin->GetEditBox()->GetWindowRect(rEdit);
  CHECK(rSpin.left >= rEdit.right - 1 && Near(rSpin.top, rEdit.top, 1));
  nCmds = pFrame->m_nCmds;
  pSpin->GetSpinControl()->SetPos32(7);
  pSpin->GetEditBox()->GetWindowText(str);
  TestLog("spin: text '%s'", (LPCSTR)CStringA(str));
  CHECK(str == _T("7") && pSpin->GetContents() == _T("7"));
  CHECK(pFrame->m_nCmds > nCmds && pFrame->m_nLastCmd == ID_TB_ZOOM);

  // The fonts.
  CMFCToolBarFontComboBox* pFont =
      DYNAMIC_DOWNCAST(CMFCToolBarFontComboBox, bar.GetButton(bar.CommandToIndex(ID_TB_FONT)));
  CHECK(pFont != NULL && pFont->GetCount() > 0);
  CHECK(pFont->GetComboBox() != NULL && pFont->GetComboBox()->GetCount() == pFont->GetCount());
  CString strFace = pFont->GetFontDesc(0)->m_strName;
  TestLog("fonts: %d, first '%s'", (int)pFont->GetCount(), (LPCSTR)CStringA(strFace));
  CHECK(pFont->SetFont(strFace, DEFAULT_CHARSET, TRUE) && pFont->GetCurSel() == 0);
  CHECK(pFont->SetFont(strFace.Left(2)) && pFont->GetFontDesc()->m_strName.Left(2).CompareNoCase(strFace.Left(2)) == 0);
  CHECK(!pFont->SetFont(_T("No Such Font Here"), DEFAULT_CHARSET, TRUE));
  // A pick from the list sends the command.
  nCmds = pFrame->m_nCmds;
  int iPick = pFont->GetCount() > 1 ? 1 : 0;
  pFont->GetComboBox()->SetCurSel(iPick);
  bar.SendMessage(WM_COMMAND, MAKEWPARAM(ID_TB_FONT, CBN_SELENDOK), (LPARAM)pFont->GetHwnd());
  CHECK(pFrame->m_nCmds == nCmds + 1 && pFrame->m_nLastCmd == ID_TB_FONT && pFont->GetCurSel() == iPick);

  // The sizes of the font.
  CMFCToolBarFontSizeComboBox* pSize =
      DYNAMIC_DOWNCAST(CMFCToolBarFontSizeComboBox, bar.GetButton(bar.CommandToIndex(ID_TB_SIZE)));
  CHECK(pSize != NULL);
  pSize->RebuildFontSizes(strFace);
  TestLog("sizes: %d", (int)pSize->GetCount());
  CHECK(pSize->GetCount() > 0);
  pSize->RebuildFontSizes(_T(""));
  CHECK(pSize->GetCount() == 16 && CString(pSize->GetItem(0)) == _T("8") && CString(pSize->GetItem(15)) == _T("72"));
  pSize->SetTwipSize(240);
  CHECK(pSize->GetTwipSize() == 240 && pSize->GetCurSel() == 4);
  pSize->SetText(_T("10.5"));
  CHECK(pSize->GetTwipSize() == 210 && pSize->GetCurSel() < 0);
  pSize->SetText(_T("big"));
  CHECK(pSize->GetTwipSize() == -1);
  pSize->SetText(_T(""));
  CHECK(pSize->GetTwipSize() == -2);
  pSize->SetTwipSize(240);

  // The date: set and read it; a change in the picker sends the command.
  CMFCToolBarDateTimeCtrl* pDate = CMFCToolBarDateTimeCtrl::GetByCmd(ID_TB_DATE);
  CHECK(pDate != NULL && pDate->GetDateTimeCtrl() != NULL);
  CHECK(pDate->SetTime(COleDateTime(2027, 1, 1, 0, 0, 0)));
  COleDateTime t = CMFCToolBarDateTimeCtrl::GetTimeAll(ID_TB_DATE);
  CHECK(t.GetYear() == 2027 && t.GetMonth() == 1 && t.GetDay() == 1);
  SYSTEMTIME st = {2026, 12, 4, 24, 0, 0, 0, 0};
  pDate->GetDateTimeCtrl()->SetTime(&st);
  nCmds = pFrame->m_nCmds;
  NMDATETIMECHANGE nm;
  memset(&nm, 0, sizeof(nm));
  nm.nmhdr.hwndFrom = pDate->GetHwnd();
  nm.nmhdr.idFrom = ID_TB_DATE;
  nm.nmhdr.code = DTN_DATETIMECHANGE;
  nm.st = st;
  bar.SendMessage(WM_NOTIFY, ID_TB_DATE, (LPARAM)&nm);
  CHECK(pFrame->m_nCmds == nCmds + 1 && pFrame->m_nLastCmd == ID_TB_DATE);
  CTime ct;
  CHECK(pDate->GetTime(ct) == GDT_VALID && ct.GetYear() == 2026 && ct.GetMonth() == 12 && ct.GetDay() == 24);

  // Disabled buttons disable their controls.
  pFind->EnableWindow(FALSE);
  CHECK(!pFind->GetEditBox()->IsWindowEnabled());
  pFind->EnableWindow(TRUE);
  TestPump();
  TestSaveWindowBitmap(bar.m_hWnd, _T("fpwidgettest-toolbar.bmp"));
}

// ---------------------------------------------------------------------
// A frame with an Outlook bar: two pages of large buttons and a list.

// An Outlook bar that counts its page animations.
class CTestOutlookBar : public CMFCOutlookBar {
public:
  int m_nBefore, m_nAfter;
  BOOL m_bAllow;
  CTestOutlookBar() : m_nBefore(0), m_nAfter(0), m_bAllow(TRUE) {}
  virtual BOOL OnBeforeAnimation(int) {
    m_nBefore++;
    return m_bAllow;
  }
  virtual void OnAfterAnimation(int) { m_nAfter++; }
};

class COutlookFrame : public CFrameWndEx {
public:
  CTestOutlookBar m_wndOutlook;
  CListBox m_wndList;
  CMFCOutlookBarPane* m_pMail;
  CMFCOutlookBarPane* m_pMore;
  BOOL m_b2003;
  UINT m_nLastCmd;
  int m_nCmds;
  COutlookFrame(BOOL b2003) : m_pMail(NULL), m_pMore(NULL), m_b2003(b2003), m_nLastCmd(0), m_nCmds(0) {}
  virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam) {
    if (lParam == 0) {
      m_nLastCmd = LOWORD(wParam);
      m_nCmds++;
    }
    return CFrameWndEx::OnCommand(wParam, lParam);
  }
  int OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CFrameWndEx::OnCreate(lpCreateStruct) == -1) return -1;
    EnableDocking(CBRS_ALIGN_ANY);
    m_wndOutlook.SetMode2003(m_b2003);
    if (!m_wndOutlook.Create(_T("Shortcuts"), this, CRect(0, 0, 160, 360), IDC_OUTLOOK,
                             WS_CHILD | WS_VISIBLE | CBRS_LEFT))
      return -1;
    m_wndOutlook.EnableDocking(CBRS_ALIGN_LEFT);
    DockPane(&m_wndOutlook);
    HICON hInfo = ::LoadIcon(NULL, IDI_INFORMATION), hWarn = ::LoadIcon(NULL, IDI_WARNING);
    m_pMail = m_wndOutlook.CreateCustomPage(_T("Mail"));
    m_pMail->AddButton(hInfo, _T("Inbox"), ID_OB_INBOX);
    m_pMail->AddButton(hWarn, _T("Sent"), ID_OB_SENT);
    m_wndList.Create(WS_CHILD | LBS_NOINTEGRALHEIGHT, CRect(0, 0, 10, 10), this, 2002);
    m_wndList.SetFont(&afxGlobalData.fontRegular);
    m_wndList.AddString(_T("Folder one"));
    m_wndList.AddString(_T("Folder two"));
    m_wndOutlook.GetOutlookTabCtrl()->AddControl(&m_wndList, _T("Folders"));
    m_pMore = m_wndOutlook.CreateCustomPage(_T("More"));
    for (int i = 0; i < 8; i++) m_pMore->AddButton(i % 2 ? hInfo : hWarn, _T("Shortcut"), ID_OB_MORE);
    return 0;
  }
  DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(COutlookFrame, CFrameWndEx)
  ON_WM_CREATE()
END_MESSAGE_MAP()

static COutlookFrame* MakeOutlookFrame(BOOL b2003) {
  COutlookFrame* pFrame = new COutlookFrame(b2003);
  if (!pFrame->Create(NULL, _T("fpwidgettest outlook"), WS_OVERLAPPEDWINDOW, CRect(0, 0, 480, 400))) return NULL;
  pFrame->ShowWindow(SW_SHOW);
  pFrame->RecalcLayout();
  TestPump();
  return pFrame;
}

static void TestOutlookBar() {
  COutlookFrame* pFrame = MakeOutlookFrame(FALSE);
  CHECK(pFrame != NULL);
  if (pFrame == NULL) return;
  CMFCOutlookBarTabCtrl* pTabs = pFrame->m_wndOutlook.GetOutlookTabCtrl();
  CHECK(pTabs != NULL && pTabs->GetTabsNum() == 3 && !pTabs->IsMode2003());
  // The last page made is active; its button and those above it are at
  // the top.
  CHECK(pTabs->GetActiveTab() == 2);
  pTabs->SetActiveTab(0);
  TestPump();
  CRect r0, r1, r2, rWnd, rClient;
  pTabs->GetTabRect(0, r0);
  pTabs->GetTabRect(1, r1);
  pTabs->GetTabRect(2, r2);
  pTabs->GetWndArea(rWnd);
  pTabs->GetClientRect(rClient);
  TestLog("outlook: tabs %d, %d, %d; page %d..%d of %d", r0.top, r1.top, r2.top, rWnd.top, rWnd.bottom,
          rClient.bottom);
  CHECK(r0.top == rClient.top && rWnd.top == r0.bottom && r1.top == rWnd.bottom && r2.top == r1.bottom);
  CHECK(r2.bottom == rClient.bottom);
  CRect rMail;
  pFrame->m_pMail->GetWindowRect(rMail);
  pTabs->ScreenToClient(rMail);
  CHECK(pFrame->m_pMail->IsWindowVisible() && rMail == rWnd && !pFrame->m_wndList.IsWindowVisible());

  // The large buttons: a click sends the command to the frame.
  CMFCOutlookBarPane* pMail = pFrame->m_pMail;
  CHECK(pMail->GetCount() == 2 && pMail->GetImageSize().cx > 0);
  CRect rInbox;
  pMail->GetItemRect(0, rInbox);
  CHECK(rInbox.Height() > pMail->GetImageSize().cy);
  CMFCToolBarButton* pInbox = pMail->GetButton(0);
  CHECK(pInbox != NULL && pInbox->m_strText == _T("Inbox"));
  TestClick(pMail, rInbox.CenterPoint());
  TestLog("outlook: %d commands, last %u", pFrame->m_nCmds, pFrame->m_nLastCmd);
  CHECK(pFrame->m_nCmds == 1 && pFrame->m_nLastCmd == ID_OB_INBOX);
  TestSaveWindowBitmap(pFrame->m_wndOutlook.m_hWnd, _T("fpwidgettest-outlook.bmp"));

  // A click on a page button shows the page; the list's button moves up.
  TestClick(pTabs, r1.CenterPoint());
  CHECK(pTabs->GetActiveTab() == 1 && pFrame->m_wndList.IsWindowVisible() && !pMail->IsWindowVisible());
  CRect r1b;
  pTabs->GetTabRect(1, r1b);
  CHECK(r1b.top == r0.bottom);

  // With animation the buttons slide; the bar can say no.
  CMFCOutlookBarTabCtrl::EnableAnimation(TRUE);
  CHECK(CMFCOutlookBarTabCtrl::IsAnimation());
  DWORD dwStart = ::GetTickCount();
  CHECK(pTabs->SetActiveTab(0));
  DWORD dwTime = ::GetTickCount() - dwStart;
  TestLog("outlook animation: %u ms", (unsigned)dwTime);
  CHECK(pFrame->m_wndOutlook.m_nBefore == 1 && pFrame->m_wndOutlook.m_nAfter == 1);
  CRect r1c;
  pTabs->GetTabRect(1, r1c);
  CHECK(r1c == r1 && pMail->IsWindowVisible() && !pFrame->m_wndList.IsWindowVisible());
  pFrame->m_wndOutlook.m_bAllow = FALSE;
  CHECK(pTabs->SetActiveTab(1) && pTabs->GetActiveTab() == 1);
  CHECK(pFrame->m_wndOutlook.m_nBefore == 2 && pFrame->m_wndOutlook.m_nAfter == 1);
  CMFCOutlookBarTabCtrl::EnableAnimation(FALSE);

  // The page of many buttons scrolls.
  pTabs->SetActiveTab(2);
  TestPump();
  CMFCOutlookBarPane* pMore = pFrame->m_pMore;
  CHECK(pMore->CanScrollDown() && !pMore->CanScrollUp() && !pMore->GetScrollButtonRect(FALSE).IsRectEmpty());
  TestClick(pMore, pMore->GetScrollButtonRect(FALSE).CenterPoint());
  CHECK(pMore->GetScrollOffset() == 1 && pMore->CanScrollUp());
  CRect rFirst;
  pMore->GetItemRect(0, rFirst);
  CHECK(rFirst.IsRectEmpty());
  pMore->SendMessage(WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), 0);
  CHECK(pMore->GetScrollOffset() == 0);
  // A page the bar made can be removed; the others stay.
  CHECK(!pFrame->m_wndOutlook.RemoveCustomPage(1, NULL));
  CHECK(pFrame->m_wndOutlook.RemoveCustomPage(2, NULL) && pTabs->GetTabsNum() == 2);
  pFrame->DestroyWindow();

  // The 2003 mode: a caption, the page, a splitter and the buttons.
  pFrame = MakeOutlookFrame(TRUE);
  CHECK(pFrame != NULL);
  if (pFrame == NULL) return;
  pTabs = pFrame->m_wndOutlook.GetOutlookTabCtrl();
  CHECK(pTabs->IsMode2003());
  pTabs->SetActiveTab(0);
  TestPump();
  pTabs->GetClientRect(rClient);
  pTabs->GetWndArea(rWnd);
  CRect rCaption = pTabs->GetCaptionRect(), rSplit = pTabs->GetSplitterRect();
  pTabs->GetTabRect(0, r0);
  pTabs->GetTabRect(2, r2);
  TestLog("outlook 2003: caption %d..%d page ..%d splitter %d..%d buttons %d..%d", rCaption.top, rCaption.bottom,
          rWnd.bottom, rSplit.top, rSplit.bottom, r0.top, r2.bottom);
  CHECK(!rCaption.IsRectEmpty() && rWnd.top == rCaption.bottom && rSplit.top == rWnd.bottom);
  CHECK(r0.top == rSplit.bottom && r2.bottom == rClient.bottom);
  // Fewer wide buttons: the others go to the row of small ones.
  CHECK(pTabs->CanShowFewerPageButtons() && !pTabs->CanShowMorePageButtons());
  pTabs->SetVisiblePageButtons(1);
  pTabs->GetTabRect(1, r1);
  pTabs->GetTabRect(2, r2);
  pTabs->GetTabRect(0, r0);
  CHECK(r1.Width() < r0.Width() && r1.top == r2.top && r2.left > r1.left && r1.top >= r0.bottom);
  TestClick(pTabs, r2.CenterPoint());
  CHECK(pTabs->GetActiveTab() == 2);
  // Drag the splitter up by two buttons' height: three wide buttons.
  rSplit = pTabs->GetSplitterRect();
  CPoint pt = rSplit.CenterPoint();
  pTabs->SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(pt.x, pt.y));
  pt.y -= 2 * pTabs->GetPageButtonHeight();
  pTabs->SendMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(pt.x, pt.y));
  pTabs->SendMessage(WM_LBUTTONUP, 0, MAKELPARAM(pt.x, pt.y));
  TestLog("outlook 2003: %d wide buttons after the drag", pTabs->GetVisiblePageButtons());
  CHECK(pTabs->GetVisiblePageButtons() == 3);
  pTabs->SetVisiblePageButtons(2);
  pTabs->SetActiveTab(0);
  TestPump();
  TestSaveWindowBitmap(pFrame->m_wndOutlook.m_hWnd, _T("fpwidgettest-outlook2003.bmp"));
  pFrame->DestroyWindow();
}

// ---------------------------------------------------------------------
// CMFCPropertySheet in each look. The sheet checks itself from a timer,
// then closes.

class CTestSheet : public CMFCPropertySheet {
public:
  CMFCPropertyPage m_page1, m_page2, m_page3;
  LPCTSTR m_pszShot;
  BOOL m_bChecked;
  CTestSheet(PropSheetLook look, LPCTSTR pszShot, int nHeader = 0)
      : CMFCPropertySheet(_T("Options")), m_page1(IDD_PAGE_GENERAL), m_page2(IDD_PAGE_VIEW), m_page3(IDD_PAGE_EDIT),
        m_pszShot(pszShot), m_bChecked(FALSE) {
    SetLook(look, 110);
    if (nHeader > 0) EnablePageHeader(nHeader);
    if (look == PropSheetLook_Tree) {
      CMFCPropertySheetCategoryInfo* pApp = AddTreeCategory(_T("Program"));
      CMFCPropertySheetCategoryInfo* pDoc = AddTreeCategory(_T("Documents"));
      AddPageToTree(pApp, &m_page1);
      AddPageToTree(pApp, &m_page2);
      AddPageToTree(pDoc, &m_page3);
    } else {
      AddPage(&m_page1);
      AddPage(&m_page2);
      AddPage(&m_page3);
    }
  }
  virtual BOOL OnInitDialog() {
    BOOL b = CMFCPropertySheet::OnInitDialog();
    SetTimer(1, 200, NULL);
    return b;
  }
  // The page is where the sheet wants it.
  BOOL PageInPlace() {
    CRect r;
    GetActivePage()->GetWindowRect(r);
    ScreenToClient(r);
    return r == m_rectPage;
  }
  void Check() {
    CRect rectPage = m_rectPage;
    TestLog("sheet look %d: page %d,%d %dx%d", (int)m_look, rectPage.left, rectPage.top, rectPage.Width(),
            rectPage.Height());
    CHECK(GetActiveIndex() == 0);
    switch (m_look) {
      case PropSheetLook_Tabs:
        CHECK(GetTabControl()->IsWindowVisible() && !m_rectHeader.IsRectEmpty());
        CHECK(PageInPlace() && m_rectPage.top >= m_rectHeader.bottom);
        SetActivePage(1);
        CHECK(GetActiveIndex() == 1 && PageInPlace());
        break;
      case PropSheetLook_List: {
        CHECK(!GetTabControl()->IsWindowVisible());
        CHECK(m_wndList.IsWindowVisible() && m_wndList.GetCount() == 3 && m_wndList.GetCurSel() == 0);
        CString str;
        m_wndList.GetText(2, str);
        CHECK(str == _T("Editing"));
        CRect rList;
        m_wndList.GetWindowRect(rList);
        ScreenToClient(rList);
        CHECK(rList.right < m_rectPage.left && PageInPlace());
        m_wndList.SetCurSel(2);
        SendMessage(WM_COMMAND, MAKEWPARAM(0x7F01, LBN_SELCHANGE), (LPARAM)m_wndList.m_hWnd);
        CHECK(GetActiveIndex() == 2 && PageInPlace());
        SetActivePage(1);
        CHECK(m_wndList.GetCurSel() == 1 && PageInPlace());
        break;
      }
      case PropSheetLook_Tree: {
        CHECK(m_wndTree.IsWindowVisible() && m_wndTree.GetCount() == 5);
        HTREEITEM hDoc = m_wndTree.GetNextSiblingItem(m_wndTree.GetRootItem());
        HTREEITEM hPage1 = m_wndTree.GetChildItem(m_wndTree.GetRootItem());
        HTREEITEM hPage2 = m_wndTree.GetNextSiblingItem(hPage1);
        CHECK(m_wndTree.GetItemText(hPage2) == _T("View"));
        CHECK(hDoc != NULL && m_wndTree.GetItemText(hDoc) == _T("Documents"));
        CHECK(m_wndTree.GetSelectedItem() == hPage1);
        // A category picks its first page.
        m_wndTree.SelectItem(hDoc);
        CHECK(GetActiveIndex() == 2 && PageInPlace());
        m_wndTree.SelectItem(hPage2);
        CHECK(GetActiveIndex() == 1 && PageInPlace());
        SetActivePage(0);
        CHECK(m_wndTree.GetSelectedItem() == hPage1);
        break;
      }
      case PropSheetLook_OutlookBar: {
        CHECK(m_pWndOutlook != NULL && m_pWndOutlook->IsWindowVisible() && m_pWndOutlook->GetCount() == 3);
        CHECK(m_pWndOutlook->GetButton(0)->m_nStyle & TBBS_CHECKED);
        CRect rButton;
        m_pWndOutlook->GetItemRect(2, rButton);
        TestClick(m_pWndOutlook, rButton.CenterPoint());
        CHECK(GetActiveIndex() == 2 && PageInPlace());
        CHECK((m_pWndOutlook->GetButton(2)->m_nStyle & TBBS_CHECKED) && !(m_pWndOutlook->GetButton(0)->m_nStyle & TBBS_CHECKED));
        break;
      }
      case PropSheetLook_OneNoteTabs: {
        CHECK(m_wndTab.IsWindowVisible() && m_wndTab.GetTabsNum() == 3 && m_wndTab.GetActiveTab() == 0);
        CRect rTabs;
        m_wndTab.GetWindowRect(rTabs);
        ScreenToClient(rTabs);
        CHECK(rTabs.bottom <= m_rectPage.top && PageInPlace());
        m_wndTab.SetActiveTab(2);
        CHECK(GetActiveIndex() == 2 && PageInPlace());
        SetActivePage(1);
        CHECK(m_wndTab.GetActiveTab() == 1);
        break;
      }
    }
    SetActivePage(0);
    TestPump();
    TestSaveWindowBitmap(m_hWnd, m_pszShot);
    m_bChecked = TRUE;
  }
  virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_TIMER && wParam == 1) {
      KillTimer(1);
      Check();
      PressButton(PSBTN_CANCEL);
      return 0;
    }
    return CMFCPropertySheet::WindowProc(message, wParam, lParam);
  }
};

static void TestPropertySheets() {
  struct {
    CMFCPropertySheet::PropSheetLook look;
    LPCTSTR pszShot;
    int nHeader;
  } looks[] = {
      {CMFCPropertySheet::PropSheetLook_Tabs, _T("fpwidgettest-sheet-tabs.bmp"), 30},
      {CMFCPropertySheet::PropSheetLook_List, _T("fpwidgettest-sheet-list.bmp"), 0},
      {CMFCPropertySheet::PropSheetLook_Tree, _T("fpwidgettest-sheet-tree.bmp"), 30},
      {CMFCPropertySheet::PropSheetLook_OutlookBar, _T("fpwidgettest-sheet-outlook.bmp"), 0},
      {CMFCPropertySheet::PropSheetLook_OneNoteTabs, _T("fpwidgettest-sheet-onenote.bmp"), 0},
  };
  for (auto& l : looks) {
    CTestSheet sheet(l.look, l.pszShot, l.nHeader);
    sheet.DoModal();
    CHECK(sheet.m_bChecked);
  }
}

// ---------------------------------------------------------------------
// CVSListBox: the buttons, the keys and the edit of a new item.

class CTestVSListBox : public CVSListBox {
public:
  int m_nAdded, m_nRenamed, m_nMovedUp, m_nMovedDown, m_nBeforeRemove, m_nBrowse;
  CTestVSListBox() : m_nAdded(0), m_nRenamed(0), m_nMovedUp(0), m_nMovedDown(0), m_nBeforeRemove(0), m_nBrowse(0) {}
  virtual void OnAfterAddItem(int) { m_nAdded++; }
  virtual void OnAfterRenameItem(int) { m_nRenamed++; }
  virtual void OnAfterMoveItemUp(int) { m_nMovedUp++; }
  virtual void OnAfterMoveItemDown(int) { m_nMovedDown++; }
  virtual BOOL OnBeforeRemoveItem(int) { return ++m_nBeforeRemove > 0; }
  virtual void OnBrowse() { m_nBrowse++; }
  CString Items() {
    CString str;
    for (int i = 0; i < GetCount(); i++) str += (i ? _T(",") : _T("")) + GetItemText(i);
    return str;
  }
  void ClickButton(UINT uiID) { TestClick(this, GetButtonRect(GetButtonNum(uiID)).CenterPoint()); }
  CToolTipCtrl& ToolTip() { return m_wndToolTip; }
  // Types text into the edit of the item and presses a key.
  void FinishEdit(LPCTSTR pszText, UINT nKey) {
    CEdit* pEdit = GetListCtrl()->GetEditControl();
    CHECK(pEdit != NULL);
    if (pEdit == NULL) return;
    pEdit->SetWindowText(pszText);
    pEdit->SendMessage(WM_KEYDOWN, nKey, 0);
    TestPump();
  }
};

static void TestVSListBox(CHostWnd* pHost) {
  CTestVSListBox lb;
  CHECK(lb.Create(_T("Include directories:"), WS_CHILD | WS_VISIBLE, CRect(10, 10, 310, 210), pHost, 300));
  lb.SetFont(&afxGlobalData.fontRegular);
  lb.SetStandardButtons();
  CHECK(lb.GetButtonsCount() == 4 && lb.GetButtonNum(AFX_VSLISTBOX_BTN_DOWN_ID) == 3);
  CRect rNew = lb.GetButtonRect(0), rDown = lb.GetButtonRect(3);
  CHECK(rDown.right < 300 && rDown.right > 290 && rNew.right == lb.GetButtonRect(1).left);
  CRect rList;
  lb.GetListCtrl()->GetWindowRect(rList);
  lb.ScreenToClient(rList);
  CHECK(rList.top >= rDown.bottom && rList.bottom == 200);
  // Each button has its tip at its place.
  CHECK(lb.ToolTip().GetSafeHwnd() != NULL && lb.ToolTip().GetToolCount() == 4);
  CString strTip;
  lb.ToolTip().GetText(strTip, &lb, 1);
  CHECK(strTip == _T("New (Insert)"));
  CToolInfo ti;
  CHECK(lb.ToolTip().GetToolInfo(ti, &lb, 4) && CRect(ti.rect) == rDown);

  lb.AddItem(_T("alpha"), 1);
  lb.AddItem(_T("beta"), 2);
  lb.AddItem(_T("gamma"), 3);
  CHECK(lb.GetCount() == 3 && lb.GetSelItem() == -1);
  lb.SelectItem(0);
  lb.ClickButton(AFX_VSLISTBOX_BTN_DOWN_ID);
  CHECK(lb.Items() == _T("beta,alpha,gamma") && lb.GetSelItem() == 1 && lb.GetItemData(1) == 1);
  CHECK(lb.m_nMovedDown == 1);
  lb.ClickButton(AFX_VSLISTBOX_BTN_UP_ID);
  CHECK(lb.Items() == _T("alpha,beta,gamma") && lb.GetSelItem() == 0 && lb.m_nMovedUp == 1);
  // Up at the top does nothing.
  lb.ClickButton(AFX_VSLISTBOX_BTN_UP_ID);
  CHECK(lb.m_nMovedUp == 1);
  lb.SelectItem(1);
  lb.ClickButton(AFX_VSLISTBOX_BTN_DELETE_ID);
  CHECK(lb.Items() == _T("alpha,gamma") && lb.GetSelItem() == 1 && lb.m_nBeforeRemove == 1);

  // New: an empty item to edit. Enter keeps the text.
  lb.ClickButton(AFX_VSLISTBOX_BTN_NEW_ID);
  CHECK(lb.GetCount() == 3 && lb.GetSelItem() == 2);
  lb.FinishEdit(_T("delta"), VK_RETURN);
  CHECK(lb.Items() == _T("alpha,gamma,delta") && lb.m_nAdded == 1);
  // A new item with no text goes away.
  lb.ClickButton(AFX_VSLISTBOX_BTN_NEW_ID);
  lb.FinishEdit(_T(""), VK_RETURN);
  CHECK(lb.Items() == _T("alpha,gamma,delta") && lb.m_nAdded == 1);
  // A rename, then one that is canceled.
  lb.EditItem(0);
  lb.FinishEdit(_T("omega"), VK_RETURN);
  CHECK(lb.Items() == _T("omega,gamma,delta") && lb.m_nRenamed == 1);
  lb.EditItem(0);
  lb.FinishEdit(_T("xyz"), VK_ESCAPE);
  CHECK(lb.GetItemText(0) == _T("omega") && lb.m_nRenamed == 1);

  // The keys of the buttons, in the list.
  NMLVKEYDOWN kd;
  memset(&kd, 0, sizeof(kd));
  kd.hdr.hwndFrom = lb.GetListCtrl()->m_hWnd;
  kd.hdr.idFrom = 1;
  kd.hdr.code = LVN_KEYDOWN;
  kd.wVKey = VK_DELETE;
  lb.SelectItem(1);
  lb.SendMessage(WM_NOTIFY, 1, (LPARAM)&kd);
  CHECK(lb.Items() == _T("omega,delta"));
  kd.wVKey = VK_INSERT;
  lb.SendMessage(WM_NOTIFY, 1, (LPARAM)&kd);
  lb.FinishEdit(_T("epsilon"), VK_RETURN);
  CHECK(lb.Items() == _T("omega,delta,epsilon") && lb.m_nAdded == 2);

  // With a browse button, the edit of an item gets one.
  lb.EnableBrowseButton();
  lb.SelectItem(1);
  lb.EditItem(1);
  CEdit* pEdit = lb.GetListCtrl()->GetEditControl();
  CHECK(pEdit != NULL);
  if (pEdit != NULL) {
    CRect rWnd, rClient;
    pEdit->GetWindowRect(rWnd);
    pEdit->GetClientRect(rClient);
    TestLog("vslist edit %d wide, client %d", rWnd.Width(), rClient.Width());
    CHECK(rWnd.Width() - rClient.Width() > 10);
    TestSaveWindowBitmap(lb.m_hWnd, _T("fpwidgettest-vslist-edit.bmp"));
  }
  lb.FinishEdit(_T("zeta"), VK_RETURN);
  CHECK(lb.Items() == _T("omega,zeta,epsilon") && lb.m_nRenamed == 2);

  lb.SelectItem(0);
  TestPump();
  TestSaveWindowBitmap(lb.m_hWnd, _T("fpwidgettest-vslist.bmp"));
  lb.DestroyWindow();
}

// ---------------------------------------------------------------------
// CTabView: views on tabs, in a frame with a document.

class CTestDoc : public CDocument {};

class CColorView : public CView {
public:
  COLORREF m_clr;
  LPCTSTR m_pszText;
  CColorView(COLORREF clr, LPCTSTR pszText) : m_clr(clr), m_pszText(pszText) {}
  virtual void OnDraw(CDC* pDC) {
    CRect r;
    GetClientRect(r);
    pDC->FillSolidRect(r, m_clr);
    pDC->SetBkMode(TRANSPARENT);
    pDC->TextOut(10, 10, m_pszText);
  }
};
class CRedView : public CColorView {
  DECLARE_DYNCREATE(CRedView)
public:
  CRedView() : CColorView(RGB(255, 220, 220), _T("The red view")) {}
};
IMPLEMENT_DYNCREATE(CRedView, CView)
class CBlueView : public CColorView {
  DECLARE_DYNCREATE(CBlueView)
public:
  CBlueView() : CColorView(RGB(220, 220, 255), _T("The blue view")) {}
};
IMPLEMENT_DYNCREATE(CBlueView, CView)
class CGreenView : public CColorView {
  DECLARE_DYNCREATE(CGreenView)
public:
  CGreenView() : CColorView(RGB(220, 255, 220), _T("The green view")) {}
};
IMPLEMENT_DYNCREATE(CGreenView, CView)

class CTestTabView : public CTabView {
  DECLARE_DYNCREATE(CTestTabView)
public:
  int m_nActivations;
  CView* m_pLastActivated;
  CTestTabView() : m_nActivations(0), m_pLastActivated(NULL) {}
  virtual void OnActivateView(CView* pView) {
    m_nActivations++;
    m_pLastActivated = pView;
  }
  afx_msg int OnCreate(LPCREATESTRUCT lpcs) {
    if (CTabView::OnCreate(lpcs) == -1) return -1;
    AddView(RUNTIME_CLASS(CRedView), _T("Red"));
    AddView(RUNTIME_CLASS(CBlueView), _T("Blue"));
    return 0;
  }
  DECLARE_MESSAGE_MAP()
};
IMPLEMENT_DYNCREATE(CTestTabView, CTabView)
BEGIN_MESSAGE_MAP(CTestTabView, CTabView)
  ON_WM_CREATE()
END_MESSAGE_MAP()

static void TestTabView() {
  CTestDoc* pDoc = new CTestDoc;
  CCreateContext ctx;
  ctx.m_pNewViewClass = RUNTIME_CLASS(CTestTabView);
  ctx.m_pCurrentDoc = pDoc;
  CFrameWnd* pFrame = new CFrameWnd;
  if (!pFrame->Create(NULL, _T("fpwidgettest tab view"), WS_OVERLAPPEDWINDOW, CRect(0, 0, 400, 300), NULL, NULL, 0,
                      &ctx)) {
    TestLog("Create of the tab view frame failed");
    g_nFailures++;
    return;
  }
  pFrame->InitialUpdateFrame(pDoc, TRUE);
  TestPump();
  CTestTabView* pTabView = DYNAMIC_DOWNCAST(CTestTabView, pFrame->GetDescendantWindow(AFX_IDW_PANE_FIRST, TRUE));
  CHECK(pTabView != NULL);
  if (pTabView == NULL) return;
  CMFCTabCtrl& tabs = pTabView->GetTabControl();
  CHECK(tabs.GetTabsNum() == 2 && tabs.GetActiveTab() == 0);
  CView* pRed = pTabView->GetActiveView();
  CHECK(pRed != NULL && pRed->IsKindOf(RUNTIME_CLASS(CRedView)));
  CHECK(pFrame->GetActiveView() == pRed && pTabView->m_pLastActivated == pRed);
  CView* pBlue = (CView*)tabs.GetTabWnd(1);
  CHECK(pRed->GetDocument() == pDoc && pBlue->GetDocument() == pDoc);
  int nViews = 0;
  for (POSITION pos = pDoc->GetFirstViewPosition(); pos != NULL; pDoc->GetNextView(pos)) nViews++;
  CHECK(nViews == 3);
  // The tabs fill the view, the active view shows.
  CRect rView, rTabs;
  pTabView->GetClientRect(rView);
  tabs.GetWindowRect(rTabs);
  CHECK(rTabs.Width() == rView.Width() && rTabs.Height() == rView.Height());
  CHECK(pRed->IsWindowVisible() && !pBlue->IsWindowVisible());

  CHECK(pTabView->SetActiveView(1));
  CHECK(pFrame->GetActiveView() == pBlue && pTabView->m_pLastActivated == pBlue && pBlue->IsWindowVisible());
  CHECK(pTabView->FindTab(pBlue->m_hWnd) == 1 && pTabView->FindTab(pFrame->m_hWnd) == -1);

  // A click on a tab.
  CRect rTab;
  tabs.GetTabRect(0, rTab);
  TestClick(&tabs, rTab.CenterPoint());
  CHECK(pFrame->GetActiveView() == pRed);

  // Insert a view in the middle, then remove it.
  CHECK(pTabView->AddView(RUNTIME_CLASS(CGreenView), _T("Green"), 1) == 1);
  CString strLabel;
  tabs.GetTabLabel(1, strLabel);
  CHECK(tabs.GetTabsNum() == 3 && strLabel == _T("Green") && tabs.GetTabWnd(2) == pBlue);
  CView* pGreen = (CView*)tabs.GetTabWnd(1);
  CHECK(pGreen->GetDocument() == pDoc);
  pTabView->SetActiveView(1);
  CHECK(pFrame->GetActiveView() == pGreen);
  TestPump();
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpwidgettest-tabview.bmp"));
  CHECK(pTabView->RemoveView(1));
  CHECK(tabs.GetTabsNum() == 2 && pFrame->GetActiveView() != pGreen && pFrame->GetActiveView() != NULL);
  nViews = 0;
  for (POSITION pos = pDoc->GetFirstViewPosition(); pos != NULL; pDoc->GetNextView(pos)) nViews++;
  CHECK(nViews == 3);
  TestLog("tab view: %d activations", pTabView->m_nActivations);
  pFrame->DestroyWindow();
}

// An alert whose link sends a command to the host.
static void TestDesktopAlert(CHostWnd* pHost) {
  CMFCDesktopAlertWndInfo info;
  info.m_hIcon = ::LoadIcon(NULL, IDI_INFORMATION);
  info.m_strText = _T("You have a new message.");
  info.m_strURL = _T("Open the message");
  info.m_nURLCmdID = ID_ALERT_LINK;
  CMFCDesktopAlertWnd* pAlert = new CMFCDesktopAlertWnd;
  pAlert->SetAnimationType(CMFCPopupMenu::NO_ANIMATION);
  pAlert->SetAutoCloseTime(0);
  CHECK(pAlert->Create(pHost, info));
  pAlert->SetWindowText(_T("Mail"));
  TestPump();
  HWND hAlert = pAlert->m_hWnd;
  CHECK(::IsWindowVisible(hAlert));
  // At the bottom right of the work area.
  CRect rect, rectWork;
  pAlert->GetWindowRect(rect);
  ::SystemParametersInfo(SPI_GETWORKAREA, 0, &rectWork, 0);
  if (rectWork.IsRectEmpty()) rectWork.SetRect(0, 0, ::GetSystemMetrics(SM_CXSCREEN), ::GetSystemMetrics(SM_CYSCREEN));
  TestLog("alert %d,%d %dx%d", rect.left, rect.top, rect.Width(), rect.Height());
  CHECK(Near(rect.right, rectWork.right - 4, 2) && Near(rect.bottom, rectWork.bottom - 4, 2));
  CHECK(pAlert->GetDialog() != NULL && pAlert->GetDialog()->GetSafeHwnd() != NULL);
  CHECK(!pAlert->GetCloseButtonRect().IsRectEmpty() && pAlert->GetMenuButtonRect().IsRectEmpty());
  TestSaveWindowBitmap(pAlert->m_hWnd, _T("fpwidgettest-alert.bmp"));

  // The link sends its command to the owner, and closes the alert.
  pHost->m_nLastCmd = 0;
  // The link is the dialog's only button.
  HWND hLink = NULL;
  for (HWND h = ::GetWindow(pAlert->GetDialog()->m_hWnd, GW_CHILD); h != NULL; h = ::GetWindow(h, GW_HWNDNEXT))
    if (CWnd::FromHandlePermanent(h) != NULL && CWnd::FromHandlePermanent(h)->IsKindOf(RUNTIME_CLASS(CMFCLinkCtrl)))
      hLink = h;
  CHECK(hLink != NULL);
  pAlert->GetDialog()->SendMessage(WM_COMMAND, MAKEWPARAM(::GetDlgCtrlID(hLink), BN_CLICKED), (LPARAM)hLink);
  TestPump();
  CHECK(pHost->m_nLastCmd == ID_ALERT_LINK);
  CHECK(!::IsWindow(hAlert));

  // A second alert opens where the last one was; its close button closes it.
  pAlert = new CMFCDesktopAlertWnd;
  pAlert->SetAnimationType(CMFCPopupMenu::NO_ANIMATION);
  pAlert->SetAutoCloseTime(0);
  CHECK(pAlert->Create(pHost, info));
  hAlert = pAlert->m_hWnd;
  CRect rect2;
  pAlert->GetWindowRect(rect2);
  CHECK(rect2.TopLeft() == rect.TopLeft());
  TestClick(pAlert, pAlert->GetCloseButtonRect().CenterPoint());
  TestPump();
  CHECK(!::IsWindow(hAlert));

  // A fading alert that closes by itself.
  pAlert = new CMFCDesktopAlertWnd;
  pAlert->SetAnimationType(CMFCPopupMenu::FADE);
  pAlert->SetAnimationSpeed(80);
  pAlert->SetAutoCloseTime(300);
  CHECK(pAlert->Create(pHost, info, NULL, CPoint(20, 20)));
  hAlert = pAlert->m_hWnd;
  pAlert->GetWindowRect(rect);
  CHECK(rect.TopLeft() == CPoint(20, 20));
  DWORD dwStart = ::GetTickCount();
  while (::IsWindow(hAlert) && ::GetTickCount() - dwStart < 3000) {
    TestPump();
    ::Sleep(10);
  }
  CHECK(!::IsWindow(hAlert));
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
    TestDesktopAlert(pHost);

    CPaneFrame* pFrame = new CPaneFrame;
    if (!pFrame->Create(NULL, _T("fpwidgettest panes"), WS_OVERLAPPEDWINDOW, CRect(0, 0, 640, 480))) {
      TestLog("Create of the pane frame failed");
      g_nFailures++;
    } else {
      pFrame->ShowWindow(SW_SHOW);
      pFrame->UpdateWindow();
      pFrame->RecalcLayout();
      TestPump();
      TestCaptionBar(pFrame);
      TestToolBarControls(pFrame);
      TestTasksPane(pFrame);
      pFrame->DestroyWindow();
    }
    TestOutlookBar();
    TestPropertySheets();
    TestVSListBox(pHost);
    TestTabView();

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
