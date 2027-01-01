// afxcolorpickerctrl.h - CMFCColorPickerCtrl, a control that picks a color
// in one of four ways: a hue and saturation field (PICKER), a luminance
// bar (LUMINANCE), a honeycomb of colors (HEX) or of grays
// (HEX_GREYSCALE). The parent gets BN_CLICKED when the color changes.
//
// Hue, saturation and luminance are 0 to 1.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXCOLORPICKERCTRL_H__
#define __AFXCOLORPICKERCTRL_H__

#ifndef __AFXWIN_H__
#include <afxwin.h>
#endif
#include <afxtempl.h>

class CMFCColorPickerCtrl : public CButton {
  DECLARE_DYNAMIC(CMFCColorPickerCtrl)

public:
  enum COLORTYPE { CURRENT, LUMINANCE, PICKER, HEX, HEX_GREYSCALE };

  CMFCColorPickerCtrl();
  virtual ~CMFCColorPickerCtrl();

  void SetType(COLORTYPE colorType);
  COLORTYPE GetType() const { return m_COLORTYPE; }
  void SetPalette(CPalette* pPalette);
  void SetColor(COLORREF Color);
  COLORREF GetColor() const { return m_colorNew; }
  void SetOriginalColor(COLORREF ref) { m_colorOriginal = ref; }
  COLORREF GetOriginalColor() const { return m_colorOriginal; }
  void SetHue(double Hue);
  double GetHue() const { return m_dblHue; }
  void SetLuminance(double Luminance);
  double GetLuminance() const { return m_dblLum; }
  void SetSaturation(double Saturation);
  double GetSaturation() const { return m_dblSat; }
  void SetLuminanceBarWidth(int w);
  // Selects the honeycomb cell of this color, if there is one.
  void SelectCellHexagon(BYTE R, BYTE G, BYTE B);

  // The honeycomb's cells: their colors and centers (HEX and
  // HEX_GREYSCALE).
  int GetCellCount() const { return (int)m_arCells.GetSize(); }
  COLORREF GetCellColor(int i) const { return m_arCells[i].color; }
  CPoint GetCellCenter(int i) const { return m_arCells[i].pt; }

protected:
  struct Cell {
    COLORREF color;
    CPoint pt;
    int nRadius;
  };

  virtual void DrawCursor(CDC* pDC, const CRect& rect);
  virtual void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);
  virtual void PreSubclassWindow();

  void _DrawPicker(CDC* pDC, const CRect& rect);
  void _DrawLuminanceBar(CDC* pDC, const CRect& rect);
  void _DrawHex(CDC* pDC);
  void _BuildCells();
  int _CellFromPoint(CPoint pt) const;
  // Sets the color from a point on the control (a click or a drag).
  void _SelectAt(CPoint pt);
  CRect _LuminanceBar() const;
  void _NotifyParent();
  void _FromColor(COLORREF color);

  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
  afx_msg void OnMouseMove(UINT nFlags, CPoint point);
  afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
  afx_msg UINT OnGetDlgCode();
  afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  afx_msg void OnSize(UINT nType, int cx, int cy);
  afx_msg void OnCancelMode();
  DECLARE_MESSAGE_MAP()

  COLORTYPE m_COLORTYPE;
  double m_dblHue, m_dblSat, m_dblLum;
  COLORREF m_colorNew, m_colorOriginal;
  int m_nLumBarWidth, m_iSelectedCell;
  BOOL m_bTracking;
  CArray<Cell, const Cell&> m_arCells;
  CPalette* m_pPalette;
};

#endif  // __AFXCOLORPICKERCTRL_H__
