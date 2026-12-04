// afxribboncolorbutton.h - CMFCRibbonColorButton, a ribbon button that
// shows a color under its image and drops a palette of colors down: the
// standard forty or groups of the program's, an Automatic button and a
// More Colors button that opens the color dialog.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONCOLORBUTTON_H__
#define __AFXRIBBONCOLORBUTTON_H__

#include <afxribbongallery.h>

class CMFCRibbonColorButton : public CMFCRibbonGallery {
  DECLARE_DYNCREATE(CMFCRibbonColorButton)
public:
  CMFCRibbonColorButton();
  CMFCRibbonColorButton(UINT nID, LPCTSTR lpszText, int nSmallImageIndex, COLORREF color = RGB(0, 0, 0));
  CMFCRibbonColorButton(UINT nID, LPCTSTR lpszText, BOOL bSimpleButtonLook, int nSmallImageIndex,
                        int nLargeImageIndex, COLORREF color = RGB(0, 0, 0));
  virtual ~CMFCRibbonColorButton();

  COLORREF GetColor() const { return m_Color; }
  void SetColor(COLORREF color);
  void UpdateColor(COLORREF color);
  COLORREF GetAutomaticColor() const { return m_ColorAutomatic; }
  COLORREF GetHighlightedColor() const { return m_ColorHighlighted; }
  void EnableAutomaticButton(LPCTSTR lpszLabel, COLORREF colorAutomatic, BOOL bEnable = TRUE,
                             LPCTSTR lpszToolTip = NULL, BOOL bOnTop = TRUE, BOOL bDrawBorder = FALSE);
  void EnableOtherButton(LPCTSTR lpszLabel, LPCTSTR lpszToolTip = NULL);
  void SetColorBoxSize(CSize sizeBox);
  CSize GetColorBoxSize() const { return m_sizeIcon; }
  void SetColumns(int nColumns) { m_nColumns = nColumns; }
  int GetColumns() const { return m_nColumns; }
  void AddColorsGroup(LPCTSTR lpszName, const CList<COLORREF, COLORREF>& lstColors,
                      BOOL bContiguousColumns = FALSE);
  void RemoveAllColorGroups();
  void SetDocumentColors(LPCTSTR lpszLabel, CList<COLORREF, COLORREF>& lstColors);
  void SetPalette(CPalette* pPalette);
  BOOL IsSimpleButtonLook() const { return m_bSimpleButtonLook; }
  int GetColorCount() const { return (int)m_arColors.GetSize(); }
  COLORREF GetColorAt(int nIndex) const { return nIndex >= 0 && nIndex < m_arColors.GetSize() ? m_arColors[nIndex] : (COLORREF)-1; }

  virtual void OnDrawPaletteIcon(CDC* pDC, CRect rectIcon, int nIconIndex, CMFCRibbonGalleryIcon* pIcon,
                                 COLORREF clrText);
  virtual BOOL OnClickPaletteIcon(int nIconIndex);
  virtual BOOL DrawImage(CDC* pDC, RibbonImageType type, CRect rectImage);
  virtual void OnDraw(CDC* pDC);
  virtual void OnClick(CPoint point);
  virtual CString _GetPopupTop() const { return m_bAutoButton ? m_strAutomatic : CString(); }
  virtual CString _GetPopupBottom() const { return m_bOtherButton ? m_strOther : CString(); }
  virtual void _OnPopupTop();
  virtual void _OnPopupBottom();
  virtual int _GetPopupColumns() const { return m_nColumns > 0 ? m_nColumns : 10; }
  virtual BOOL IsWholeRowHeight() const { return FALSE; }
  virtual void CopyFrom(const CMFCRibbonBaseElement& src);

  friend class _AfxRibbonXml;  // the ribbon XML (LoadFromResource, SaveToXMLBuffer)
protected:
  void _InitColors();
  void _Rebuild();
  COLORREF m_Color, m_ColorAutomatic, m_ColorHighlighted;
  CString m_strAutomatic, m_strOther;
  BOOL m_bAutoButton, m_bOtherButton, m_bSimpleButtonLook, m_bDefaultColors;
  int m_nColumns;
  CArray<COLORREF, COLORREF> m_arColors;
};

#endif  // __AFXRIBBONCOLORBUTTON_H__
