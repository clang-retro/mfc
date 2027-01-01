// afxcaptionbar.h - CMFCCaptionBar, a bar across the frame under the
// toolbars that shows a button, an image and a line of text, each at the
// left, the right or the center. In message bar mode (as Office shows a
// warning) it also has a close button. The button's command goes to the
// frame.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXCAPTIONBAR_H__
#define __AFXCAPTIONBAR_H__

#include <afxpane.h>

class CMFCCaptionBar : public CPane {
  DECLARE_DYNCREATE(CMFCCaptionBar)

public:
  enum BarElement { ELEM_BUTTON, ELEM_TEXT, ELEM_ICON };
  enum BarElementAlignment { ALIGN_INVALID, ALIGN_LEFT, ALIGN_RIGHT, ALIGN_CENTER };

  CMFCCaptionBar();
  virtual ~CMFCCaptionBar();

  virtual BOOL Create(DWORD dwStyle, CWnd* pParentWnd, UINT uID, int nHeight = -1, BOOL bIsMessageBarMode = FALSE);

  // ----- The button.
  void SetButton(LPCTSTR lpszLabel, UINT uiCmdUI, BarElementAlignment btnAlignmnet = ALIGN_LEFT,
                 BOOL bHasDropDownArrow = TRUE);
  void SetButtonToolTip(LPCTSTR lpszToolTip, LPCTSTR lpszDescription = NULL);
  void SetButtonPressed(BOOL bPresed = TRUE);
  void EnableButton(BOOL bEnable = TRUE);
  void RemoveButton();
  BOOL IsButtonEnabled() const { return m_bBtnEnabled; }
  BOOL IsButtonPressed() const { return m_bBtnPressed; }
  UINT GetButtonCommand() const { return m_uiBtnID; }

  // ----- The image: an icon or a bitmap.
  void SetIcon(HICON hIcon, BarElementAlignment iconAlignment = ALIGN_RIGHT);
  void RemoveIcon();
  void SetBitmap(HBITMAP hBitmap, COLORREF clrTransparent, BOOL bStretch = FALSE,
                 BarElementAlignment bmpAlignment = ALIGN_RIGHT);
  void SetBitmap(UINT uiBmpResID, COLORREF clrTransparent, BOOL bStretch = FALSE,
                 BarElementAlignment bmpAlignment = ALIGN_RIGHT);
  void RemoveBitmap();
  void SetImageToolTip(LPCTSTR lpszToolTip, LPCTSTR lpszDescription = NULL);

  // ----- The text.
  void SetText(const CString& strText, BarElementAlignment textAlignment = ALIGN_RIGHT);
  void RemoveText();
  CString GetText() const { return m_strText; }

  // ----- The look.
  void SetFlatBorder(BOOL bFlat = TRUE) { m_bFlatBorder = bFlat; }
  void SetMargin(int nMargin) { m_nMargin = nMargin; }
  int GetMargin() const { return m_nMargin; }
  BarElementAlignment GetAlignment(BarElement elem);
  BOOL IsMessageBarMode() const { return m_bIsMessageBarMode; }
  virtual BOOL DoesAllowDynInsertBefore() const { return FALSE; }
  virtual CSize CalcFixedLayout(BOOL bStretch, BOOL bHorz);
  virtual void RecalcLayout();

  // Where each part is, after RecalcLayout: client coordinates, empty
  // when the part is not there.
  CRect GetButtonRect() const { return m_rectButton; }
  CRect GetImageRect() const { return m_rectImage; }
  CRect GetTextRect() const { return m_rectText; }
  CRect GetCloseButtonRect() const { return m_rectClose; }

  COLORREF m_clrBarText, m_clrBarBackground, m_clrBarBorder;

protected:
  virtual void OnDrawBackground(CDC* pDC, CRect rect);
  virtual void OnDrawBorder(CDC* pDC, CRect rect);
  virtual void OnDrawButton(CDC* pDC, CRect rect, const CString& strButton, BOOL bEnabled);
  virtual void OnDrawText(CDC* pDC, CRect rect, const CString& strText);
  virtual void OnDrawImage(CDC* pDC, CRect rect);
  // The close button of a message bar hides the bar.
  virtual void OnClose();
  CSize _ImageSize() const;
  CSize _ButtonSize(CDC* pDC) const;
  // Places a part of this size on its side of rectAvail, and takes its
  // room out of rectAvail.
  void _Place(BarElementAlignment align, CSize size, CRect& rectAvail, CRect& rectOut);
  // The part under pt: 1 button, 2 close button, 0 none.
  int _HitTest(CPoint pt) const;

  afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
  afx_msg void OnPaint();
  afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  afx_msg void OnSize(UINT nType, int cx, int cy);
  afx_msg void OnMouseMove(UINT nFlags, CPoint point);
  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
  afx_msg LRESULT OnMouseLeave(WPARAM wParam, LPARAM lParam);
  afx_msg void OnDestroy();
  afx_msg void OnSysColorChange();
  afx_msg LRESULT OnSetFont(WPARAM wParam, LPARAM lParam);
  afx_msg LRESULT OnGetFont(WPARAM wParam, LPARAM lParam);
  DECLARE_MESSAGE_MAP()

  CString m_strBtnText, m_strText, m_strBtnToolTip, m_strBtnDescription, m_strImageToolTip, m_strImageDescription;
  UINT m_uiBtnID;
  HICON m_hIcon;
  HBITMAP m_hBitmap;
  COLORREF m_clrTransparent;
  BOOL m_bStretchImage, m_bFlatBorder, m_bIsMessageBarMode, m_bBtnEnabled, m_bBtnPressed, m_bBtnHasDropDownArrow;
  BarElementAlignment m_btnAlignment, m_iconAlignment, m_textAlignment;
  int m_nMargin, m_nBorderSize, m_nDefaultHeight, m_nHot, m_nPressed;
  CRect m_rectButton, m_rectImage, m_rectText, m_rectClose;
  HFONT m_hFont;
  CToolTipCtrl* m_pToolTip;
};

#endif  // __AFXCAPTIONBAR_H__
