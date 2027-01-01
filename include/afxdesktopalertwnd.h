// afxdesktopalertwnd.h - CMFCDesktopAlertWnd, a small window that pops up
// over the desktop, at its bottom right by default, as a mail program's
// notice does: a caption with a close button, and a dialog (from a
// resource, or made from an icon, a text and a link). It fades or slides
// in, and closes by itself after a time.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXDESKTOPALERTWND_H__
#define __AFXDESKTOPALERTWND_H__

#include <afxpopupmenu.h>
#include <afxdesktopalertdialog.h>

class CMFCDesktopAlertWndInfo {
public:
  CMFCDesktopAlertWndInfo() : m_hIcon(NULL), m_nURLCmdID(0) {}
  CMFCDesktopAlertWndInfo& operator=(const CMFCDesktopAlertWndInfo& src) {
    m_hIcon = src.m_hIcon;
    m_strText = src.m_strText;
    m_strURL = src.m_strURL;
    m_nURLCmdID = src.m_nURLCmdID;
    return *this;
  }
  HICON m_hIcon;
  CString m_strText;
  CString m_strURL;
  UINT m_nURLCmdID;
};

class CMFCDesktopAlertWnd : public CWnd {
  DECLARE_DYNAMIC(CMFCDesktopAlertWnd)
  friend class CMFCDesktopAlertDialog;

public:
  CMFCDesktopAlertWnd();
  virtual ~CMFCDesktopAlertWnd();

  // From a dialog resource, or from an icon, a text and a link. ptPos
  // (-1, -1) puts the window at the bottom right of the work area.
  virtual BOOL Create(CWnd* pWndOwner, UINT uiDlgResID, HMENU hMenu = NULL, CPoint ptPos = CPoint(-1, -1),
                      CRuntimeClass* pRTIDlgBar = RUNTIME_CLASS(CMFCDesktopAlertDialog));
  virtual BOOL Create(CWnd* pWndOwner, CMFCDesktopAlertWndInfo& params, HMENU hMenu = NULL,
                      CPoint ptPos = CPoint(-1, -1));

  void SetAnimationType(CMFCPopupMenu::ANIMATION_TYPE type) { m_AnimationType = type; }
  CMFCPopupMenu::ANIMATION_TYPE GetAnimationType() const { return m_AnimationType; }
  void SetAnimationSpeed(UINT nSpeed) { m_AnimationSpeed = nSpeed; }
  UINT GetAnimationSpeed() const { return m_AnimationSpeed; }
  void SetTransparency(BYTE nTransparency) { m_nTransparency = nTransparency; }
  BYTE GetTransparency() const { return m_nTransparency; }
  void SetSmallCaption(BOOL bSmallCaption = TRUE) { m_bSmallCaption = bSmallCaption; }
  BOOL HasSmallCaption() const { return m_bSmallCaption; }
  // Milliseconds until it closes itself; 0 never.
  void SetAutoCloseTime(int nTime) { m_nAutoCloseTime = nTime; }
  int GetAutoCloseTime() const { return m_nAutoCloseTime; }
  CPoint GetLastPos() const { return m_ptLastPos; }
  CMFCDesktopAlertDialog* GetDialog() const { return m_pWndDlg; }
  CRect GetCloseButtonRect() const;
  CRect GetMenuButtonRect() const;

  virtual void OnDraw(CDC* pDC);
  // The link's command; the default sends it to the owner.
  virtual BOOL OnClickLinkButton(UINT uiCmdID);
  virtual BOOL ProcessCommand(HWND hwnd);
  virtual CSize GetDialogSize();
  virtual BOOL OnBeforeShow(CPoint& ptPos);
  virtual void OnCloseButtonClicked();
  virtual int GetCaptionHeight();

  static CPoint m_ptLastPos;  // where the last one closed

protected:
  BOOL _CreateFrame(CWnd* pWndOwner, HMENU hMenu, CPoint ptPos);
  void _StartClosing();
  virtual void PostNcDestroy();

  afx_msg void OnPaint();
  afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  afx_msg void OnTimer(UINT_PTR nIDEvent);
  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
  afx_msg void OnMouseMove(UINT nFlags, CPoint point);
  afx_msg LRESULT OnMouseLeave(WPARAM wParam, LPARAM lParam);
  afx_msg void OnDestroy();
  DECLARE_MESSAGE_MAP()

  CMFCDesktopAlertDialog* m_pWndDlg;
  CWnd* m_pWndOwner;
  HMENU m_hMenu;
  CMFCPopupMenu::ANIMATION_TYPE m_AnimationType;
  UINT m_AnimationSpeed;
  BYTE m_nTransparency;
  BOOL m_bSmallCaption, m_bMoving, m_bClosing, m_bMouseIn;
  int m_nAutoCloseTime, m_nAnimStep, m_nHotButton;
  CRect m_rectFinal;
  CPoint m_ptDragStart;
};

#endif  // __AFXDESKTOPALERTWND_H__
