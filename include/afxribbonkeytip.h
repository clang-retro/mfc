// afxribbonkeytip.h - CMFCRibbonKeyTip, the small label with the keys of
// a ribbon element. The ribbon shows the labels when the user presses
// Alt or F10; the keys then choose a tab and a command.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONKEYTIP_H__
#define __AFXRIBBONKEYTIP_H__

#include <afxwin.h>

class CMFCRibbonBaseElement;

class CMFCRibbonKeyTip : public CWnd {
public:
  // pElement: the element that the keys choose.
  // bIsMenu: TRUE for the keys that open the element's menu.
  CMFCRibbonKeyTip(CMFCRibbonBaseElement* pElement, BOOL bIsMenu = FALSE);
  virtual ~CMFCRibbonKeyTip();

  CMFCRibbonBaseElement* GetElement() const { return m_pElement; }
  BOOL IsMenuKey() const { return m_bIsMenu; }
  // The keys: the element's own, or the ones the ribbon gave it.
  const CString& GetKeys() const { return m_strKeys; }
  void SetKeys(LPCTSTR lpszKeys) { m_strKeys = lpszKeys; }

  // Shows the label by its element (again where it is now with bRepos).
  BOOL Show(BOOL bRepos = FALSE);
  void Hide();

protected:
  // Where the label goes, in screen coordinates, for a label of size.
  virtual CRect CalcRect(CSize size) const;
  afx_msg void OnPaint();
  afx_msg int OnMouseActivate(CWnd*, UINT, UINT) { return MA_NOACTIVATE; }
  virtual void PostNcDestroy() {}
  DECLARE_MESSAGE_MAP()

  CMFCRibbonBaseElement* m_pElement;
  BOOL m_bIsMenu;
  CString m_strKeys;
};

#endif  // __AFXRIBBONKEYTIP_H__
