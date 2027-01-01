// afxusertoolsmanager.h - CUserToolsManager, the list of the user's
// tools. The frame puts the tools in the menu in place of a dummy item
// and runs a tool when the user picks it. CWinAppEx::EnableUserTools
// makes the manager.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXUSERTOOLSMANAGER_H__
#define __AFXUSERTOOLSMANAGER_H__

#include <afxusertool.h>

class CUserToolsManager : public CObject {
public:
  CUserToolsManager();
  // uiCmdToolsDummy: the menu item that the tools replace.
  // uiCmdFirst, uiCmdLast: the command IDs of the tools.
  // pToolRTC: the class of the tools, CUserTool or a class derived from it.
  // uArgMenuID, uInitDirMenuID: menus of argument and folder macros.
  CUserToolsManager(const UINT uiCmdToolsDummy, const UINT uiCmdFirst, const UINT uiCmdLast,
                    CRuntimeClass* pToolRTC = RUNTIME_CLASS(CUserTool), UINT uArgMenuID = 0,
                    UINT uInitDirMenuID = 0);
  virtual ~CUserToolsManager();

  // ----- The settings. lpszProfileName is the registry path of the
  // application's settings (CWinAppEx::GetRegSectionPath when NULL).
  BOOL LoadState(LPCTSTR lpszProfileName = NULL);
  BOOL SaveState(LPCTSTR lpszProfileName = NULL);
  // Keeps the tools (their number, then each tool).
  virtual void Serialize(CArchive& ar);

  // ----- The tools.
  // A new tool with the first free command ID, or NULL when there is none.
  CUserTool* CreateNewTool();
  BOOL RemoveTool(CUserTool* pTool);
  BOOL MoveToolUp(CUserTool* pTool);
  BOOL MoveToolDown(CUserTool* pTool);
  BOOL IsUserToolCmd(UINT uiCmdId) const { return uiCmdId >= m_uiCmdFirst && uiCmdId <= m_uiCmdLast; }
  UINT GetToolsEntryCmd() const { return m_uiCmdToolsDummy; }
  // Runs the tool of uiCmdId.
  BOOL InvokeTool(UINT uiCmdId);
  CUserTool* FindTool(UINT uiCmdId) const;
  const CObList& GetUserTools() const { return m_lstUserTools; }
  int GetMaxTools() const { return (int)(m_uiCmdLast - m_uiCmdFirst + 1); }

  void SetFilter(const CString& strFilter) { m_strFilter = strFilter; }
  const CString& GetFilter() const { return m_strFilter; }
  void SetDefExt(const CString& strDefExt) { m_strDefExt = strDefExt; }
  const CString& GetDefExt() const { return m_strDefExt; }
  UINT GetArgumentsMenuID() const { return m_uiArgumentsMenuID; }
  UINT GetInitialDirMenuID() const { return m_uiInitialDirMenuID; }

protected:
  void RemoveAll();

  CObList m_lstUserTools;
  const UINT m_uiCmdToolsDummy, m_uiCmdFirst, m_uiCmdLast;
  CRuntimeClass* m_pToolRTC;
  CString m_strFilter, m_strDefExt;
  const UINT m_uiArgumentsMenuID, m_uiInitialDirMenuID;
};

extern CUserToolsManager* afxUserToolsManager;

#endif  // __AFXUSERTOOLSMANAGER_H__
