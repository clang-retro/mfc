// afxpopupmenubar.h - CMFCPopupMenuBar, the bar in a CMFCPopupMenu that
// shows the menu's items, one under the other. It is a toolbar, so in
// customize mode the user drags commands into it and out of it.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXPOPUPMENUBAR_H__
#define __AFXPOPUPMENUBAR_H__

#include <afxtoolbar.h>

class CMFCPopupMenu;

class CMFCPopupMenuBar : public CMFCToolBar {
  DECLARE_SERIAL(CMFCPopupMenuBar)
  friend class CMFCPopupMenu;
public:
  CMFCPopupMenuBar();
  virtual ~CMFCPopupMenuBar();

  // Puts the items of hMenu on the bar. With bShowAllCommands FALSE, the
  // rarely used commands hide behind a CMFCShowAllButton at the end.
  virtual BOOL ImportFromMenu(HMENU hMenu, BOOL bShowAllCommands = FALSE);
  // A new menu with the bar's items, for the caller to destroy.
  virtual HMENU ExportToMenu() const;
  // Shows the commands that the personalized menu hid. FALSE when none hid.
  BOOL ShowAllCommands();
  // TRUE when the bar hides rarely used commands now.
  BOOL HasHiddenCommands() const { return m_bHasHidden && !m_bAllShown; }
  // TRUE when the bar showed its hidden commands (they show in a lighter
  // color).
  BOOL AreAllCommandsShown() const { return m_bAllShown; }
  // The item that shows in bold, the menu's default item.
  UINT GetDefaultMenuId() const { return m_uiDefaultMenuCmdId; }
  void SetDefaultMenuId(UINT uiID) { m_uiDefaultMenuCmdId = uiID; }
  CMFCPopupMenu* GetParentMenu() const { return m_pPopup; }
  // The item that the keyboard or the mouse selected, or -1.
  int GetSelected() const { return m_iHighlighted; }
  virtual BOOL AllowShowOnList() const { return FALSE; }

protected:
  virtual CSize _Layout(BOOL bHorz, BOOL bApply);
  virtual BOOL DrawButton(CDC* pDC, CMFCToolBarButton* pButton, CMFCToolBarImages* pImages, BOOL bHighlighted,
                          BOOL bDrawDisabledImages);
  virtual void DrawSeparator(CDC* pDC, const CRect& rect, BOOL bHorz);
  virtual void OnChangeHot(int iHot);
  // The height of an item, a separator, and the show-all button.
  int _ItemHeight(CDC* pDC, CMFCToolBarButton* pButton) const;
  // The width of the column of images and checks at the left.
  int _ImageColumn() const;
  // A menu item's text and its shortcut key text (after a tab).
  static void _SplitText(const CString& strItem, CString& strText, CString& strKey);
  // TRUE when a button shows a submenu (an item with its own menu).
  static BOOL _HasSubMenu(const CMFCToolBarButton* pButton);
  // Hides the commands that are rarely used, and the separators and
  // submenus that are then empty or doubled. TRUE when any hid.
  BOOL _HideRareCommands();
  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  DECLARE_MESSAGE_MAP()

  CMFCPopupMenu* m_pPopup;
  UINT m_uiDefaultMenuCmdId;
  BOOL m_bHasHidden, m_bAllShown;
};

#endif  // __AFXPOPUPMENUBAR_H__
