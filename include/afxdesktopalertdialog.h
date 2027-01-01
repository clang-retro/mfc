// afxdesktopalertdialog.h - CMFCDesktopAlertDialog, the dialog inside a
// CMFCDesktopAlertWnd, and CMFCDesktopAlertWndButton, a flat link button
// for it. The dialog passes its buttons' commands to the alert window.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXDESKTOPALERTDIALOG_H__
#define __AFXDESKTOPALERTDIALOG_H__

#include <afxdialogex.h>
#include <afxbutton.h>
#include <afxlinkctrl.h>

class CMFCDesktopAlertWnd;
class CMFCDesktopAlertWndInfo;

class CMFCDesktopAlertWndButton : public CMFCButton {
  DECLARE_DYNCREATE(CMFCDesktopAlertWndButton)
public:
  CMFCDesktopAlertWndButton() {}
};

class CMFCDesktopAlertDialog : public CDialogEx {
  DECLARE_DYNCREATE(CMFCDesktopAlertDialog)
  friend class CMFCDesktopAlertWnd;

public:
  CMFCDesktopAlertDialog();
  virtual ~CMFCDesktopAlertDialog();

  // From a dialog resource, or built from the alert's parameters.
  BOOL CreateFromResource(UINT uiResID, CMFCDesktopAlertWnd* pParent);
  BOOL CreateFromParams(CMFCDesktopAlertWndInfo& params, CMFCDesktopAlertWnd* pParent);
  CSize GetOptimalTextSize(CString str);
  BOOL HasFocus() const;

protected:
  virtual BOOL OnInitDialog();
  virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
  virtual void OnOK() {}
  virtual void OnCancel() {}

  afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
  afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  DECLARE_MESSAGE_MAP()

  CMFCDesktopAlertWnd* m_pParentPopup;
  BOOL m_bDefault;
  CSize m_sizeDlg;
  CStatic m_wndIcon, m_wndText;
  CMFCLinkCtrl m_wndLink;
  UINT m_nURLCmdID;
  CBrush m_brBack;
  CByteArray m_template;
};

#endif  // __AFXDESKTOPALERTDIALOG_H__
