// afxoutlookbartabctrl.h - CMFCOutlookBarTabCtrl, the tabs of an Outlook
// bar: each page has a wide button. The buttons of the pages above the
// active one go at the top and the others at the bottom, with the active
// page between them. In the Outlook 2003 mode the page's name goes in a
// caption at the top, all the buttons go at the bottom under a splitter,
// and the pages that have no room get small buttons in a row.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXOUTLOOKBARTABCTRL_H__
#define __AFXOUTLOOKBARTABCTRL_H__

#include <afxbasetabctrl.h>

class CMFCOutlookBarPane;

class CMFCOutlookBarTabCtrl : public CMFCBaseTabCtrl {
  DECLARE_DYNCREATE(CMFCOutlookBarTabCtrl)
public:
  CMFCOutlookBarTabCtrl();
  virtual ~CMFCOutlookBarTabCtrl();

  virtual BOOL Create(const CRect& rect, CWnd* pParentWnd, UINT nID);
  // Adds a window (a control, not a pane) as a page.
  void AddControl(CWnd* pWndCtrl, LPCTSTR lpszName, int nImageID = -1, BOOL bDetachable = TRUE,
                  DWORD dwControlBarStyle = 0);
  virtual BOOL SetActiveTab(int iTab);
  virtual void RecalcLayout();
  virtual void GetTabArea(CRect& rectTabAreaTop, CRect& rectTabAreaBottom) const;
  virtual int GetTabFromPoint(CPoint& pt) const;
  virtual BOOL IsPtInTabArea(CPoint point) const;

  // The 2003 mode.
  void SetMode2003(BOOL bMode2003 = TRUE) { m_bIsMode2003 = bMode2003; }
  BOOL IsMode2003() const { return m_bIsMode2003; }
  // The number of wide page buttons (2003 mode); -1 is all.
  void SetVisiblePageButtons(int nVisiblePageButtons);
  int GetVisiblePageButtons() const { return m_nVisiblePageButtons; }
  BOOL CanShowFewerPageButtons() const;
  void ShowFewerPageButtons();
  BOOL CanShowMorePageButtons() const;
  void ShowMorePageButtons();
  CRect GetSplitterRect() const { return m_rectSplitter; }
  CRect GetCaptionRect() const { return m_rectCaption; }

  void SetPageButtonTextAlign(UINT uiAlign, BOOL bRedraw = TRUE);
  void SetBorderSize(int nBorderSize);
  int GetBorderSize() const { return m_nBorderSize; }
  int GetPageButtonHeight() const { return m_nPageButtonHeight; }
  // The page buttons slide when the page changes (classic look only).
  static void AFXAPI EnableAnimation(BOOL bEnable = TRUE) { m_bEnableAnimation = bEnable; }
  static BOOL AFXAPI IsAnimation() { return m_bEnableAnimation; }
  void EnableScrollButtons(BOOL bEnable = TRUE, BOOL bIsUp = TRUE, BOOL bIsDown = TRUE);

  virtual void OnDraw(CDC* pDC);
  virtual void OnDrawTab(CDC* pDC, CRect rectTab, int iTab, BOOL bIsActive);

protected:
  // The visible tabs that get a wide button in the 2003 mode.
  int _WideButtonCount() const;
  int _VisibleTabCount() const;

  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
  afx_msg void OnMouseMove(UINT nFlags, CPoint point);
  afx_msg LRESULT OnMouseLeave(WPARAM, LPARAM);
  afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
  DECLARE_MESSAGE_MAP()

  static BOOL m_bEnableAnimation;
  BOOL m_bIsMode2003;
  int m_nVisiblePageButtons, m_nPageButtonHeight, m_nBorderSize;
  UINT m_nPageButtonTextAlign;
  BOOL m_bScrollButtons;
  BOOL m_bSplitterDrag;
  CRect m_rectCaption, m_rectSplitter, m_rectIconRow;
};

#endif  // __AFXOUTLOOKBARTABCTRL_H__
