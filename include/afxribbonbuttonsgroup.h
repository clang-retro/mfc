// afxribbonbuttonsgroup.h - CMFCRibbonButtonsGroup, small ribbon buttons
// side by side in one row, drawn as one group; with images of its own,
// as a toolbar resource gives them.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONBUTTONSGROUP_H__
#define __AFXRIBBONBUTTONSGROUP_H__

#include <afxribbonbutton.h>

class CMFCRibbonButtonsGroup : public CMFCRibbonBaseElement {
  DECLARE_DYNCREATE(CMFCRibbonButtonsGroup)
public:
  CMFCRibbonButtonsGroup();
  CMFCRibbonButtonsGroup(CMFCRibbonBaseElement* pButton);
  virtual ~CMFCRibbonButtonsGroup();

  void AddButton(CMFCRibbonBaseElement* pButton);
  void AddButtons(const CList<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& lstButtons);
  void RemoveAll();
  int GetCount() const { return (int)m_arButtons.GetSize(); }
  CMFCRibbonBaseElement* GetButton(int i) const {
    return i >= 0 && i < m_arButtons.GetSize() ? m_arButtons[i] : NULL;
  }
  void SetImages(CMFCToolBarImages* pImages, CMFCToolBarImages* pHotImages, CMFCToolBarImages* pDisabledImages);
  BOOL HasImages() const { return m_pImages != NULL; }
  CMFCToolBarImages* GetGroupImages() const { return m_pImages; }

  virtual CSize GetRegularSize(CDC* pDC);
  virtual CSize GetCompactSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual void SetRect(const CRect& rect);
  virtual void OnDraw(CDC* pDC);
  virtual CMFCRibbonBaseElement* HitTest(CPoint point);
  virtual CMFCRibbonBaseElement* FindByID(UINT uiCmdID);
  virtual CMFCRibbonBaseElement* FindByData(DWORD_PTR dwData);
  virtual void GetElementsByID(UINT uiCmdID, CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements);
  virtual void GetElements(CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements);
  virtual void OnUpdateCmdUI(CMFCRibbonCmdUI* pCmdUI, CFrameWnd* pTarget, BOOL bDisableIfNoHndler);
  virtual void SetParentCategory(CMFCRibbonCategory* pParent);
  virtual void SetParentRibbonBar(CMFCRibbonBar* pRibbonBar);
  virtual void _SetHost(CWnd* pHost);
  virtual void OnShow(BOOL bShow);
  virtual BOOL CanBeAddedToQuickAccessToolBar() const { return FALSE; }
  virtual BOOL IsTabStop() const { return FALSE; }

protected:
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> m_arButtons;
  CMFCToolBarImages* m_pImages;
  CMFCToolBarImages* m_pHotImages;
  CMFCToolBarImages* m_pDisabledImages;
  BOOL m_bOwnImages;
  friend class CMFCRibbonPanel;
};

#endif  // __AFXRIBBONBUTTONSGROUP_H__
