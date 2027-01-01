// afxdropdowntoolbar.h - CMFCDropDownToolBar, a toolbar that drops down
// under a CMFCDropDownToolBarButton on another toolbar. The command
// picked runs, and becomes the button's command and image.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXDROPDOWNTOOLBAR_H__
#define __AFXDROPDOWNTOOLBAR_H__

#include <afxtoolbar.h>
#include <afxtoolbarmenubutton.h>

class CMFCDropDownFrame;
class CMFCDropDownToolBarButton;

class CMFCDropDownToolBar : public CMFCToolBar {
  DECLARE_SERIAL(CMFCDropDownToolBar)
  friend class CMFCDropDownFrame;

public:
  CMFCDropDownToolBar();
  virtual ~CMFCDropDownToolBar();

  // In a drop-down frame, a command closes the frame and goes to the
  // frame's button.
  virtual BOOL OnSendCommand(const CMFCToolBarButton* pButton);
  virtual BOOL AllowShowOnList() const { return FALSE; }
  virtual BOOL CanFloat() const { return FALSE; }
  // The frame that shows this toolbar dropped down, or NULL.
  CMFCDropDownFrame* GetDropDownFrame() const { return m_pDropDownFrame; }

protected:
  CMFCDropDownFrame* m_pDropDownFrame;
};

// The popup window that holds a dropped-down copy of a toolbar.
class CMFCDropDownFrame : public CWnd {
  DECLARE_DYNAMIC(CMFCDropDownFrame)
  friend class CMFCDropDownToolBar;

public:
  CMFCDropDownFrame();
  virtual ~CMFCDropDownFrame();

  // Shows a copy of pSrcToolBar's buttons at the screen point pt.
  // pParentButton: the button that drops it down; pParentBar: its toolbar.
  BOOL Create(CWnd* pParentBar, CPoint pt, CMFCDropDownToolBar* pSrcToolBar,
              CMFCDropDownToolBarButton* pParentButton);
  // Runs until a command is picked, or the user clicks elsewhere or
  // presses Escape. Returns the command, or 0.
  UINT Track();
  // Closes the frame; uiCmd is the command picked, or 0.
  void Close(UINT uiCmd);
  CMFCDropDownToolBar* GetToolBar() { return &m_wndToolBar; }
  CMFCDropDownToolBarButton* GetParentButton() const { return m_pParentButton; }

protected:
  // TRUE when hWnd is the frame or one of its children.
  BOOL _IsMine(HWND hWnd) const;

  CMFCDropDownToolBar m_wndToolBar;
  CMFCDropDownToolBarButton* m_pParentButton;
  BOOL m_bDone;
  UINT m_uiCmd;
};

class CMFCDropDownToolBarButton : public CMFCToolBarMenuButton {
  DECLARE_SERIAL(CMFCDropDownToolBarButton)
public:
  CMFCDropDownToolBarButton();
  // lpszName: the button's name; pToolBar: the toolbar it drops down.
  CMFCDropDownToolBarButton(LPCTSTR lpszName, CMFCDropDownToolBar* pToolBar);
  virtual ~CMFCDropDownToolBarButton();

  virtual void CopyFrom(const CMFCToolBarButton& src);
  virtual BOOL HasDropDown() const { return m_pToolBar != NULL; }
  // Drops the toolbar down under the button.
  virtual BOOL OpenPopupMenu(CWnd* pWnd = NULL);
  BOOL DropDownToolbar(CWnd* pWnd) { return OpenPopupMenu(pWnd); }
  // Makes uiCmd, a command of the drop-down toolbar, the button's command
  // and image.
  void SetDefaultCommand(UINT uiCmd);
  CMFCDropDownToolBar* GetDropDownToolBar() const { return m_pToolBar; }
  BOOL IsDropDown() const { return m_bDroppedDown; }
  virtual BOOL IsEditable() const { return FALSE; }

  // The time the button is held down before the toolbar drops, in ms.
  static UINT m_uiShowBarDelay;

protected:
  CMFCDropDownToolBar* m_pToolBar;
  CString m_strName;
};

#endif  // __AFXDROPDOWNTOOLBAR_H__
