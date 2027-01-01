// afxtoolbareditboxbutton.h - CMFCToolBarEditBoxButton, an edit box on a
// toolbar. Each change of its text sends the button's command to the
// frame, and the other edit boxes of the same command follow the text.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXTOOLBAREDITBOXBUTTON_H__
#define __AFXTOOLBAREDITBOXBUTTON_H__

#include <afxtoolbarbutton.h>

class CMFCToolBarEditBoxButton;

// The edit control of the button: Esc gives the focus back to the view.
class CMFCToolBarEditCtrl : public CEdit {
  DECLARE_DYNAMIC(CMFCToolBarEditCtrl)
public:
  CMFCToolBarEditCtrl(CMFCToolBarEditBoxButton& edit);
  virtual BOOL PreTranslateMessage(MSG* pMsg);

protected:
  afx_msg void OnSetFocus(CWnd* pOldWnd);
  afx_msg void OnKillFocus(CWnd* pNewWnd);
  DECLARE_MESSAGE_MAP()

  CMFCToolBarEditBoxButton& m_buttonEdit;
};

class CMFCToolBarEditBoxButton : public CMFCToolBarButton {
  DECLARE_SERIAL(CMFCToolBarEditBoxButton)
public:
  CMFCToolBarEditBoxButton();
  CMFCToolBarEditBoxButton(UINT uiID, int iImage, DWORD dwStyle = ES_AUTOHSCROLL, int iWidth = 0);
  virtual ~CMFCToolBarEditBoxButton();

  virtual void CopyFrom(const CMFCToolBarButton& src);
  virtual void Serialize(CArchive& ar);

  CEdit* GetEditBox() const { return m_pWndEdit; }
  // The text; with no window yet it waits for one.
  virtual void SetContents(const CString& sContents);
  const CString& GetContents() const { return m_strContents; }
  void SetContextMenuID(UINT uiResID) { m_uiMenuResID = uiResID; }
  UINT GetContextMenuID() const { return m_uiMenuResID; }
  virtual void SetStyle(UINT nStyle);
  DWORD GetEditStyle() const { return m_dwStyle; }
  int GetWidth() const { return m_iWidth; }
  void SetWidth(int iWidth) { m_iWidth = iWidth; }

  virtual HWND GetHwnd() { return m_pWndEdit != NULL ? m_pWndEdit->GetSafeHwnd() : NULL; }
  virtual BOOL IsWindowVisible();
  virtual BOOL HasFocus() const;
  virtual void EnableWindow(BOOL bEnable = TRUE);
  virtual BOOL CanBeStretched() const { return TRUE; }
  virtual BOOL HaveHotBorder() const { return FALSE; }
  virtual SIZE OnCalculateSize(CDC* pDC, const CSize& sizeDefault, BOOL bHorz);
  virtual void OnDraw(CDC* pDC, const CRect& rect, CMFCToolBarImages* pImages, BOOL bHorz = TRUE,
                      BOOL bCustomizeMode = FALSE, BOOL bHighlight = FALSE, BOOL bDrawBorder = TRUE,
                      BOOL bGrayDisabledButtons = TRUE);
  virtual void OnMove();
  virtual void OnShow(BOOL bShow);
  virtual void OnChangeParentWnd(CWnd* pWndParent);
  virtual BOOL OnClick(CWnd* pWnd, BOOL bDelay = TRUE);
  // EN_UPDATE from the edit: the new text, sent as the command.
  virtual BOOL NotifyCommand(int iNotifyCode);
  virtual BOOL OnUpdateToolTip(CWnd* pWndParent, int iButtonIndex, CToolTipCtrl& wndToolTip, CString& str);
  virtual void OnGlobalFontsChanged();
  virtual void OnSetFocus() {}
  virtual void OnKillFocus() {}
  virtual CEdit* CreateEdit(CWnd* pWndParent, const CRect& rect);

  // The edit boxes of a command, on all toolbars.
  static CMFCToolBarEditBoxButton* AFXAPI GetByCmd(UINT uiCmd);
  static BOOL AFXAPI SetContentsAll(UINT uiCmd, const CString& strContents);
  static CString AFXAPI GetContentsAll(UINT uiCmd);
  static void AFXAPI SetFlatMode(BOOL bFlat = TRUE) { m_bFlat = bFlat; }
  static BOOL AFXAPI IsFlatMode() { return m_bFlat; }

protected:
  // Makes the edit box (and what goes with it) for the parent.
  void _CreateControl(CWnd* pWndParent);
  // Sets the edit's text without sending the command.
  void _SetEditText(const CString& str);

  static BOOL m_bFlat;
  DWORD m_dwStyle;
  int m_iWidth;
  UINT m_uiMenuResID;
  CString m_strContents;
  CEdit* m_pWndEdit;
  BOOL m_bChangingText;
};

#endif  // __AFXTOOLBAREDITBOXBUTTON_H__
