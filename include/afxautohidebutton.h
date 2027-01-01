// afxautohidebutton.h - CMFCAutoHideButton, one button on an auto-hide
// bar. It shows the title and icon of one auto-hidden pane. The mouse
// over it lights it and, after a short delay, slides the pane out.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXAUTOHIDEBUTTON_H__
#define __AFXAUTOHIDEBUTTON_H__

#include <afxwin.h>

class CMFCAutoHideBar;
class CDockablePane;

class CMFCAutoHideButton : public CObject {
  DECLARE_DYNCREATE(CMFCAutoHideButton)
  friend class CMFCAutoHideBar;

public:
  CMFCAutoHideButton();
  virtual ~CMFCAutoHideButton();

  // Attaches the button to its bar and to the pane it shows.
  virtual BOOL Create(CMFCAutoHideBar* pParentBar, CDockablePane* pAutoHideWnd, DWORD dwAlignment);
  // Puts the button nOffset pixels along its bar.
  virtual void Move(int nOffset);
  // The button's size along and across its bar.
  virtual CSize GetSize() const;
  virtual void OnDraw(CDC* pDC);
  virtual void OnFillBackground(CDC* pDC, CRect rect);
  virtual void OnDrawBorder(CDC* pDC, CRect rectBounds, CRect rectBorderSize);
  // Slides the pane out (bShow) or back in.
  virtual void ShowAttachedWindow(BOOL bShow);
  virtual void ShowButton(BOOL bShow);
  virtual void HighlightButton(BOOL bHighlight);
  // Docks the pane again; the button goes.
  virtual void UnSetAutoHideMode(CDockablePane* pFirstBarInGroup);
  virtual void ReplacePane(CDockablePane* pNewBar);

  BOOL IsVisible() const { return m_bVisible; }
  // TRUE while the pane is slid out.
  BOOL IsActive() const;
  BOOL IsHighlighted() const { return m_bHighlighted; }
  CRect GetRect() const { return m_rect; }
  DWORD GetAlignment() const { return m_dwAlignment; }
  BOOL IsHorizontal() const { return (m_dwAlignment & CBRS_ORIENT_HORZ) != 0; }
  BOOL IsTop() const { return (m_dwAlignment & (CBRS_ALIGN_TOP | CBRS_ALIGN_LEFT)) != 0; }
  CDockablePane* GetAutoHideWindow() const { return m_pAutoHideWindow; }
  CMFCAutoHideBar* GetParentToolBar() { return m_pParentBar; }
  // The width of the title text.
  int GetTextSize() const;

  static int m_nBorderSize, m_nMarginSize, m_nTextMargin, m_nTextSizeNoIcon;
  static BOOL m_bOverlappingTabs;

protected:
  CMFCAutoHideBar* m_pParentBar;
  CDockablePane* m_pAutoHideWindow;
  DWORD m_dwAlignment;
  CRect m_rect;
  BOOL m_bVisible, m_bHighlighted;
};

#endif  // __AFXAUTOHIDEBUTTON_H__
