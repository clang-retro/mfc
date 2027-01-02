// afxpopupmenu.h - CMFCPopupMenu, a menu window shown at a point. Its
// items are the buttons of a CMFCPopupMenuBar. Create shows the menu and
// returns when it closes: the command picked goes to the owner
// (bOwnMessage) or to the application's main frame, and the object, made
// with new, deletes itself. In customize mode Create returns at once and
// the menu stays open, so that the user can drag commands into it.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXPOPUPMENU_H__
#define __AFXPOPUPMENU_H__

#ifndef __AFXWIN_H__
#include <afxwin.h>
#endif
#include <afxpopupmenubar.h>

class CMFCToolBarMenuButton;
class CMFCMenuBar;

class CMFCPopupMenu : public CMiniFrameWnd {
  DECLARE_SERIAL(CMFCPopupMenu)
  friend class CMFCPopupMenuBar;
  friend class CMFCToolBarMenuButton;
public:
  enum ANIMATION_TYPE { NO_ANIMATION, UNFOLD, SLIDE, FADE, SYSTEM_DEFAULT_ANIMATION };
  enum MENUAREA_TYPE { OUTSIDE, MENU, SHADOW_RIGHT, SHADOW_BOTTOM, LOGO, TEAROFF_CAPTION };
  enum DROP_DIRECTION { DROP_DIRECTION_NONE, DROP_DIRECTION_BOTTOM, DROP_DIRECTION_TOP, DROP_DIRECTION_RIGHT,
                        DROP_DIRECTION_LEFT };

  CMFCPopupMenu();
  CMFCPopupMenu(CMFCToolBarMenuButton* pParentBtn) : CMFCPopupMenu() { m_pParentBtn = pParentBtn; }
  virtual ~CMFCPopupMenu();

  // Shows the menu hMenu with its top left corner at (x, y) in screen
  // coordinates ((-1, -1): at the mouse).
  virtual BOOL Create(CWnd* pWndParent, int x, int y, HMENU hMenu, BOOL bLocked = FALSE, BOOL bOwnMessage = FALSE);
  // The command picked in the last menu shown (0 for none).
  UINT GetLastCommand() const { return m_nLastCommand; }
  void SetRightAlign(BOOL bRightAlign = TRUE) { m_bRightAlign = bRightAlign; }
  void SetAutoDestroy(BOOL bAutoDestroy = TRUE) { m_bAutoDestroy = bAutoDestroy; }
  HMENU GetHMenu() const { return m_hMenu; }
  CMFCToolBarMenuButton* GetParentButton() const { return m_pParentBtn; }
  void SetMessageWnd(CWnd* pWnd) { m_pMessageWnd = pWnd; }
  CWnd* GetMessageWnd() const { return m_pMessageWnd; }
  // With bTrackMode TRUE the menu only records the command picked
  // (GetLastCommand), and sends it to no window.
  void SetTrackMode(BOOL bTrackMode = TRUE) { m_bTrackMode = bTrackMode; }
  BOOL GetTrackMode() const { return m_bTrackMode; }

  // The bar that holds the items.
  virtual CMFCPopupMenuBar* GetMenuBar() { return &m_wndMenuBar; }
  int GetMenuItemCount() const { return m_wndMenuBar.GetCount(); }
  CMFCToolBarMenuButton* GetMenuItem(int iIndex) const;
  // The item with command uiCmd, in this menu or a submenu, or NULL.
  CMFCToolBarMenuButton* FindSubItemByCommand(UINT uiCmd) const;
  CMFCPopupMenu* GetParentPopupMenu() const { return m_pParentPopup; }
  // The submenu open now, or NULL.
  CMFCPopupMenu* GetActiveSubMenu() const { return m_pSubMenu; }
  // Shows the commands that the personalized menu hid.
  void ShowAllCommands();
  // Closes the menu and its submenus.
  void CloseMenu(BOOL bSetFocusToBar = FALSE);
  // TRUE when the menu stays open for customize mode.
  BOOL IsCustomizePane() const { return m_bCustomizeMenu; }
  // After the user edited the items in customize mode: writes them back
  // to the item that opened the menu, and so on up to the menu bar.
  void OnItemsEdited();

