// afxcolorbar.h - CMFCColorBar, a bar of color boxes: the standard colors
// or a palette, an "Automatic" button above them, the document's colors
// and an "Other..." button (the color dialog) below. It docks as a pane,
// sits in a dialog as a control (CreateControl), or drops down from a
// CMFCColorButton or CMFCColorMenuButton. A chosen color goes to the
// button that dropped the bar, or as the command (the bar's ID) to the
// owner, where CMFCColorMenuButton::GetColorByCmdID gives it.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXCOLORBAR_H__
#define __AFXCOLORBAR_H__

#include <afxpane.h>
#include <afxtempl.h>

class CMFCColorButton;
class CMFCColorMenuButton;
class CMFCColorPopupWnd_;

class CMFCColorBar : public CPane {
  DECLARE_SERIAL(CMFCColorBar)
  friend class CMFCColorButton;
  friend class CMFCColorMenuButton;
  friend class CMFCColorPopupWnd_;

public:
  CMFCColorBar();
  CMFCColorBar(const CArray<COLORREF, COLORREF>& colors, COLORREF color, LPCTSTR lpszAutoColor,
               LPCTSTR lpszOtherColor, LPCTSTR lpszDocColors, CList<COLORREF, COLORREF>& lstDocColors,
               int nColumns, int nRowsDockHorz, int nColDockVert, COLORREF colorAutomatic, UINT nCommandID,
               CMFCColorButton* pParentBtn);
  virtual ~CMFCColorBar();

  // A pane on a frame, or a control of rect's size in a dialog.
  virtual BOOL Create(CWnd* pParentWnd, DWORD dwStyle = WS_CHILD | WS_VISIBLE | CBRS_TOP,
                      UINT nID = AFX_IDW_TOOLBAR, CPalette* pPalette = NULL, int nColumns = 0,
                      int nRowsDockHorz = 0, int nColDockVert = 0);
  virtual BOOL CreateControl(CWnd* pParentWnd, const CRect& rect, UINT nID, int nColumns = -1,
                             CPalette* pPalette = NULL);

  // ----- The colors.
  void SetColor(COLORREF color);
  COLORREF GetColor() const { return m_ColorSelected; }
  COLORREF GetHighlightedColor() const;
  void EnableAutomaticButton(LPCTSTR lpszLabel, COLORREF colorAutomatic, BOOL bEnable = TRUE);
  void EnableOtherButton(LPCTSTR lpszLabel, BOOL bAltColorDlg = TRUE, BOOL bEnable = TRUE);
  void SetDocumentColors(LPCTSTR lpszCaption, CList<COLORREF, COLORREF>& lstColors,
                         BOOL bShowWhenDocked = FALSE);
  const CArray<COLORREF, COLORREF>& GetColors() const { return m_colors; }
  // Fills arColors from the palette, or with the 40 standard colors.
  static int AFXAPI InitColors(CPalette* pPalette, CArray<COLORREF, COLORREF>& arColors);
  static void AFXAPI SetColorName(COLORREF color, const CString& strName);
  static BOOL AFXAPI GetColorName(COLORREF color, CString& strName);

  // ----- The layout.
  void SetHorzMargin(int nHorzMargin);
  void SetVertMargin(int nVertMargin);
  int GetHorzMargin() const { return m_nHorzMargin; }
  int GetVertMargin() const { return m_nVertMargin; }
  // Sizes the boxes to fill the window (a control).
  void ContextToSize(BOOL bSquareButtons = TRUE, BOOL bCenterButtons = TRUE);
  virtual CSize CalcSize(BOOL bVertDock);

  UINT GetCommandID() const { return m_nCommandID; }
  void SetCommandID(UINT nCommandID) { m_nCommandID = nCommandID; }
  BOOL IsTearOff() const { return m_bIsTearOff; }

protected:
  // One thing on the bar: a color box, or the "Automatic" or "Other" button.
  enum ItemKind { ItemColor, ItemDocColor, ItemAuto, ItemOther };
  struct Item {
    ItemKind kind;
    COLORREF color;
    CRect rect;
  };

  // Called when the user chooses an item. The default notifies the
  // parent button, or sends the command to the owner.
  virtual void OnChooseItem(int iItem);
  // "Other...": the color dialog. TRUE when a color was chosen.
  virtual BOOL OpenColorDialog(const COLORREF colorDefault, COLORREF& colorRes);
  virtual void OnDrawItem(CDC* pDC, const Item& item, BOOL bHot, BOOL bSelected);
  // Tells the parent button or the owner about a new color.
  virtual void NotifyColor(COLORREF color);

  // Lays the items out for nColumns boxes a row. bCalcOnly gives the size.
  CSize _Layout(int nColumns, BOOL bCalcOnly = FALSE);
  int _Columns() const;
  int _HitTest(CPoint pt) const;
  // The nearest item in a direction from iFrom (VK_LEFT ... VK_DOWN).
  int _Neighbor(int iFrom, UINT nDirection) const;
  void _SetHot(int iItem);
  void _InvalidateItem(int iItem);

  afx_msg void OnPaint();
  afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  afx_msg void OnSize(UINT nType, int cx, int cy);
  afx_msg void OnMouseMove(UINT nFlags, CPoint point);
  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
  afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
  afx_msg UINT OnGetDlgCode();
  afx_msg LRESULT OnMouseLeave(WPARAM wParam, LPARAM lParam);
  afx_msg void OnSetFocus(CWnd* pOldWnd);
  afx_msg void OnKillFocus(CWnd* pNewWnd);
  DECLARE_MESSAGE_MAP()

  CArray<COLORREF, COLORREF> m_colors;
  CList<COLORREF, COLORREF> m_lstDocColors;
  CArray<Item, const Item&> m_items;
  COLORREF m_ColorSelected, m_ColorAutomatic;
  CString m_strAutoColor, m_strOtherColor, m_strDocColors;
  int m_nNumColumns, m_nNumRowsHorz, m_nNumColumnsVert;
  int m_nHorzMargin, m_nVertMargin, m_nHot;
  CSize m_BoxSize;
  CRect m_rectDocCaption;  // the document colors' caption, empty when none
  UINT m_nCommandID;
  BOOL m_bIsTearOff, m_bShowDocColorsWhenDocked, m_bAltColorDlg, m_bIsCtrl, m_bTracking, m_bCenterButtons;
  CMFCColorButton* m_pParentBtn;
  CMFCColorPopupWnd_* m_pPopup;  // the popup that shows the bar, if any
  CPalette* m_pPalette;
};

#endif  // __AFXCOLORBAR_H__
