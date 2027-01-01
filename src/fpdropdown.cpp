// fpdropdown.cpp - CMFCDropDownToolBar, CMFCDropDownFrame and
// CMFCDropDownToolBarButton: a toolbar that drops down under a button.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxdropdowntoolbar.h>

// ---------------------------------------------------------------------
// CMFCDropDownToolBar

IMPLEMENT_SERIAL(CMFCDropDownToolBar, CMFCToolBar, VERSIONABLE_SCHEMA | 1)

CMFCDropDownToolBar::CMFCDropDownToolBar() : m_pDropDownFrame(NULL) {}

CMFCDropDownToolBar::~CMFCDropDownToolBar() {}

BOOL CMFCDropDownToolBar::OnSendCommand(const CMFCToolBarButton* pButton) {
  if (m_pDropDownFrame == NULL) return CMFCToolBar::OnSendCommand(pButton);
  m_pDropDownFrame->Close(pButton->m_nID);
  return TRUE;
}

// ---------------------------------------------------------------------
// CMFCDropDownFrame

IMPLEMENT_DYNAMIC(CMFCDropDownFrame, CWnd)

CMFCDropDownFrame::CMFCDropDownFrame() : m_pParentButton(NULL), m_bDone(FALSE), m_uiCmd(0) {}

CMFCDropDownFrame::~CMFCDropDownFrame() {
  if (m_hWnd != NULL) DestroyWindow();
}

BOOL CMFCDropDownFrame::Create(CWnd* pParentBar, CPoint pt, CMFCDropDownToolBar* pSrcToolBar,
                               CMFCDropDownToolBarButton* pParentButton) {
  if (pSrcToolBar == NULL || pParentBar == NULL) return FALSE;
  m_pParentButton = pParentButton;
  LPCTSTR lpszClass = AfxRegisterWndClass(CS_SAVEBITS, ::LoadCursor(NULL, IDC_ARROW), (HBRUSH)(COLOR_BTNFACE + 1));
  if (!CreateEx(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, lpszClass, NULL, WS_POPUP | WS_BORDER, CRect(pt, CSize(1, 1)),
                pParentBar, 0))
    return FALSE;
  // A copy of the source toolbar's buttons, with no gripper.
  if (!m_wndToolBar.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP, CRect(1, 1, 1, 1))) return FALSE;
  m_wndToolBar.m_pDropDownFrame = this;
  m_wndToolBar.SetOwner(pParentBar->GetOwner());
  for (int i = 0; i < pSrcToolBar->GetCount(); i++) m_wndToolBar.InsertButton(*pSrcToolBar->GetButton(i));
  CSize size = m_wndToolBar.CalcFixedLayout(FALSE, TRUE);
  m_wndToolBar.SetWindowPos(NULL, 0, 0, size.cx, size.cy, SWP_NOZORDER | SWP_NOACTIVATE);
  m_wndToolBar.AdjustLayout();
  // The frame fits the toolbar and stays on the screen.
  CRect rect(pt, size);
  ::AdjustWindowRectEx(rect, GetStyle(), FALSE, GetExStyle());
  rect.OffsetRect(pt.x - rect.left, pt.y - rect.top);
  CRect rectScreen(0, 0, ::GetSystemMetrics(SM_CXSCREEN), ::GetSystemMetrics(SM_CYSCREEN));
  if (rect.right > rectScreen.right) rect.OffsetRect(rectScreen.right - rect.right, 0);
  if (rect.bottom > rectScreen.bottom) rect.OffsetRect(0, rectScreen.bottom - rect.bottom);
  SetWindowPos(&CWnd::wndTopMost, rect.left, rect.top, rect.Width(), rect.Height(),
               SWP_NOACTIVATE | SWP_SHOWWINDOW);
  return TRUE;
}

BOOL CMFCDropDownFrame::_IsMine(HWND hWnd) const { return hWnd == m_hWnd || ::IsChild(m_hWnd, hWnd); }

UINT CMFCDropDownFrame::Track() {
  m_bDone = FALSE;
  m_uiCmd = 0;
  HWND hWnd = m_hWnd;
  MSG msg;
  while (!m_bDone && ::IsWindow(hWnd) && ::IsWindowVisible(hWnd)) {
    if (!::GetMessage(&msg, NULL, 0, 0)) {
      ::PostQuitMessage((int)msg.wParam);
      break;
    }
    switch (msg.message) {
      case WM_LBUTTONDOWN:
      case WM_RBUTTONDOWN:
      case WM_MBUTTONDOWN:
      case WM_NCLBUTTONDOWN:
      case WM_NCRBUTTONDOWN:
        // A click elsewhere closes the frame, and goes no further.
        if (!_IsMine(msg.hwnd) && ::GetCapture() == NULL) {
          Close(0);
          continue;
        }
        break;
      case WM_KEYDOWN:
      case WM_SYSKEYDOWN:
        if (msg.wParam == VK_ESCAPE || msg.message == WM_SYSKEYDOWN) {
          Close(0);
          continue;
        }
        break;
      case WM_ACTIVATEAPP:
        if (!msg.wParam) Close(0);
        break;
    }
    ::TranslateMessage(&msg);
    ::DispatchMessage(&msg);
  }
  if (::IsWindow(hWnd)) DestroyWindow();
  return m_uiCmd;
}

