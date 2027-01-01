// afxkeymapdialog.h - CMFCKeyMapDialog, a dialog that shows the keys of
// the frame's commands, by category, and copies or prints the list.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXKEYMAPDIALOG_H__
#define __AFXKEYMAPDIALOG_H__

#include <afxdialogex.h>
#include <afxcmn.h>

class CMFCToolBarButton;
class CMFCToolBarsCustomizeDialog;

class CMFCKeyMapDialog : public CDialogEx {
public:
  // pWndParentFrame: the frame whose menus and keys the dialog shows.
  // bEnablePrint: TRUE to show the Print button.
  CMFCKeyMapDialog(CFrameWnd* pWndParentFrame, BOOL bEnablePrint = FALSE);
  virtual ~CMFCKeyMapDialog();

  // The list control of commands: Command, Keys and Description.
  CListCtrl& GetKeyMapList() { return m_KeymapList; }

protected:
  virtual BOOL OnInitDialog();
  afx_msg void OnSelChangeCategory();
  afx_msg void OnCopy();
  afx_msg void OnPrint();
  afx_msg void OnColumnClick(NMHDR* pNMHDR, LRESULT* pResult);
  DECLARE_MESSAGE_MAP()

  // Adds the columns of the list.
  virtual void OnSetColumns();
  // Sets the widths of the columns to fit the list.
  virtual void SetColumnsWidth();
  // Adds the list item for one command at position nItem.
  virtual void OnInsertItem(CMFCToolBarButton* pButton, int nItem);
  // Prints the list: each page has a header and the items that fit.
  virtual void PrintKeyMap();
  // Puts the list, a line for each item, on the clipboard as text.
  virtual void CopyKeyMap();
  // Draws the header at y on the print DC; returns its height.
  virtual int OnPrintHeader(CDC& dc, int nPage, int cx) const;
  // Draws item nItem at y; with bCalcOnly, only measures it. Returns its height.
  virtual int OnPrintItem(CDC& dc, int nItem, int y, int cx, BOOL bCalcOnly) const;
  // The item's columns as one line of text, with tabs between them.
  virtual CString FormatItem(int nItem) const;
  // The keys that send uiCmdID, with the keyboard manager's delimiter.
  virtual CString GetCommandKeys(UINT uiCmdID) const;

  CListCtrl m_KeymapList;
  CComboBox m_wndCategoryList;
  CStatic m_wndViewIcon;
  CFrameWnd* m_pWndParentFrame;
  BOOL m_bEnablePrint;
  int m_nSortedCol;
  BOOL m_bSortAscending;
  HACCEL m_hAccelTable;
  LPACCEL m_lpAccel;
  int m_nAccelSize;
  CMFCToolBarsCustomizeDialog* m_pDlgCust;
  CByteArray m_template;
};

#endif  // __AFXKEYMAPDIALOG_H__
