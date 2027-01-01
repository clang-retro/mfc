// afxcolordialog.h - CMFCColorDialog, the Feature Pack's color dialog: a
// "Standard" page with a honeycomb of colors and grays, a "Custom" page
// with a hue and saturation field, a luminance bar and the RGB and HSL
// values, and the new and current colors side by side.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXCOLORDIALOG_H__
#define __AFXCOLORDIALOG_H__

#include <afxdialogex.h>
#include <afxcolorpickerctrl.h>

class CMFCColorDialog : public CDialogEx {
  DECLARE_DYNAMIC(CMFCColorDialog)

public:
  CMFCColorDialog(COLORREF clrInit = 0, DWORD dwFlags = 0, CWnd* pParentWnd = NULL, HPALETTE hPal = NULL);
  virtual ~CMFCColorDialog();

  virtual INT_PTR DoModal();
  COLORREF GetColor() const { return m_NewColor; }
  void SetCurrentColor(COLORREF rgb);
  void SetNewColor(COLORREF rgb);
  CPalette* GetPalette() const { return m_pPalette; }
  // The pages' values as the dialog shows them.
  void SetPageOne(BYTE R, BYTE G, BYTE B);
  void SetPageTwo(BYTE R, BYTE G, BYTE B);
  // The page shown: 0 for "Standard", 1 for "Custom".
  int GetActivePage() const { return m_nActivePage; }
  void SetActivePage(int nPage);

protected:
  virtual BOOL OnInitDialog();
  virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
  virtual BOOL OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* pResult);
  // Shows rgb in every control but the one that changed it (nFromID).
  void _UpdateControls(COLORREF rgb, UINT nFromID);
  void _ShowPage(int nPage);

  afx_msg void OnPaint();
  afx_msg void OnDestroy();
  DECLARE_MESSAGE_MAP()

  COLORREF m_CurrentColor, m_NewColor;
  DWORD m_dwFlags;
  int m_nActivePage;
  BOOL m_bInUpdate;
  CPalette* m_pPalette;
  CTabCtrl m_wndTabs;
  CMFCColorPickerCtrl m_wndHex, m_wndHexGray, m_wndPicker, m_wndLum;
  CByteArray m_template;
};

#endif  // __AFXCOLORDIALOG_H__