void CMFCDropDownFrame::Close(UINT uiCmd) {
  m_uiCmd = uiCmd;
  m_bDone = TRUE;
  if (m_hWnd != NULL) ShowWindow(SW_HIDE);
}

// ---------------------------------------------------------------------
// CMFCDropDownToolBarButton

IMPLEMENT_SERIAL(CMFCDropDownToolBarButton, CMFCToolBarMenuButton, VERSIONABLE_SCHEMA | 1)

UINT CMFCDropDownToolBarButton::m_uiShowBarDelay = 500;

CMFCDropDownToolBarButton::CMFCDropDownToolBarButton() : m_pToolBar(NULL) { m_bDrawDownArrow = TRUE; }

CMFCDropDownToolBarButton::CMFCDropDownToolBarButton(LPCTSTR lpszName, CMFCDropDownToolBar* pToolBar)
    : CMFCDropDownToolBarButton() {
  m_strName = lpszName;
  m_strText = lpszName;
  m_pToolBar = pToolBar;
  // The first command of the toolbar is the button's command at first.
  for (int i = 0; pToolBar != NULL && i < pToolBar->GetCount(); i++) {
    CMFCToolBarButton* p = pToolBar->GetButton(i);
    if (!p->IsSeparator() && p->m_nID != 0) {
      SetDefaultCommand(p->m_nID);
      break;
    }
  }
}

CMFCDropDownToolBarButton::~CMFCDropDownToolBarButton() {}

void CMFCDropDownToolBarButton::CopyFrom(const CMFCToolBarButton& s) {
  CMFCToolBarMenuButton::CopyFrom(s);
  const CMFCDropDownToolBarButton* pSrc =
      DYNAMIC_DOWNCAST(CMFCDropDownToolBarButton, const_cast<CMFCToolBarButton*>(&s));
  if (pSrc == NULL) return;
  m_pToolBar = pSrc->m_pToolBar;
  m_strName = pSrc->m_strName;
}

void CMFCDropDownToolBarButton::SetDefaultCommand(UINT uiCmd) {
  if (m_pToolBar == NULL) return;
  int iIndex = m_pToolBar->CommandToIndex(uiCmd);
  CMFCToolBarButton* pSrc = m_pToolBar->GetButton(iIndex);
  if (pSrc == NULL) return;
  m_nID = uiCmd;
  m_iImage = pSrc->GetImage();
  m_bImage = m_iImage >= 0;
  if (!pSrc->m_strText.IsEmpty()) m_strText = pSrc->m_strText;
  if (m_pWndParent != NULL && m_pWndParent->GetSafeHwnd() != NULL) m_pWndParent->InvalidateRect(m_rect);
}

BOOL CMFCDropDownToolBarButton::OpenPopupMenu(CWnd* pWnd) {
  if (pWnd == NULL) pWnd = m_pWndParent;
  if (pWnd == NULL || m_pToolBar == NULL || m_bDroppedDown) return FALSE;
  CRect rect = m_rect;
  pWnd->ClientToScreen(rect);
  CBasePane* pBar = DYNAMIC_DOWNCAST(CBasePane, pWnd);
  BOOL bHorz = pBar == NULL || pBar->IsHorizontal();
  CMFCDropDownFrame frame;
  if (!frame.Create(pWnd, bHorz ? CPoint(rect.left, rect.bottom) : CPoint(rect.right, rect.top), m_pToolBar, this))
    return FALSE;
  HWND hWnd = pWnd->m_hWnd;
  m_bDroppedDown = TRUE;
  m_nStyle |= TBBS_PRESSED;
  pWnd->InvalidateRect(m_rect);
  UINT uiCmd = frame.Track();
  if (!::IsWindow(hWnd)) return TRUE;
  m_bDroppedDown = FALSE;
  m_nStyle &= ~TBBS_PRESSED;
  m_nLastCommand = uiCmd;
  pWnd->InvalidateRect(m_rect);
  if (uiCmd == 0) return TRUE;
  // The command picked is the button's command from now on, and runs.
  SetDefaultCommand(uiCmd);
  CWnd* pTarget = _AfxBarCommandWnd(pWnd);
  if (pTarget != NULL) pTarget->SendMessage(WM_COMMAND, MAKEWPARAM(uiCmd, 0), 0);
  return TRUE;
}
