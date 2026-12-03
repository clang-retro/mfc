// afxribbonedit.h - CMFCRibbonEdit, an edit box on a ribbon panel with a
// label (and image) before it and spin buttons if asked for. The box is
// a real edit control; Enter, or a spin, runs the element's command.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONEDIT_H__
#define __AFXRIBBONEDIT_H__

#include <afxribbonbutton.h>

class CMFCRibbonEdit;

// The edit control a CMFCRibbonEdit shows.
class CMFCRibbonRichEditCtrl : public CEdit {
public:
  CMFCRibbonRichEditCtrl(CMFCRibbonEdit& edit) : m_edit(edit) {}
  CMFCRibbonEdit& GetOwnerRibbonEdit() const { return m_edit; }
  virtual BOOL PreTranslateMessage(MSG* pMsg);

protected:
  afx_msg BOOL OnChange();
  afx_msg void OnKillFocus(CWnd* pNewWnd);
  DECLARE_MESSAGE_MAP()
  CMFCRibbonEdit& m_edit;
};

class CMFCRibbonEdit : public CMFCRibbonButton {
  DECLARE_DYNCREATE(CMFCRibbonEdit)
  friend class CMFCRibbonRichEditCtrl;

public:
  CMFCRibbonEdit();
  CMFCRibbonEdit(UINT nID, int nWidth, LPCTSTR lpszLabel = NULL, int nImage = -1);
  virtual ~CMFCRibbonEdit();

  CString GetEditText() const { return m_strEdit; }
  void SetEditText(CString strText);
  void EnableSpinButtons(int nMin, int nMax);
  BOOL HasSpinButtons() const { return m_bHasSpinButtons; }
  int GetRangeMin() const { return m_nMin; }
  int GetRangeMax() const { return m_nMax; }
  int GetWidth(BOOL bInFloatyMode = FALSE) const { return bInFloatyMode ? m_nWidthFloaty : m_nWidth; }
  void SetWidth(int nWidth, BOOL bInFloatyMode = FALSE);
  void SetTextAlign(int nAlign);
  int GetTextAlign() const { return m_nAlign; }
  CEdit* GetEditCtrl() const { return m_pWndEdit; }

  virtual CMFCRibbonRichEditCtrl* CreateEdit(CWnd* pWndParent, DWORD dwEditStyle);
  virtual void OnEnable(BOOL bEnable);
  virtual BOOL HasMenu() const { return FALSE; }
  virtual BOOL IsAlwaysLargeImage() const { return FALSE; }
  virtual CSize GetRegularSize(CDC* pDC);
  virtual CSize GetCompactSize(CDC* pDC);
  virtual CSize GetIntermediateSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual void SetRect(const CRect& rect);
  virtual void OnDraw(CDC* pDC);
  virtual void OnShow(BOOL bShow);
  virtual void OnLButtonDown(CPoint point);
  virtual void OnLButtonUp(CPoint point);
  virtual void OnUpdateCmdUI(CMFCRibbonCmdUI* pCmdUI, CFrameWnd* pTarget, BOOL bDisableIfNoHndler);
  virtual void CopyFrom(const CMFCRibbonBaseElement& src);
  virtual void _SetHost(CWnd* pHost);
  // The text changed in the box; the box lost the focus.
  virtual void OnEditChange() {}
  virtual void OnKillFocusEdit() {}

  // The parts of the laid out rectangle.
  CRect _BoxRect() const;
  CRect _SpinRect(BOOL bUp) const;

protected:
  virtual BOOL _CreateControl();
  virtual void _DestroyControl();
  virtual void _MoveControl();
  int _LabelWidth(CDC* pDC);

  CString m_strEdit;
  int m_nWidth, m_nWidthFloaty, m_nAlign, m_nMin, m_nMax, m_nLabelWidth;
  BOOL m_bHasSpinButtons, m_bShown;
  CMFCRibbonRichEditCtrl* m_pWndEdit;
};

#endif  // __AFXRIBBONEDIT_H__
