// afxcmdusagecount.h - CMFCCmdUsageCount, how often each command ran.
// The personalized menus use it to hide the commands that run rarely.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXCMDUSAGECOUNT_H__
#define __AFXCMDUSAGECOUNT_H__

#include <afxwin.h>
#include <afxtempl.h>

class CMFCCmdUsageCount : public CObject {
public:
  CMFCCmdUsageCount();
  virtual ~CMFCCmdUsageCount();

  virtual void Serialize(CArchive& ar);
  // Counts one run of uiCmd.
  void AddCmd(UINT uiCmd);
  void Reset();
  UINT GetCount(UINT uiCmd) const;
  // TRUE when enough commands ran to tell which are used often.
  BOOL HasEnoughInformation() const;
  // TRUE when uiCmd ran at least the minimum share of all runs.
  BOOL IsFreqeuntlyUsedCmd(UINT uiCmd) const;
  // nStartCount: the runs needed before the counts are used;
  // nMinUsagePercentage: the share, in percent, of a frequent command.
  static BOOL AFXAPI SetOptions(UINT nStartCount, UINT nMinUsagePercentage);

protected:
  CMap<UINT, UINT, UINT, UINT> m_CmdUsage;
  UINT m_nTotalUsage;
  static UINT m_nStartCount, m_nMinUsagePercentage;
};

#endif  // __AFXCMDUSAGECOUNT_H__
