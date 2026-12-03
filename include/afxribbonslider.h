// afxribbonslider.h - CMFCRibbonSlider, a slider on a ribbon panel or
// status bar, with zoom buttons at its ends if asked for; moving it runs
// its command.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONSLIDER_H__
#define __AFXRIBBONSLIDER_H__

#include <afxbaseribbonelement.h>

class CMFCRibbonSlider : public CMFCRibbonBaseElement {
  DECLARE_DYNCREATE(CMFCRibbonSlider)
public:
  CMFCRibbonSlider();
  CMFCRibbonSlider(UINT nID, int nWidth = 100);
  virtual ~CMFCRibbonSlider();

  void SetRange(int nMin, int nMax);
  int GetRangeMin() const { return m_nMin; }
  int GetRangeMax() const { return m_nMax; }
  void SetPos(int nPos, BOOL bRedraw = TRUE);
  int GetPos() const { return m_nPos; }
  void SetZoomIncrement(int nZoomIncrement) { m_nZoomIncrement = nZoomIncrement; }
  int GetZoomIncrement() const { return m_nZoomIncrement; }
  void SetZoomButtons(BOOL bSet = TRUE) { m_bZoomButtons = bSet; }
  BOOL HasZoomButtons() const { return m_bZoomButtons; }
  int GetWidth() const { return m_nWidth; }

  virtual CSize GetRegularSize(CDC* pDC);
  virtual void OnDraw(CDC* pDC);
  virtual void OnLButtonDown(CPoint point);
  virtual void OnLButtonUp(CPoint point);
  virtual void OnMouseMove(CPoint point);
  virtual void CopyFrom(const CMFCRibbonBaseElement& src);
  virtual BOOL CanBeAddedToQuickAccessToolBar() const { return FALSE; }

  CRect _ChannelRect() const;
  CRect _ThumbRect() const;
  CRect _ZoomRect(BOOL bPlus) const;

protected:
  int _PosFromPoint(int x) const;
  int m_nMin, m_nMax, m_nPos, m_nWidth, m_nZoomIncrement;
  BOOL m_bZoomButtons, m_bDragging;
};

#endif  // __AFXRIBBONSLIDER_H__
