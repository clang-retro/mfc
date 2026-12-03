// afxribbonstatusbarpane.h - CMFCRibbonStatusBarPane, a pane of the
// ribbon status bar: text and an icon, an animation it can play, a
// width kept for its longest text; static, or a button that runs its
// command.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONSTATUSBARPANE_H__
#define __AFXRIBBONSTATUSBARPANE_H__

#include <afxribbonbutton.h>
#include <afxtoolbarimages.h>

class CMFCRibbonStatusBarPane : public CMFCRibbonButton {
  DECLARE_DYNCREATE(CMFCRibbonStatusBarPane)
  friend class CMFCRibbonStatusBar;

public:
  CMFCRibbonStatusBarPane();
  CMFCRibbonStatusBarPane(UINT nCmdID, LPCTSTR lpszText, BOOL bIsStatic = TRUE, HICON hIcon = NULL,
                          LPCTSTR lpszAlmostLargeText = NULL, BOOL bAlphaBlendIcon = FALSE);
  CMFCRibbonStatusBarPane(UINT nCmdID, LPCTSTR lpszText, HBITMAP hBmpAnimationList, int cxAnimation = 16,
                          COLORREF clrTransp = RGB(192, 192, 192), HICON hIcon = NULL, BOOL bIsStatic = TRUE,
                          BOOL bDontScaleInHighDPI = FALSE, LPCTSTR lpszAlmostLargeText = NULL,
                          BOOL bAlphaBlendIcon = FALSE);
  CMFCRibbonStatusBarPane(UINT nCmdID, LPCTSTR lpszText, UINT uiAnimationListResID, int cxAnimation = 16,
                          COLORREF clrTransp = RGB(192, 192, 192), HICON hIcon = NULL, BOOL bIsStatic = TRUE,
                          BOOL bDontScaleInHighDPI = FALSE, LPCTSTR lpszAlmostLargeText = NULL,
                          BOOL bAlphaBlendIcon = FALSE);
  virtual ~CMFCRibbonStatusBarPane();

  void SetAlmostLargeText(LPCTSTR lpszAlmostLargeText) { m_strAlmostLargeText = lpszAlmostLargeText; }
  LPCTSTR GetAlmostLargeText() const { return m_strAlmostLargeText; }
  BOOL IsStatic() const { return m_bIsStatic; }
  void SetTextAlign(int nAlign) { m_nTextAlign = nAlign; }
  int GetTextAlign() const { return m_nTextAlign; }
  BOOL IsExtended() const { return m_bIsExtended; }

  void SetAnimationList(HBITMAP hBmpAnimationList, int cxAnimation = 16, COLORREF clrTransp = RGB(192, 192, 192),
                        BOOL bDontScaleInHighDPI = FALSE);
  BOOL SetAnimationList(UINT uiAnimationListResID, int cxAnimation = 16, COLORREF clrTransp = RGB(192, 192, 192),
                        BOOL bDontScaleInHighDPI = FALSE);
  void StartAnimation(UINT nFrameDelay = 500, UINT nDuration = (UINT)-1);
  void StopAnimation();
  BOOL IsAnimation() const { return m_bAnimating; }
  int GetCurrentFrame() const { return m_nCurrFrame; }
  virtual void OnFinishAnimation() {}

  virtual CSize GetRegularSize(CDC* pDC);
  virtual CSize GetCompactSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual CSize GetIntermediateSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual void OnDraw(CDC* pDC);
  virtual void OnSetCmdText(LPCTSTR lpszText);
  virtual void OnClick(CPoint point);
  virtual void OnLButtonDown(CPoint point);
  virtual BOOL HasMenu() const { return CMFCRibbonButton::HasMenu(); }
  virtual BOOL IsAlwaysLargeImage() const { return FALSE; }
  virtual BOOL CanBeAddedToQuickAccessToolBar() const { return FALSE; }
  virtual void CopyFrom(const CMFCRibbonBaseElement& src);
  // A tick of the animation timer; FALSE when it has ended.
  BOOL _OnAnimationTimer();

protected:
  void _Init(LPCTSTR lpszAlmostLargeText, BOOL bIsStatic);

  CString m_strAlmostLargeText;
  BOOL m_bIsStatic, m_bIsExtended, m_bAnimating;
  int m_nTextAlign, m_nCurrFrame;
  CMFCToolBarImages m_AnimImages;
  DWORD m_dwAnimStart, m_dwAnimDuration;
};

#endif  // __AFXRIBBONSTATUSBARPANE_H__
