// afxribbonundobutton.h - CMFCRibbonUndoButton, an Undo or Redo button
// that drops down the actions done so far: picking the nth undoes that
// many, and GetActionNumber says how many (-1 for a click on the button).
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONUNDOBUTTON_H__
#define __AFXRIBBONUNDOBUTTON_H__

#include <afxribbonbutton.h>

class CMFCRibbonUndoButton : public CMFCRibbonButton {
  DECLARE_DYNCREATE(CMFCRibbonUndoButton)
public:
  CMFCRibbonUndoButton();
  CMFCRibbonUndoButton(UINT nID, LPCTSTR lpszText, int nSmallImageIndex = -1, int nLargeImageIndex = -1);
  CMFCRibbonUndoButton(UINT nID, LPCTSTR lpszText, HICON hIcon);
  virtual ~CMFCRibbonUndoButton();

  void AddUndoAction(LPCTSTR lpszLabel);
  void CleanUpUndoList();
  int GetActionNumber() const { return m_nActionNumber; }
  int GetActionCount() const { return (int)m_arActions.GetSize(); }
  virtual BOOL HasMenu() const { return TRUE; }
  virtual void OnShowPopupMenu();
  virtual void OnClick(CPoint point);
  virtual void CopyFrom(const CMFCRibbonBaseElement& src);

protected:
  CStringArray m_arActions;
  int m_nActionNumber;
};

#endif  // __AFXRIBBONUNDOBUTTON_H__
