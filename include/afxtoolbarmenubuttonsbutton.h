// afxtoolbarmenubuttonsbutton.h - CMFCToolBarMenuButtonsButton, one of
// the minimize, restore and close buttons of a maximized MDI child at the
// right of the menu bar. Its command is the system command it sends.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXTOOLBARMENUBUTTONSBUTTON_H__
#define __AFXTOOLBARMENUBUTTONSBUTTON_H__

#include <afxtoolbarbutton.h>

class CMFCToolBarMenuButtonsButton : public CMFCToolBarButton {
  DECLARE_SERIAL(CMFCToolBarMenuButtonsButton)
public:
  CMFCToolBarMenuButtonsButton();
  // uiCmdId: SC_MINIMIZE, SC_RESTORE or SC_CLOSE.
  explicit CMFCToolBarMenuButtonsButton(UINT uiCmdId);
  virtual ~CMFCToolBarMenuButtonsButton();

  virtual void CopyFrom(const CMFCToolBarButton& src);
  virtual SIZE OnCalculateSize(CDC* pDC, const CSize& sizeDefault, BOOL bHorz);
  virtual void OnDraw(CDC* pDC, const CRect& rect, CMFCToolBarImages* pImages, BOOL bHorz = TRUE,
                      BOOL bCustomizeMode = FALSE, BOOL bHighlight = FALSE, BOOL bDrawBorder = TRUE,
                      BOOL bGrayDisabledButtons = TRUE);
  virtual BOOL IsEditable() const { return FALSE; }
  virtual BOOL HaveHotBorder() const { return FALSE; }
  virtual BOOL CanBeStored() const { return FALSE; }

  // The MDI child that gets the command.
  HWND m_hWndChild;
};

#endif  // __AFXTOOLBARMENUBUTTONSBUTTON_H__
