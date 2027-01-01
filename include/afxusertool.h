// afxusertool.h - CUserTool, an external program that the user adds to
// the Tools menu: its label, command line, arguments and folder.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXUSERTOOL_H__
#define __AFXUSERTOOL_H__

#include <afxwin.h>

class CUserTool : public CObject {
  DECLARE_SERIAL(CUserTool)
  friend class CUserToolsManager;

public:
  CUserTool();
  virtual ~CUserTool();

  // Keeps the label, command, arguments and initial folder.
  virtual void Serialize(CArchive& ar);
  // Starts the program with its arguments in its initial folder.
  virtual BOOL Invoke();
  // Draws the program's icon in rectImage.
  virtual void DrawToolIcon(CDC* pDC, const CRect& rectImage);
  // Copies the program's icon to the clipboard as a bitmap.
  virtual BOOL CopyIconToClipboard();

  // The program's path. Setting it loads the program's icon again.
  void SetCommand(LPCTSTR lpszCmd);
  const CString& GetCommand() const { return m_strCommand; }
  // The command ID of the tool's menu item.
  UINT GetCommandId() const { return m_uiCmdId; }

  CString m_strLabel;
  CString m_strArguments;
  CString m_strInitialDirectory;

protected:
  // The icon of the program, or the default icon.
  virtual HICON SetToolIcon();
  virtual HICON LoadDefaultIcon();
  virtual void DeleteIcon();

  UINT m_uiCmdId;
  CString m_strCommand;
  HICON m_hIcon;
};

#endif  // __AFXUSERTOOL_H__
