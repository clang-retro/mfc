// afxribbonmainpanel.h - CMFCRibbonMainPanel, what the application
// button drops down: its commands (with the menus under them), the
// recent files, and the buttons along the bottom such as Exit.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONMAINPANEL_H__
#define __AFXRIBBONMAINPANEL_H__

#include <afxribbonpanel.h>

class CMFCRibbonMainPanel : public CMFCRibbonPanel {
  DECLARE_DYNCREATE(CMFCRibbonMainPanel)
public:
  CMFCRibbonMainPanel();
  virtual ~CMFCRibbonMainPanel();

  virtual void Add(CMFCRibbonBaseElement* pElem);
  void AddToBottom(CMFCRibbonMainPanelButton* pElem);
  void AddRecentFilesList(LPCTSTR lpszLabel, int nWidth = 300, BOOL bShowPins = FALSE);
  void AddToRight(CMFCRibbonBaseElement* pElem, int nWidth = 300);
  virtual BOOL IsMainPanel() const { return TRUE; }
  CRect GetCommandsFrame() const { return m_rect; }
  int GetBottomCount() const { return (int)m_arBottom.GetSize(); }
  CMFCRibbonBaseElement* GetBottomElement(int nIndex) const {
    return nIndex >= 0 && nIndex < m_arBottom.GetSize() ? m_arBottom[nIndex] : NULL;
  }
  BOOL HasRecentFilesList() const { return m_bRecentFiles; }
  LPCTSTR GetRecentFilesLabel() const { return m_strRecentFiles; }

  // The menu the application button shows: the commands, the recent
  // files and the bottom buttons, built afresh each time.
  HMENU _BuildMenu() const;

  friend class _AfxRibbonXml;  // the ribbon XML (LoadFromResource, SaveToXMLBuffer)
protected:
  int m_nRecentFilesWidth = 300;
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> m_arBottom;
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> m_arRight;
  BOOL m_bRecentFiles;
  CString m_strRecentFiles;
};

#endif  // __AFXRIBBONMAINPANEL_H__
