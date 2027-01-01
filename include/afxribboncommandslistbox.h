// afxribboncommandslistbox.h - CMFCRibbonCommandsListBox, a list box of
// ribbon commands with their small pictures, for the ribbon's customize
// dialogs.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONCOMMANDSLISTBOX_H__
#define __AFXRIBBONCOMMANDSLISTBOX_H__

#include <afxwin.h>

class CMFCRibbonBar;
class CMFCRibbonCategory;
class CMFCRibbonBaseElement;

class CMFCRibbonCommandsListBox : public CListBox {
  DECLARE_DYNAMIC(CMFCRibbonCommandsListBox)
public:
  // pRibbonBar: the ribbon of the commands. bIncludeSeparator: kept for
  // the API (the quick access toolbar here has no separators).
  // bDrawDefaultIcon: draw a box for a command with no picture.
  // bCommandsOnly: leave out the elements that do not send a command.
  CMFCRibbonCommandsListBox(CMFCRibbonBar* pRibbonBar, BOOL bIncludeSeparator = TRUE, BOOL bDrawDefaultIcon = FALSE,
                            BOOL bCommandsOnly = FALSE);
  virtual ~CMFCRibbonCommandsListBox();

  // The element of the selected item, or of item nIndex; NULL if none.
  CMFCRibbonBaseElement* GetSelected() const;
  CMFCRibbonBaseElement* GetCommand(int nIndex) const;
  // The item of the command uiID, or -1.
  int GetCommandIndex(UINT uiID) const;
  // Adds pCmd once (a command that is there already is not added again).
  // bDeep: add its sub items too. Returns TRUE if pCmd is added.
  BOOL AddCommand(CMFCRibbonBaseElement* pCmd, BOOL bSelect = TRUE, BOOL bDeep = TRUE);
  // Fills the list with the commands of a category, of some elements,
  // of some command IDs, or of all the ribbon.
  void FillFromCategory(CMFCRibbonCategory* pCategory);
  void FillFromArray(const CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements, BOOL bDeep,
                     BOOL bIgnoreSeparators);
  void FillFromIDs(const CList<UINT, UINT>& lstCommands, BOOL bDeep);
  void FillAll();
  // The text an element shows in the list.
  static CString AFXAPI GetCommandText(CMFCRibbonBaseElement* pElem);

protected:
  virtual void MeasureItem(LPMEASUREITEMSTRUCT lpMIS);
  virtual void DrawItem(LPDRAWITEMSTRUCT lpDIS);
  virtual int CompareItem(LPCOMPAREITEMSTRUCT) { return 0; }
  // TRUE if the element can be in the list.
  virtual BOOL CanAdd(CMFCRibbonBaseElement* pElem) const;

  CMFCRibbonBar* m_pRibbonBar;
  BOOL m_bIncludeSeparator, m_bDrawDefaultIcon, m_bCommandsOnly;
};

#endif  // __AFXRIBBONCOMMANDSLISTBOX_H__
