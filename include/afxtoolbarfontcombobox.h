// afxtoolbarfontcombobox.h - the font name and font size combo boxes of a
// toolbar. CMFCToolBarFontComboBox lists the fonts, each drawn with a mark
// of its type; CMFCToolBarFontSizeComboBox lists the sizes of a font.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXTOOLBARFONTCOMBOBOX_H__
#define __AFXTOOLBARFONTCOMBOBOX_H__

#include <afxtoolbarcomboboxbutton.h>
#include <afxfontcombobox.h>

class CMFCToolBarFontComboBox : public CMFCToolBarComboBoxButton {
  DECLARE_SERIAL(CMFCToolBarFontComboBox)
public:
  CMFCToolBarFontComboBox();
  CMFCToolBarFontComboBox(UINT uiID, int iImage, int nFontType = DEVICE_FONTTYPE | RASTER_FONTTYPE | TRUETYPE_FONTTYPE,
                          BYTE nCharSet = DEFAULT_CHARSET, DWORD dwStyle = CBS_DROPDOWN, int iWidth = 0,
                          BYTE nPitchAndFamily = DEFAULT_PITCH);
  virtual ~CMFCToolBarFontComboBox();

  virtual void CopyFrom(const CMFCToolBarButton& src);
  // Selects a font by its name; bExact wants the whole name, else the
  // first font whose name starts with it.
  BOOL SetFont(LPCTSTR lpszName, BYTE nCharSet = DEFAULT_CHARSET, BOOL bExact = FALSE);
  const CMFCFontInfo* GetFontDesc(int iIndex = -1) const {
    return (const CMFCFontInfo*)GetItemData(iIndex);
  }
  virtual CComboBox* CreateCombo(CWnd* pWndParent, const CRect& rect);
  virtual void RemoveAllItems();

  // The height of the items in the list.
  static int m_nFontHeight;

protected:
  // Lists the fonts of the types, character set and pitch asked for.
  void _RebuildFonts();
  static int CALLBACK _EnumProc(const LOGFONT* plf, const TEXTMETRIC* ptm, DWORD nType, LPARAM lParam);

  int m_nFontType;
  BYTE m_nCharSet, m_nPitchAndFamily;
  CObList m_lstFonts;  // CMFCFontInfo, which the items' data points to
};

class CMFCToolBarFontSizeComboBox : public CMFCToolBarComboBoxButton {
  DECLARE_SERIAL(CMFCToolBarFontSizeComboBox)
public:
  CMFCToolBarFontSizeComboBox();
  CMFCToolBarFontSizeComboBox(UINT uiID, int iImage, DWORD dwStyle = CBS_DROPDOWN, int iWidth = 0);
  virtual ~CMFCToolBarFontSizeComboBox();

  // Lists the sizes of a font: its own sizes for a bitmap font, the
  // usual ones for a scalable font.
  void RebuildFontSizes(const CString& strFontName);
  // The size in twips (1/20 point), or -1 with no valid size; -2 with an
  // empty text.
  int GetTwipSize() const;
  void SetTwipSize(int nSize);

protected:
  static int CALLBACK _EnumSizeProc(const LOGFONT* plf, const TEXTMETRIC* ptm, DWORD nType, LPARAM lParam);
  CString _TwipsToPointString(int nTwips) const;
  int m_nLogVert;
};

#endif  // __AFXTOOLBARFONTCOMBOBOX_H__
