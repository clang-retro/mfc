// layouttest.cpp - dynamic layout (MFC 14): a dialog that takes its
// layout from its AFX_DIALOG_LAYOUT resource, its controls moved and
// sized by their percentages as it grows, and kept in place below its
// first size; dialogs with no layout and with one that moves nothing; and
// a window whose layout the program builds with AddItem, an item added
// after the window grew following like the others, and a least size of
// the program's.
#include <afxwin.h>
#include "layouttest.h"
#include "testutil.h"

// A child's rectangle in its parent's client coordinates.
static CRect ChildRect(CWnd* pParent, UINT nID) {
  CRect rect;
  CWnd* pChild = pParent->GetDlgItem(nID);
  if (pChild == NULL) return rect;
  pChild->GetWindowRect(&rect);
  pParent->ScreenToClient(&rect);
  return rect;
}

// Grows (or shrinks) the window's client area by cx, cy from its size
// now.
static void Grow(CWnd* pWnd, int cx, int cy) {
  CRect rect;
  pWnd->GetWindowRect(&rect);
  pWnd->SetWindowPos(NULL, 0, 0, rect.Width() + cx, rect.Height() + cy, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

static void TestSettings() {
  TestLog("settings...");
  CMFCDynamicLayout::MoveSettings move = CMFCDynamicLayout::MoveHorizontal(150);
  CHECK(move.m_nXRatio == 100 && move.m_nYRatio == 0 && move.IsHorizontal() && !move.IsVertical());
  move = CMFCDynamicLayout::MoveHorizontalAndVertical(-5, 40);
  CHECK(move.m_nXRatio == 0 && move.m_nYRatio == 40 && !move.IsHorizontal() && move.IsVertical());
  CHECK(CMFCDynamicLayout::MoveNone().IsNone());
  CMFCDynamicLayout::SizeSettings size = CMFCDynamicLayout::SizeVertical(25);
  CHECK(size.m_nXRatio == 0 && size.m_nYRatio == 25 && !size.IsNone());
  CHECK(CMFCDynamicLayout::SizeNone().IsNone());
}

static void TestDialog() {
  TestLog("dialog...");
  CDialog dlg;
  CHECK(dlg.Create(IDD_LAYOUT));
  CHECK(dlg.IsDynamicLayoutEnabled());
  CMFCDynamicLayout* pLayout = dlg.GetDynamicLayout();
  CHECK(pLayout != NULL && pLayout->GetHostWnd() == &dlg && !pLayout->IsEmpty());
  // The label moves nothing, so it is not in the layout.
  CHECK(!pLayout->HasItem(dlg.GetDlgItem(IDC_LABEL)->m_hWnd));
  CHECK(pLayout->HasItem(dlg.GetDlgItem(IDC_EDIT)->m_hWnd));
  CRect rectHost;
  pLayout->GetHostWndRect(rectHost);
  CHECK(pLayout->GetMinSize() == rectHost.Size());

  CRect rcLabel = ChildRect(&dlg, IDC_LABEL), rcEdit = ChildRect(&dlg, IDC_EDIT), rcList = ChildRect(&dlg, IDC_LIST),
        rcHalf = ChildRect(&dlg, IDC_HALF), rcOK = ChildRect(&dlg, IDOK);
  Grow(&dlg, 100, 60);
  CHECK(ChildRect(&dlg, IDC_LABEL) == rcLabel);
  CRect rc = ChildRect(&dlg, IDC_EDIT);
  CHECK(rc.TopLeft() == rcEdit.TopLeft() && rc.Width() == rcEdit.Width() + 100 && rc.Height() == rcEdit.Height());
  rc = ChildRect(&dlg, IDC_LIST);
  CHECK(rc.TopLeft() == rcList.TopLeft() && rc.Width() == rcList.Width() + 100 &&
        rc.Height() == rcList.Height() + 60);
  rc = ChildRect(&dlg, IDC_HALF);
  CHECK(rc.left == rcHalf.left + 50 && rc.top == rcHalf.top + 60 && rc.Size() == rcHalf.Size());
  rc = ChildRect(&dlg, IDOK);
  CHECK(rc.left == rcOK.left + 100 && rc.top == rcOK.top + 60 && rc.Size() == rcOK.Size());
  TestSaveWindowBitmap(dlg.m_hWnd, _T("layouttest.bmp"));

  // Back, and then smaller than at first: the controls stay where they
  // began.
  Grow(&dlg, -100, -60);
  CHECK(ChildRect(&dlg, IDC_EDIT) == rcEdit && ChildRect(&dlg, IDOK) == rcOK);
  Grow(&dlg, -40, -20);
  CHECK(ChildRect(&dlg, IDC_LIST) == rcList && ChildRect(&dlg, IDOK) == rcOK);

  // Turned off, the controls stay put.
  Grow(&dlg, 40, 20);
  dlg.EnableDynamicLayout(FALSE);
  CHECK(!dlg.IsDynamicLayoutEnabled() && dlg.GetDynamicLayout() == NULL);
  Grow(&dlg, 50, 50);
  CHECK(ChildRect(&dlg, IDOK) == rcOK);
  dlg.DestroyWindow();
}

static void TestNoLayout() {
  TestLog("no layout...");
  CDialog dlg;
  CHECK(dlg.Create(IDD_NOLAYOUT));
  CHECK(!dlg.IsDynamicLayoutEnabled());
  CRect rcOK = ChildRect(&dlg, IDOK);
  Grow(&dlg, 30, 30);
  CHECK(ChildRect(&dlg, IDOK) == rcOK);
  dlg.DestroyWindow();

  // A layout in which nothing moves is none.
  CDialog dlgZero;
  CHECK(dlgZero.Create(IDD_ZEROLAYOUT));
  CHECK(!dlgZero.IsDynamicLayoutEnabled());
  dlgZero.DestroyWindow();
}

static void TestProgram() {
  TestLog("program...");
  CWnd wnd;
  CHECK(wnd.CreateEx(0, AfxRegisterWndClass(0), _T("layouttest"), WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                     CRect(0, 0, 300, 200), NULL, 0));
  CButton btnOK, btnBottom, btnLate;
  CEdit edit;
  CHECK(btnOK.Create(_T("OK"), WS_CHILD | WS_VISIBLE, CRect(200, 120, 260, 144), &wnd, IDOK));
  CHECK(btnBottom.Create(_T("Bottom"), WS_CHILD | WS_VISIBLE, CRect(10, 120, 70, 144), &wnd, 10));
  CHECK(edit.Create(WS_CHILD | WS_VISIBLE | WS_BORDER, CRect(10, 10, 260, 30), &wnd, 11));
  CHECK(btnLate.Create(_T("Late"), WS_CHILD | WS_VISIBLE, CRect(100, 120, 160, 144), &wnd, 12));
  CHECK(!wnd.IsDynamicLayoutEnabled());
  wnd.EnableDynamicLayout();
  CMFCDynamicLayout* pLayout = wnd.GetDynamicLayout();
  CHECK(pLayout != NULL && pLayout->IsEmpty());
  CHECK(pLayout->AddItem(IDOK, CMFCDynamicLayout::MoveHorizontalAndVertical(100, 100),
                         CMFCDynamicLayout::SizeNone()));
  CHECK(pLayout->AddItem(btnBottom.m_hWnd, CMFCDynamicLayout::MoveVertical(100), CMFCDynamicLayout::SizeNone()));
  CHECK(pLayout->AddItem(11, CMFCDynamicLayout::MoveNone(), CMFCDynamicLayout::SizeHorizontal(50)));
  // Not twice, not a window that is not a child, not a missing ID.
  CHECK(!pLayout->AddItem(IDOK, CMFCDynamicLayout::MoveNone(), CMFCDynamicLayout::SizeNone()));
  CHECK(!pLayout->AddItem(wnd.m_hWnd, CMFCDynamicLayout::MoveNone(), CMFCDynamicLayout::SizeNone()));
  CHECK(!pLayout->AddItem(999, CMFCDynamicLayout::MoveNone(), CMFCDynamicLayout::SizeNone()));
  CHECK(pLayout->HasItem(btnOK.m_hWnd) && !pLayout->HasItem(btnLate.m_hWnd));

  Grow(&wnd, 80, 40);
  CHECK(ChildRect(&wnd, IDOK) == CRect(280, 160, 340, 184));
  CHECK(ChildRect(&wnd, 10) == CRect(10, 160, 70, 184));
  CHECK(ChildRect(&wnd, 11) == CRect(10, 10, 300, 30));
  CHECK(ChildRect(&wnd, 12) == CRect(100, 120, 160, 144));
  // Added now, at the larger size, it follows from here as the others do.
  CHECK(pLayout->AddItem(btnLate.m_hWnd, CMFCDynamicLayout::MoveVertical(100), CMFCDynamicLayout::SizeNone()));
  Grow(&wnd, -80, -40);
  CHECK(ChildRect(&wnd, 12) == CRect(100, 80, 160, 104));
  CHECK(ChildRect(&wnd, IDOK) == CRect(200, 120, 260, 144));
  CHECK(ChildRect(&wnd, 11) == CRect(10, 10, 260, 30));

  // A least size of the program's, below the first one.
  pLayout->SetMinSize(pLayout->GetMinSize() - CSize(20, 20));
  Grow(&wnd, -50, -50);
  CHECK(ChildRect(&wnd, IDOK) == CRect(180, 100, 240, 124));
  CHECK(ChildRect(&wnd, 10) == CRect(10, 100, 70, 124));
  wnd.DestroyWindow();
  CHECK(wnd.GetDynamicLayout() == NULL);
}

class CTestApp : public CWinApp {
public:
  virtual BOOL InitInstance() {
    TestOpenLog(_T("layouttest.log"));
    TestSettings();
    TestDialog();
    TestNoLayout();
    TestProgram();
    return FALSE;
  }
  virtual int ExitInstance() {
    CWinApp::ExitInstance();
    return TestFinish();
  }
};

CTestApp theApp;
