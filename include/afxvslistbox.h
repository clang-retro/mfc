// afxvslistbox.h - CVSListBox, an editable list with a caption row and
// buttons to add, delete and move items, as in the option pages of
// Visual Studio. CVSListBoxBase has the caption and the buttons, and
// leaves the items to a derived class.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXVSLISTBOX_H__
#define __AFXVSLISTBOX_H__

#ifndef __AFXWIN_H__
#include <afxwin.h>
#endif
#include <afxcmn.h>
#include <afxeditbrowsectrl.h>

// The standard buttons, for SetStandardButtons.
#define AFX_VSLISTBOX_BTN_NEW 0x0001
#define AFX_VSLISTBOX_BTN_DELETE 0x0002
#define AFX_VSLISTBOX_BTN_UP 0x0004
#define AFX_VSLISTBOX_BTN_DOWN 0x0008

// Their command IDs.
#define AFX_VSLISTBOX_BTN_NEW_ID ((UINT)(-11))
#define AFX_VSLISTBOX_BTN_DELETE_ID ((UINT)(-12))
#define AFX_VSLISTBOX_BTN_UP_ID ((UINT)(-13))
#define AFX_VSLISTBOX_BTN_DOWN_ID ((UINT)(-14))

class CVSListBoxBase;

// The edit control of an item that has a browse button.
class CVSListBoxEditCtrl : public CMFCEditBrowseCtrl {
public:
  CVSListBoxEditCtrl() : m_pOwner(NULL) {}
  virtual void OnBrowse();
  CVSListBoxBase* m_pOwner;
};

class CVSListBoxBase : public CStatic {
  DECLARE_DYNAMIC(CVSListBoxBase)
public:
  CVSListBoxBase();
  virtual ~CVSListBoxBase();

  // ----- Buttons.
  BOOL SetStandardButtons(UINT uiBtns = AFX_VSLISTBOX_BTN_NEW | AFX_VSLISTBOX_BTN_DELETE | AFX_VSLISTBOX_BTN_UP |
                                        AFX_VSLISTBOX_BTN_DOWN);
  BOOL AddButton(UINT uiImageResId, LPCTSTR lpszTooltip = NULL, WORD wKeyAccelerator = 0, BYTE fVirt = 0,
                 UINT uiButtonID = 0);
  BOOL EnableButton(int iButton, BOOL bEnable = TRUE);
  int GetButtonNum(UINT uiID) const;
  UINT GetButtonID(int iButton) const;
  int GetButtonsCount() const { return (int)m_arButtons.GetSize(); }
  CRect GetButtonRect(int iButton) const;
  CString GetButtonTooltip(int iButton) const;
  void EnableBrowseButton(BOOL bEnable = TRUE) { m_bBrowseButton = bEnable; }
  BOOL HasBrowseButton() const { return m_bBrowseButton; }

  // ----- Items, as the derived class keeps them.
  virtual int AddItem(const CString& strText, DWORD_PTR dwData = 0, int iIndex = -1) = 0;
  virtual BOOL RemoveItem(int iIndex) = 0;
  virtual int GetCount() const = 0;
  virtual int GetSelItem() const = 0;
  virtual BOOL SelectItem(int iItem) = 0;
  virtual CString GetItemText(int iIndex) const = 0;
  virtual void SetItemText(int iIndex, const CString& strText) = 0;
  virtual DWORD_PTR GetItemData(int iIndex) const = 0;
  virtual void SetItemData(int iIndex, DWORD_PTR dwData) = 0;
  virtual BOOL EditItem(int iIndex) = 0;

  // ----- Events for the application.
  virtual void OnClickButton(int iButton);
  virtual void OnKey(WORD wKey, BYTE fFlags);
  virtual void OnEndEditLabel(LPCTSTR lpszLabel);
  virtual void OnSelectionChanged() {}
  virtual BOOL OnBeforeRemoveItem(int iItem) { return TRUE; }
  virtual void OnAfterAddItem(int iItem) {}
  virtual void OnAfterRenameItem(int iItem) {}
  virtual void OnAfterMoveItemUp(int iItem) {}
  virtual void OnAfterMoveItemDown(int iItem) {}
  virtual void OnBrowse() {}

