// afxcolormenubutton.h - CMFCColorMenuButton, a toolbar or menu button
// that shows its color under its image and drops down a CMFCColorBar.
// A chosen color is kept for the command (GetColorByCmdID) and the
// command goes to the frame.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXCOLORMENUBUTTON_H__
#define __AFXCOLORMENUBUTTON_H__

#include <afxtoolbarmenubutton.h>
#include <afxcolorbar.h>

class CMFCColorMenuButton : public CMFCToolBarMenuButton {
  DECLARE_SERIAL(CMFCColorMenuButton)
  friend class CMFCColorBar;

public:
  CMFCColorMenuButton();
  CMFCColorMenuButton(UINT uiCmdID, LPCTSTR lpszText, CPalette* pPalette = NULL);
  virtual ~CMFCColorMenuButton();

  virtual void SetColor(COLORREF clr, BOOL bNotify = TRUE);
  COLORREF GetColor() const { return m_Color; }
  static void AFXAPI SetColorByCmdID(UINT uiCmdID, COLORREF color);
  static COLORREF AFXAPI GetColorByCmdID(UINT uiCmdID);
  static void AFXAPI SetColorName(COLORREF color, const CString& strName) {
    CMFCColorBar::SetColorName(color, strName);
  }

  void EnableAutomaticButton(LPCTSTR lpszLabel, COLORREF colorAutomatic, BOOL bEnable = TRUE);
  void EnableOtherButton(LPCTSTR lpszLabel, BOOL bAltColorDlg = TRUE, BOOL bEnable = TRUE);
  void EnableDocumentColors(LPCTSTR lpszLabel, BOOL bEnable = TRUE);
  void EnableTearOff(UINT uiID, int nVertDockColumns = -1, int nHorzDockRows = -1);
  void SetColumnsNumber(int nColumns) { m_nColumns = nColumns; }

  virtual void CopyFrom(const CMFCToolBarButton& src);
  virtual void Serialize(CArchive& ar);
  virtual BOOL OpenPopupMenu(CWnd* pWnd = NULL);
  virtual BOOL OnClick(CWnd* pWnd, BOOL bDelay = TRUE);
  virtual SIZE OnCalculateSize(CDC* pDC, const CSize& sizeDefault, BOOL bHorz);
  virtual void OnDraw(CDC* pDC, const CRect& rect, CMFCToolBarImages* pImages, BOOL bHorz = TRUE,
                      BOOL bCustomizeMode = FALSE, BOOL bHighlight = FALSE, BOOL bDrawBorder = TRUE,
                      BOOL bGrayDisabledButtons = TRUE);
  // "Other...": the color dialog. TRUE when a color was chosen.
  virtual BOOL OpenColorDialog(const COLORREF colorDefault, COLORREF& colorRes);

protected:
  // The document's colors, for the bar. The default gives none.
  virtual void GetDocumentColors(CList<COLORREF, COLORREF>& lstDocColors);

  CArray<COLORREF, COLORREF> m_Colors;
  COLORREF m_Color, m_colorAutomatic;
  CString m_strAutomaticButtonLabel, m_strOtherButtonLabel, m_strDocumentColorsLabel;
  BOOL m_bIsAutomaticButton, m_bIsOtherButton, m_bIsDocumentColors, m_bAltColorDlg;
  int m_nColumns, m_nVertDockColumns, m_nHorzDockRows;
  UINT m_uiTearOffBarID;
  CPalette* m_pPalette;
};

#endif  // __AFXCOLORMENUBUTTON_H__
