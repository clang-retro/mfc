// afxribboncombobox.h - CMFCRibbonComboBox, a combo box on a ribbon
// panel (a real combo box control, with or without its edit box) that
// runs its command when an item is picked; and CMFCRibbonFontComboBox,
// filled with the fonts installed.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONCOMBOBOX_H__
#define __AFXRIBBONCOMBOBOX_H__

#include <afxribbonedit.h>
#include <afxfontcombobox.h>

class CMFCRibbonComboBox;

class _AfxRibbonComboCtrl : public CComboBox {
public:
  _AfxRibbonComboCtrl(CMFCRibbonComboBox& combo) : m_combo(combo) {}
  virtual BOOL PreTranslateMessage(MSG* pMsg);

protected:
  afx_msg BOOL OnSelEndOK();
  afx_msg BOOL OnEditChange();
  DECLARE_MESSAGE_MAP()
  CMFCRibbonComboBox& m_combo;
};

class CMFCRibbonComboBox : public CMFCRibbonEdit {
  DECLARE_DYNCREATE(CMFCRibbonComboBox)
  friend class _AfxRibbonComboCtrl;

public:
  CMFCRibbonComboBox();
  CMFCRibbonComboBox(UINT nID, BOOL bHasEditBox = TRUE, int nWidth = -1, LPCTSTR lpszLabel = NULL,
                     int nImage = -1);
  virtual ~CMFCRibbonComboBox();

  INT_PTR AddItem(LPCTSTR lpszItem, DWORD_PTR dwData = 0);
  INT_PTR GetCount() const { return m_lstItems.GetCount(); }
  LPCTSTR GetItem(int iIndex) const;
  DWORD_PTR GetItemData(int iIndex) const;
  int GetCurSel() const { return m_iSelIndex; }
  void RemoveAllItems();
  BOOL SelectItem(int iIndex);
  BOOL SelectItem(DWORD_PTR dwData);
  BOOL SelectItem(LPCTSTR lpszText);
  BOOL DeleteItem(int iIndex);
  BOOL DeleteItem(DWORD_PTR dwData);
  BOOL DeleteItem(LPCTSTR lpszText);
  int FindItem(LPCTSTR lpszText) const;
  int GetDropDownHeight() const { return m_nDropDownHeight; }
  void SetDropDownHeight(int nHeight) { m_nDropDownHeight = nHeight; }
  void EnableDropDownListResize(BOOL bEnable = FALSE) { m_bResizeDropDownList = bEnable; }
  BOOL IsResizeDropDownList() const { return m_bResizeDropDownList; }
  BOOL HasEditBox() const { return m_bHasEditBox; }
  CComboBox* GetComboBoxCtrl() const { return m_pWndCombo; }

  virtual void OnSelectItem(int nItem);
  virtual CSize GetRegularSize(CDC* pDC);
  virtual void CopyFrom(const CMFCRibbonBaseElement& src);
  virtual void OnDraw(CDC* pDC);
  virtual void OnEnable(BOOL bEnable);

protected:
  virtual BOOL _CreateControl();
  virtual void _DestroyControl();
  virtual void _MoveControl();
  virtual void _FillControl();

  CStringList m_lstItems;
  CList<DWORD_PTR, DWORD_PTR> m_lstItemData;
  int m_iSelIndex, m_nDropDownHeight;
  BOOL m_bHasEditBox, m_bResizeDropDownList;
  _AfxRibbonComboCtrl* m_pWndCombo;
};

class CMFCRibbonFontComboBox : public CMFCRibbonComboBox {
  DECLARE_DYNCREATE(CMFCRibbonFontComboBox)
public:
  CMFCRibbonFontComboBox();
  CMFCRibbonFontComboBox(UINT nID, int nFontType = DEVICE_FONTTYPE | RASTER_FONTTYPE | TRUETYPE_FONTTYPE,
                         BYTE nCharSet = DEFAULT_CHARSET, BYTE nPitchAndFamily = DEFAULT_PITCH, int nWidth = -1);
  virtual ~CMFCRibbonFontComboBox();

  BOOL SetFont(LPCTSTR lpszName, BYTE nCharSet = DEFAULT_CHARSET, BOOL bExact = FALSE);
  const CMFCFontInfo* GetFontDesc(int iIndex = -1) const;
  void RebuildFonts(int nFontType = DEVICE_FONTTYPE | RASTER_FONTTYPE | TRUETYPE_FONTTYPE,
                    BYTE nCharSet = DEFAULT_CHARSET, BYTE nPitchAndFamily = DEFAULT_PITCH);
  int GetFontType() const { return m_nFontType; }
  BYTE GetCharSet() const { return m_nCharSet; }
  BYTE GetPitchAndFamily() const { return m_nPitchAndFamily; }
  virtual void CopyFrom(const CMFCRibbonBaseElement& src);

protected:
  void _ClearFonts();
  int m_nFontType;
  BYTE m_nCharSet, m_nPitchAndFamily;
};

#endif  // __AFXRIBBONCOMBOBOX_H__
