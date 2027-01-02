// afxshowallbutton.h - CMFCShowAllButton, the last item of a personalized
// menu: two arrows that show the rarely used commands that the menu hid.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXSHOWALLBUTTON_H__
#define __AFXSHOWALLBUTTON_H__

#include <afxtoolbarmenubutton.h>

class CMFCShowAllButton : public CMFCToolBarMenuButton {
  DECLARE_DYNCREATE(CMFCShowAllButton)
public:
  CMFCShowAllButton();
  virtual ~CMFCShowAllButton();

  virtual SIZE OnCalculateSize(CDC* pDC, const CSize& sizeDefault, BOOL bHorz);
  virtual void OnDraw(CDC* pDC, const CRect& rect, CMFCToolBarImages* pImages, BOOL bHorz = TRUE,
                      BOOL bCustomizeMode = FALSE, BOOL bHighlight = FALSE, BOOL bDrawBorder = TRUE,
                      BOOL bGrayDisabledButtons = TRUE);
  // Shows the hidden commands of the menu that holds the button.
  virtual BOOL OnClick(CWnd* pWnd, BOOL bDelay = TRUE);
  virtual BOOL OpenPopupMenu(CWnd* pWnd = NULL);
  virtual BOOL HasDropDown() const { return FALSE; }
  virtual BOOL IsEditable() const { return FALSE; }
};

#endif  // __AFXSHOWALLBUTTON_H__
