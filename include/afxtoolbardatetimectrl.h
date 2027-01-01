// afxtoolbardatetimectrl.h - CMFCToolBarDateTimeCtrl, a date and time
// picker on a toolbar. A change of the date sends the button's command,
// and the other pickers of the same command follow.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXTOOLBARDATETIMECTRL_H__
#define __AFXTOOLBARDATETIMECTRL_H__

#include <afxtoolbarbutton.h>
#include <afxcmn.h>
#include <afxdisp.h>

class CMFCToolBarDateTimeCtrl;

// The picker of the button: it tells the button of each change.
class CMFCToolBarDateTimeCtrlImpl : public CDateTimeCtrl {
  DECLARE_DYNAMIC(CMFCToolBarDateTimeCtrlImpl)
public:
  CMFCToolBarDateTimeCtrlImpl(CMFCToolBarDateTimeCtrl& button) : m_button(button) {}

protected:
  afx_msg BOOL OnDateTimeChange(NMHDR* pNotifyStruct, LRESULT* pResult);
  DECLARE_MESSAGE_MAP()
  CMFCToolBarDateTimeCtrl& m_button;
};

class CMFCToolBarDateTimeCtrl : public CMFCToolBarButton {
  DECLARE_SERIAL(CMFCToolBarDateTimeCtrl)
public:
  CMFCToolBarDateTimeCtrl();
  CMFCToolBarDateTimeCtrl(UINT uiID, int iImage, DWORD dwStyle = 0, int iWidth = 0);
  virtual ~CMFCToolBarDateTimeCtrl();

  virtual void CopyFrom(const CMFCToolBarButton& src);
  virtual void Serialize(CArchive& ar);
  CDateTimeCtrl* GetDateTimeCtrl() const { return m_pWndDateTime; }

  BOOL SetTime(LPSYSTEMTIME pTimeNew = NULL);
  BOOL SetTime(const COleDateTime& timeNew);
  BOOL SetTime(const CTime* pTimeNew);
  DWORD GetTime(LPSYSTEMTIME pTimeDest) const;
  BOOL GetTime(COleDateTime& timeDest) const;
  DWORD GetTime(CTime& timeDest) const;

  virtual HWND GetHwnd() { return m_pWndDateTime != NULL ? m_pWndDateTime->GetSafeHwnd() : NULL; }
  virtual BOOL IsWindowVisible();
  virtual void EnableWindow(BOOL bEnable = TRUE);
  virtual BOOL CanBeStretched() const { return TRUE; }
  virtual BOOL HaveHotBorder() const { return FALSE; }
  virtual SIZE OnCalculateSize(CDC* pDC, const CSize& sizeDefault, BOOL bHorz);
  virtual void OnDraw(CDC* pDC, const CRect& rect, CMFCToolBarImages* pImages, BOOL bHorz = TRUE,
                      BOOL bCustomizeMode = FALSE, BOOL bHighlight = FALSE, BOOL bDrawBorder = TRUE,
                      BOOL bGrayDisabledButtons = TRUE);
  virtual void OnMove();
  virtual void OnShow(BOOL bShow);
  virtual void OnChangeParentWnd(CWnd* pWndParent);
  virtual BOOL OnClick(CWnd* pWnd, BOOL bDelay = TRUE);
  // DTN_DATETIMECHANGE from the picker: the others follow; sent as the
  // command.
  virtual BOOL NotifyCommand(int iNotifyCode);
  virtual CMFCToolBarDateTimeCtrlImpl* CreateDateTimeCtrl(CWnd* pWndParent, const CRect& rect);

  static CMFCToolBarDateTimeCtrl* AFXAPI GetByCmd(UINT uiCmd);
  static BOOL AFXAPI SetTimeAll(UINT uiCmd, const COleDateTime& timeNew);
  static BOOL AFXAPI SetTimeAll(UINT uiCmd, const CTime* pTimeNew);
  static COleDateTime AFXAPI GetTimeAll(UINT uiCmd);
  static DWORD AFXAPI GetTimeAll(UINT uiCmd, CTime& timeDest);

protected:
  DWORD m_dwStyle;
  int m_iWidth;
  SYSTEMTIME m_time;  // kept while there is no picker
  BOOL m_bTimeValid;
  CMFCToolBarDateTimeCtrlImpl* m_pWndDateTime;
  BOOL m_bInSync;
};

#endif  // __AFXTOOLBARDATETIMECTRL_H__