  // Sets up the control. Create and subclassing call it.
  virtual void Init();

protected:
  struct ButtonInfo {
    UINT uiID;
    CString strTooltip;
    WORD wKey;
    BYTE fVirt;
    HBITMAP hBitmap;  // NULL for a standard button, which draws a glyph
    BOOL bEnabled;
    CRect rect;
  };

  virtual void CreateNewItem();
  virtual CWnd* GetListWnd() const = 0;
  virtual void OnCreateList() = 0;
  virtual void OnDrawCaption(CDC* pDC, CRect rect);
  virtual void OnDrawButton(CDC* pDC, const ButtonInfo& button, BOOL bHot, BOOL bPressed);
  void AdjustLayout();
  int HitTestButton(CPoint point) const;
  void MoveItem(int iFrom, int iTo);
  void _AttachBrowseEdit(HWND hWndEdit);

  virtual void PreSubclassWindow();
  virtual BOOL PreTranslateMessage(MSG* pMsg);
  // Gives each button with a tip a tool in the tooltip control.
  void _UpdateToolTips();
  afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
  afx_msg void OnDestroy();
  afx_msg void OnSize(UINT nType, int cx, int cy);
  afx_msg void OnPaint();
  afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  afx_msg LRESULT OnNcHitTest(CPoint point);
  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
  afx_msg void OnMouseMove(UINT nFlags, CPoint point);
  afx_msg void OnCancelMode();
  afx_msg void OnSetFocus(CWnd* pOldWnd);
  afx_msg LRESULT OnSetText(WPARAM wParam, LPARAM lParam);
  afx_msg LRESULT OnSetFont(WPARAM wParam, LPARAM lParam);
  DECLARE_MESSAGE_MAP()

  CArray<ButtonInfo*, ButtonInfo*> m_arButtons;  // owned
  UINT m_uiStandardBtns;
  CRect m_rectCaption;
  int m_iHotButton, m_iPressedButton;
  int m_iEditItem;  // the item being edited, or -1
  BOOL m_bInitialized, m_bNewItem, m_bBrowseButton;
  CVSListBoxEditCtrl m_wndEdit;
  CToolTipCtrl m_wndToolTip;  // the buttons' tips
  int m_nToolTips;            // the tools in it, with IDs 1 to m_nToolTips
};

class CVSListBox : public CVSListBoxBase {
  DECLARE_DYNAMIC(CVSListBox)
public:
  CVSListBox();
  virtual ~CVSListBox();

  virtual int AddItem(const CString& strText, DWORD_PTR dwData = 0, int iIndex = -1);
  virtual BOOL RemoveItem(int iIndex);
  virtual int GetCount() const;
  virtual int GetSelItem() const;
  virtual BOOL SelectItem(int iItem);
  virtual CString GetItemText(int iIndex) const;
  virtual void SetItemText(int iIndex, const CString& strText);
  virtual DWORD_PTR GetItemData(int iIndex) const;
  virtual void SetItemData(int iIndex, DWORD_PTR dwData);
  virtual BOOL EditItem(int iIndex);

  CListCtrl* GetListCtrl() const { return m_pWndList; }

protected:
  virtual CWnd* GetListWnd() const { return m_pWndList; }
  virtual void OnCreateList();

  afx_msg void OnKeyDownList(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnBeginLabelEdit(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnEndLabelEdit(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnItemChanged(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnDblClkList(NMHDR* pNMHDR, LRESULT* pResult);
  DECLARE_MESSAGE_MAP()

  CListCtrl* m_pWndList;
};

#endif  // __AFXVSLISTBOX_H__
