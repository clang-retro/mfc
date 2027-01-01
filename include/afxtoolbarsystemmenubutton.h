// afxtoolbarsystemmenubutton.h - CMFCToolBarSystemMenuButton, the icon of
// a maximized MDI child at the left of the menu bar. A click opens the
// child's system menu, a double click closes the child.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXTOOLBARSYSTEMMENUBUTTON_H__
#define __AFXTOOLBARSYSTEMMENUBUTTON_H__

#include <afxtoolbarmenubutton.h>

class CMFCToolBarSystemMenuButton : public CMFCToolBarMenuButton {
  DECLARE_SERIAL(CMFCToolBarSystemMenuButton)
public:
  CMFCToolBarSystemMenuButton();
  CMFCToolBarSystemMenuButton(HMENU hSystemMenu, HICON hSystemIcon);
  virtual ~CMFCToolBarSystemMenuButton();

  virtual void CopyFrom(const CMFCToolBarButton& src);
  virtual SIZE OnCalculateSize(CDC* pDC, const CSize& sizeDefault, BOOL bHorz);
  virtual void OnDraw(CDC* pDC, const CRect& rect, CMFCToolBarImages* pImages, BOOL bHorz = TRUE,
                      BOOL bCustomizeMode = FALSE, BOOL bHighlight = FALSE, BOOL bDrawBorder = TRUE,
                      BOOL bGrayDisabledButtons = TRUE);
  // Opens the child's system menu under the icon; the command goes to the
  // child as WM_SYSCOMMAND.
  virtual BOOL OpenPopupMenu(CWnd* pWnd = NULL);
  // Closes the child.
  virtual BOOL OnDblClk(CWnd* pWnd);
  virtual BOOL IsEditable() const { return FALSE; }
  virtual BOOL HaveHotBorder() const { return FALSE; }

  HICON GetSysMenuIcon() const { return m_hSysMenuIcon; }
  HMENU GetSysMenu() const { return m_hSystemMenu; }
  // The MDI child whose menu this is.
  HWND m_hWndChild;

protected:
  HICON m_hSysMenuIcon;
  HMENU m_hSystemMenu;
};

#endif  // __AFXTOOLBARSYSTEMMENUBUTTON_H__
