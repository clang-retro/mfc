// afxribbonminitoolbar.h - CMFCRibbonMiniToolBar, a small floating
// toolbar of ribbon commands near the mouse (Office's formatting bar).
// It fades as the mouse goes away, and closes on a click elsewhere or a
// key. With a context menu, it shows above the menu.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONMINITOOLBAR_H__
#define __AFXRIBBONMINITOOLBAR_H__

#include <afxribbonbar.h>

class CMFCRibbonMiniToolBar : public CWnd {
  DECLARE_DYNCREATE(CMFCRibbonMiniToolBar)

public:
  CMFCRibbonMiniToolBar();
  virtual ~CMFCRibbonMiniToolBar();

  // The toolbar shows copies of the ribbon's elements of lstCommands, in
  // that order. A command of 0 is a separator.
  void SetCommands(CMFCRibbonBar* pRibbonBar, const CList<UINT, UINT>& lstCommands);
  // Shows the toolbar above and to the right of (x, y), in screen
  // coordinates. A new toolbar deletes itself when it closes.
  BOOL Show(int x, int y);
  // Shows the toolbar above the first popup of the menu uiMenuResID, which
  // opens at (x, y). A command from the menu goes to pWndOwner; a click on
  // the toolbar closes the menu and runs the toolbar's command.
  BOOL ShowWithContextMenu(int x, int y, UINT uiMenuResID, CWnd* pWndOwner);
  BOOL IsContextMenuMode() const { return m_bContextMenuMode; }
  virtual BOOL IsRibbonMiniToolBar() const { return TRUE; }

  int GetElementCount() const { return (int)m_arElements.GetSize(); }
  CMFCRibbonBaseElement* GetElement(int nIndex) const;
  // The toolbar's opacity, 0 to 255: it falls as the mouse goes away.
  BYTE GetOpacity() const { return m_nOpacity; }
  // The toolbar that shows now, or NULL.
  static CMFCRibbonMiniToolBar* AFXAPI GetActiveMiniToolBar() { return m_pCurrObj; }

  // The distance in pixels from the toolbar where it starts to fade and
  // where it closes.
  static int m_nFadeDistance, m_nCloseDistance;

protected:
  virtual void PostNcDestroy();
  // Lays the elements out in one row; returns the window's size.
  virtual CSize CalcLayout();
  // Sets the opacity from the mouse's distance to the window.
  void UpdateOpacity(CPoint ptScreen);
  CMFCRibbonBaseElement* HitTest(CPoint point) const;
  // Creates the popup window at the point, above its bottom-left corner.
  BOOL CreatePopup(int x, int y);
  void RemoveAll();

  afx_msg void OnPaint();
  afx_msg BOOL OnEraseBkgnd(CDC*) { return TRUE; }
  afx_msg void OnMouseMove(UINT nFlags, CPoint point);
  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
  afx_msg int OnMouseActivate(CWnd*, UINT, UINT) { return MA_NOACTIVATE; }
  afx_msg void OnDestroy();
  DECLARE_MESSAGE_MAP()

  // The thread's message hook while the toolbar shows: it closes the
  // toolbar on a click elsewhere or a key, and fades it.
  static LRESULT CALLBACK GetMessageHook(int nCode, WPARAM wParam, LPARAM lParam);
  // The menu's hook in the context menu mode: a click on the toolbar ends
  // the menu.
  static LRESULT CALLBACK MsgFilterHook(int nCode, WPARAM wParam, LPARAM lParam);

  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> m_arElements;
  CMFCRibbonBar* m_pRibbonBar;
  CMFCRibbonBaseElement* m_pHot;
  CMFCRibbonBaseElement* m_pPressed;
  BOOL m_bContextMenuMode;
  BYTE m_nOpacity;
  CPoint m_ptClickInMenu;  // a click on the toolbar that ended the menu
  HHOOK m_hHook;
  static CMFCRibbonMiniToolBar* m_pCurrObj;
};

#endif  // __AFXRIBBONMINITOOLBAR_H__
