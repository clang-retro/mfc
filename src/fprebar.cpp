// fprebar.cpp - CMFCReBar, a rebar control as a Feature Pack pane.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxrebar.h>
#include <afxdockingmanager.h>

IMPLEMENT_DYNAMIC(CMFCReBar, CPane)

BEGIN_MESSAGE_MAP(CMFCReBar, CPane)
  ON_WM_PAINT()
  ON_WM_ERASEBKGND()
  ON_NOTIFY_REFLECT(RBN_HEIGHTCHANGE, OnHeightChange)
END_MESSAGE_MAP()

CMFCReBar::CMFCReBar() {}

CMFCReBar::~CMFCReBar() {}

BOOL CMFCReBar::Create(CWnd* pParentWnd, DWORD dwCtrlStyle, DWORD dwStyle, UINT nID) {
  // The docking manager places and sizes the bar, not the control itself.
  DWORD dwWndStyle = (dwStyle & ~CBRS_ALL) | dwCtrlStyle | CCS_NODIVIDER | CCS_NOPARENTALIGN | CCS_NORESIZE;
  if (dwStyle & (CBRS_ALIGN_LEFT | CBRS_ALIGN_RIGHT)) dwWndStyle |= CCS_VERT;
  if (!AfxDeferRegisterClass(AFX_WNDCOMMCTL_COOL_REG)) AfxDeferRegisterClass(AFX_WNDCOMMCTLS_REG);
  m_dwStyle = dwStyle & CBRS_ALL;
  if (!CPane::CreateEx(0, REBARCLASSNAME, dwWndStyle, CRect(0, 0, 0, 0), pParentWnd, nID, 0)) return FALSE;
  SetPaneAlignment(dwStyle & CBRS_ALIGN_ANY);
  REBARINFO rbi;
  memset(&rbi, 0, sizeof(rbi));
  rbi.cbSize = sizeof(rbi);
  SendMessage(RB_SETBARINFO, 0, (LPARAM)&rbi);
  SetOwner(pParentWnd);
  return TRUE;
}

BOOL CMFCReBar::AddBar(CWnd* pBar, LPCTSTR pszText, CBitmap* pbmp, DWORD dwStyle) {
  REBARBANDINFO rbbi;
  _AfxReBarBandInfo(&rbbi, pszText, pbmp, dwStyle);
  if (pBar == NULL || pBar->GetSafeHwnd() == NULL) return FALSE;
  CSize size;
  CBasePane* pPane = DYNAMIC_DOWNCAST(CBasePane, pBar);
  if (pPane != NULL) {
    // The band holds it now; the docking manager no longer places it.
    CDockingManager* pManager = GetDockingManager();
    if (pManager != NULL) pManager->RemovePaneFromDockManager(pPane, FALSE, FALSE, FALSE, NULL);
    pPane->SetPaneAlignment(GetCurrentAlignment());
    pPane->SetOwner(GetOwner());
    size = pPane->CalcFixedLayout(FALSE, IsHorizontal());
  } else {
    CRect rect;
    pBar->GetWindowRect(&rect);
    size = rect.Size();
  }
  return _AfxReBarInsertBand(this, pBar, &rbbi, size);
}

BOOL CMFCReBar::AddBar(CWnd* pBar, COLORREF clrFore, COLORREF clrBack, LPCTSTR pszText, DWORD dwStyle) {
  // The same band as the other AddBar, then its colors.
  if (!AddBar(pBar, pszText, NULL, dwStyle)) return FALSE;
  REBARBANDINFO rbbi;
  memset(&rbbi, 0, sizeof(rbbi));
  rbbi.cbSize = sizeof(rbbi);
  rbbi.fMask = RBBIM_COLORS;
  rbbi.clrFore = clrFore;
  rbbi.clrBack = clrBack;
  SendMessage(RB_SETBANDINFO, (WPARAM)(SendMessage(RB_GETBANDCOUNT) - 1), (LPARAM)&rbbi);
  return TRUE;
}

