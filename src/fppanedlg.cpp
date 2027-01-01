// fppanedlg.cpp - CPaneDialog, a docking pane made from a dialog template.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxpanedialog.h>
#include <afxvisualmanager.h>

IMPLEMENT_SERIAL(CPaneDialog, CDockablePane, VERSIONABLE_SCHEMA | 2)

BEGIN_MESSAGE_MAP(CPaneDialog, CDockablePane)
  ON_MESSAGE(WM_INITDIALOG, HandleInitDialog)
  ON_WM_CTLCOLOR()
END_MESSAGE_MAP()

CPaneDialog::CPaneDialog() : m_sizeDialog(0, 0), m_pOccDialogInfo(NULL) {}

CPaneDialog::~CPaneDialog() {}

/// Creates the pane from a dialog template.
/// @param lpszWindowName    The pane's caption.
/// @param pParentWnd        The frame.
/// @param bHasGripper       TRUE for a caption with the pane's buttons.
/// @param lpszTemplateName  The dialog template.
/// @param nStyle            WS_ and CBRS_ styles.
/// @param nID               The pane's ID.
/// @param dwTabbedStyle     The style of a tabbed pane it goes on.
/// @param dwControlBarStyle The AFX_CBRS_ styles.
BOOL CPaneDialog::Create(LPCTSTR lpszWindowName, CWnd* pParentWnd, BOOL bHasGripper, LPCTSTR lpszTemplateName,
                         UINT nStyle, UINT nID, DWORD dwTabbedStyle, DWORD dwControlBarStyle) {
  m_lpszBarTemplateName = lpszTemplateName;
  BOOL bOK = CDockablePane::Create(lpszWindowName, pParentWnd, CSize(0, 0), bHasGripper, nID, nStyle,
                                   dwTabbedStyle, dwControlBarStyle);
  m_lpszBarTemplateName = NULL;
  if (!bOK) return FALSE;
  // The list and combo box items of the template.
  ExecuteDlgInit(lpszTemplateName);
  CRect rect;
  GetWindowRect(rect);
  if (m_sizeDialog == CSize(0, 0)) m_sizeDialog = rect.Size();
  // Docked, the pane adds its caption and a resizing edge (4 pixels)
  // to the template's size.
  const int kEdge = 4;
  m_sizeDock = CSize(m_sizeDialog.cx + kEdge, m_sizeDialog.cy + GetCaptionHeight() + kEdge);
  SetMinSize(m_sizeDialog);
  return TRUE;
}

BOOL CPaneDialog::Create(LPCTSTR lpszWindowName, CWnd* pParentWnd, BOOL bHasGripper, UINT nIDTemplate,
                         UINT nStyle, UINT nID, DWORD dwTabbedStyle, DWORD dwControlBarStyle) {
  return Create(lpszWindowName, pParentWnd, bHasGripper, MAKEINTRESOURCE(nIDTemplate), nStyle, nID,
                dwTabbedStyle, dwControlBarStyle);
}

/// Creates the pane from a template, with no caption text and a gripper.
BOOL CPaneDialog::Create(CWnd* pParentWnd, LPCTSTR lpszTemplateName, UINT nStyle, UINT nID) {
  return Create(_T(""), pParentWnd, TRUE, lpszTemplateName, nStyle, nID);
}

BOOL CPaneDialog::Create(CWnd* pParentWnd, UINT nIDTemplate, UINT nStyle, UINT nID) {
  return Create(_T(""), pParentWnd, TRUE, MAKEINTRESOURCE(nIDTemplate), nStyle, nID);
}

/// Keeps the template's client size: the dialog manager made the window
/// that size before the pane's caption took its part.
LRESULT CPaneDialog::HandleInitDialog(WPARAM, LPARAM) {
  CRect rect;
  GetClientRect(rect);
  m_sizeDialog = rect.Size();
  return TRUE;
}

/// Enables and disables the controls by the frame's update handlers.
void CPaneDialog::OnUpdateCmdUI(CFrameWnd* pTarget, BOOL bDisableIfNoHndler) {
  UpdateDialogControls(pTarget, bDisableIfNoHndler);
}

/// Fills the dialog with the visual manager's pane background.
void CPaneDialog::DoPaint(CDC* pDC) {
  CRect rect;
  GetClientRect(rect);
  CMFCVisualManager::GetInstance()->OnFillBarBackground(pDC, this, rect, rect);
}

/// Static controls, check boxes and radio buttons draw on the pane's face.
HBRUSH CPaneDialog::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
  if (nCtlColor == CTLCOLOR_STATIC || nCtlColor == CTLCOLOR_BTN || nCtlColor == CTLCOLOR_DLG) {
    pDC->SetBkColor(afxGlobalData.clrBarFace);
    pDC->SetTextColor(afxGlobalData.clrBarText);
    return (HBRUSH)afxGlobalData.brBarFace.GetSafeHandle();
  }
  return CDockablePane::OnCtlColor(pDC, pWnd, nCtlColor);
}