  static CMFCPopupMenu* AFXAPI GetActiveMenu() { return m_pActivePopupMenu; }
  static void AFXAPI SetForceShadow(BOOL bForce) { m_bForceShadow = bForce; }
  static void AFXAPI SetForceMenuFocus(BOOL bValue) { m_bForceMenuFocus = bValue; }
  static BOOL AFXAPI GetForceMenuFocus() { return m_bForceMenuFocus; }
  static void AFXAPI SetAnimationType(ANIMATION_TYPE type) { m_AnimationType = type; }
  static ANIMATION_TYPE AFXAPI GetAnimationType(BOOL = FALSE) { return m_AnimationType; }
  static void AFXAPI SetAnimationSpeed(UINT nElapse) { m_AnimationSpeed = nElapse; }
  static UINT AFXAPI GetAnimationSpeed() { return m_AnimationSpeed; }
  static void AFXAPI EnableMenuSound(BOOL bEnable = TRUE) { m_bMenuSound = bEnable; }
  static UINT AFXAPI IsMenuSound() { return m_bMenuSound; }
  static void AFXAPI AlwaysShowEmptyToolsEntry(BOOL = TRUE) {}

  static BOOL m_bForceShadow, m_bForceMenuFocus, m_bMenuSound;
  static ANIMATION_TYPE m_AnimationType;
  static UINT m_AnimationSpeed;

protected:
  virtual void PostNcDestroy();
  virtual void RecalcLayout(BOOL bNotify = TRUE);
  afx_msg void OnNcPaint();
  afx_msg void OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp);
  afx_msg LRESULT OnSetMessageString(WPARAM wParam, LPARAM lParam);
  afx_msg int OnMouseActivate(CWnd* pDesktopWnd, UINT nHitTest, UINT message);
  DECLARE_MESSAGE_MAP()

  // The window that gets the commands and the menus' update messages.
  CWnd* _Owner() const;
  // Makes the window and the bar, and puts the window at (x, y), inside
  // the screen. rectExclude: the item that opened the menu.
  BOOL _Show(CWnd* pWndParent, int x, int y, const CRect& rectExclude);
  // Sizes the window to its bar.
  void _FitToBar();
  // The menu (this or a submenu) whose window holds a screen point.
  CMFCPopupMenu* _MenuFromPoint(CPoint ptScreen);
  // The menu at the end of the chain of open submenus.
  CMFCPopupMenu* _Deepest();
  // Selects item iItem (-1: none) and shows its prompt.
  void _Select(int iItem);
  // Selects the next item that is not a separator, down (nDir 1) or up.
  void _SelectNext(int nDir);
  // Opens the submenu of the selected item. bSelectFirst: select its first item.
  BOOL _OpenSubMenu(BOOL bSelectFirst);
  // Closes the open submenu and its submenus.
  void _CloseSubMenu();
  // Runs the selected item: opens its submenu, shows the hidden commands,
  // or ends the menu with its command. bByKey: from the keyboard.
  void _Activate(BOOL bByKey);
  // Ends the menu loop with the command nCmd (0 cancels).
  void _EndMenu(UINT nCmd);
  // The modal loop of the top menu: it takes the mouse and the keys for
  // all of the menus of the chain until a command is picked or the menu
  // closes.
  void _TrackLoop();
  // Handles a mouse message (the point in screen coordinates). TRUE when
  // the loop took it.
  BOOL _OnMouse(UINT message, CPoint ptScreen);
  // Handles a key. TRUE when the loop took it.
  BOOL _OnKey(UINT message, UINT nChar);
  // The menu bar that opened the menu, when the menu is its item's menu.
  CMFCMenuBar* _MenuBar() const;

  CMFCPopupMenuBar m_wndMenuBar;
  HMENU m_hMenu;
  BOOL m_bRightAlign, m_bAutoDestroy, m_bTrackMode, m_bOwnMessage, m_bCustomizeMenu, m_bPersonalized;
  CMFCToolBarMenuButton* m_pParentBtn;
  CWnd* m_pMessageWnd;
  CWnd* m_pWndParent;
  CMFCPopupMenu* m_pParentPopup;
  CMFCPopupMenu* m_pSubMenu;
  UINT m_nLastCommand;
  BOOL m_bLoopDone, m_bInLoop;
  CRect m_rectExclude;  // the item that opened the menu, on the screen
  static CMFCPopupMenu* m_pActivePopupMenu;
};

#endif  // __AFXPOPUPMENU_H__