void CMFCReBar::SetBarAlignment(DWORD dwAlignment) {
  SetPaneAlignment(dwAlignment & CBRS_ALIGN_ANY);
  ModifyStyle(CCS_VERT, (dwAlignment & CBRS_ORIENT_VERT) ? CCS_VERT : 0);
  int nBands = (int)SendMessage(RB_GETBANDCOUNT);
  for (int i = 0; i < nBands; i++) {
    REBARBANDINFO rbbi;
    memset(&rbbi, 0, sizeof(rbbi));
    rbbi.cbSize = sizeof(rbbi);
    rbbi.fMask = RBBIM_CHILD;
    SendMessage(RB_GETBANDINFO, i, (LPARAM)&rbbi);
    CBasePane* pPane = DYNAMIC_DOWNCAST(CBasePane, CWnd::FromHandlePermanent(rbbi.hwndChild));
    if (pPane != NULL) pPane->SetPaneAlignment(dwAlignment & CBRS_ALIGN_ANY);
    if (rbbi.hwndChild != NULL) _UpdateBandSize(CWnd::FromHandle(rbbi.hwndChild));
  }
}

void CMFCReBar::_UpdateBandSize(CWnd* pBar) {
  CBasePane* pPane = DYNAMIC_DOWNCAST(CBasePane, pBar);
  if (pPane == NULL) return;
  int iBand = (int)SendMessage(RB_IDTOINDEX, (WPARAM)pBar->GetDlgCtrlID());
  if (iBand < 0) return;
  CSize size = pPane->CalcFixedLayout(FALSE, IsHorizontal());
  REBARBANDINFO rbbi;
  memset(&rbbi, 0, sizeof(rbbi));
  rbbi.cbSize = sizeof(rbbi);
  rbbi.fMask = RBBIM_CHILDSIZE | RBBIM_IDEALSIZE;
  rbbi.cxMinChild = IsHorizontal() ? size.cx : size.cy;
  rbbi.cyMinChild = IsHorizontal() ? size.cy : size.cx;
  rbbi.cxIdeal = rbbi.cxMinChild;
  SendMessage(RB_SETBANDINFO, iBand, (LPARAM)&rbbi);
}

CSize CMFCReBar::CalcFixedLayout(BOOL bStretch, BOOL bHorz) {
  return _AfxReBarFixedSize(this, CRect(0, 0, 0, 0), bStretch, bHorz);
}

// The panes in the bands update themselves; other windows in them are
// the frame's controls.
void CMFCReBar::OnUpdateCmdUI(CFrameWnd* pTarget, BOOL bDisableIfNoHndler) {
  for (CWnd* pChild = GetWindow(GW_CHILD); pChild != NULL; pChild = pChild->GetNextWindow()) {
    CWnd* pPerm = CWnd::FromHandlePermanent(pChild->m_hWnd);
    if (pPerm != NULL && pPerm->IsKindOf(RUNTIME_CLASS(CBasePane))) continue;
    UINT nID = (UINT)pChild->GetDlgCtrlID();
    if (nID == 0 || nID > 0xFFFF) continue;
    CCmdUI state;
    state.m_pOther = pChild;
    state.m_nID = nID;
    state.m_nIndex = 0;
    state.m_nIndexMax = 1;
    state.DoUpdate(pTarget, bDisableIfNoHndler && (pChild->SendMessage(WM_GETDLGCODE) & DLGC_BUTTON) != 0);
  }
}

// The rebar control draws itself and its bands.
void CMFCReBar::OnPaint() { Default(); }

BOOL CMFCReBar::OnEraseBkgnd(CDC*) { return (BOOL)Default(); }

// More or fewer rows: the frame lays out its panes and view again.
void CMFCReBar::OnHeightChange(NMHDR*, LRESULT* pResult) {
  CDockingManager* pManager = GetDockingManager();
  if (pManager != NULL) pManager->AdjustDockingLayout();
  CFrameWnd* pFrame = GetParentFrame();
  if (pFrame != NULL) pFrame->RecalcLayout();
  *pResult = 0;
}
