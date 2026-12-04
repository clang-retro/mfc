// afxadv.h - advanced classes: CSharedFile (a memory file in global
// memory, for the clipboard and OLE), and CRecentFileList and CDockState
// (declared in afxwin.h and afxext.h).
//
// Part of clang-retro MFC, an independent implementation of the MFC API
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// written from its public documentation. CJumpList, the Windows 7 jump
// list, is here too.
#ifndef __AFXADV_H__
#define __AFXADV_H__

#ifndef __AFXWIN_H__
#include <afxwin.h>
#endif

class CSharedFile : public CMemFile {
  DECLARE_DYNAMIC(CSharedFile)
public:
  CSharedFile(UINT nAllocFlags = GMEM_DDESHARE | GMEM_MOVEABLE, UINT nGrowBytes = 4096);
  virtual ~CSharedFile();

  // Hands over the memory (unlocked); the file is then empty.
  HGLOBAL Detach();
  // Works on existing global memory, which stays the caller's.
  void SetHandle(HGLOBAL hGlobalMemory, BOOL bAllowGrow = TRUE);

protected:
  virtual BYTE* Alloc(SIZE_T nBytes);
  virtual BYTE* Realloc(BYTE* lpMem, SIZE_T nBytes);
  virtual void Free(BYTE* lpMem);
  virtual void GrowFile(SIZE_T dwNewLen);

  UINT m_nAllocFlags;
  HGLOBAL m_hGlobalMemory;
  BOOL m_bAllowGrow;
};

#ifndef _AFX_WIN16
// ---------------------------------------------------------------------
// CJumpList (MFC 10): the Windows 7 jump list of the application's
// taskbar button: tasks, the shell's Recent and Frequent categories, and
// categories of the program's own. The items gather in the object and go
// to the shell together, in CommitList (or when the object goes, with
// bAutoCommit). Before Windows 7, and without a taskbar, the calls give
// FALSE.
#include <shlobj.h>
struct IShellItem;
struct IObjectArray;
struct IObjectCollection;
struct ICustomDestinationList;
#if !defined(__ICustomDestinationList_INTERFACE_DEFINED__)
typedef enum KNOWNDESTCATEGORY { KDC_FREQUENT = 1, KDC_RECENT = 2 } KNOWNDESTCATEGORY;
#endif

class CJumpList {
public:
  CJumpList(BOOL bAutoCommit = TRUE);
  ~CJumpList();

  // Starts the list (ICustomDestinationList::BeginList), which gives the
  // number of slots and the items the user has removed. CommitList and
  // GetMaxSlots call it when it was not called.
  BOOL InitializeList();
  // The list's application ID; by default the application's (SetAppID).
  void SetAppID(LPCTSTR strAppID);
  UINT GetMaxSlots() const { return m_nMaxSlots; }

  BOOL AddKnownCategory(KNOWNDESTCATEGORY category);
  BOOL AddDestination(LPCTSTR strCategoryName, LPCTSTR strDestinationPath);
  BOOL AddDestination(LPCTSTR strCategoryName, IShellItem* pShellItem);
  BOOL AddDestination(LPCTSTR strCategoryName, IShellLink* pShellLink);
  BOOL AddTask(LPCTSTR strTargetExecutablePath, LPCTSTR strCommandLineArgs, LPCTSTR strTitle,
               LPCTSTR strIconLocation, int iIconIndex);
  BOOL AddTask(IShellLink* pShellLink);
  BOOL AddTasks(IObjectArray* pObjectCollection);
  BOOL AddTaskSeparator();

  // Forgets what was added, before it was committed.
  void ClearAll();
  void ClearAllDestinations();
  // Gives the shell the list; the object can then make another.
  BOOL CommitList();
  // Ends the list without changing the shell's.
  void AbortList();
  // The items the user removed from the jump list (from BeginList),
  // which the list leaves out; the object keeps the reference.
  IObjectArray* GetRemovedItems() { return m_pRemovedItems; }
  ICustomDestinationList* GetDestinationList() { return m_pDestList; }

protected:
  BOOL _EnsureList();
  IObjectCollection* _CategoryCollection(LPCTSTR strCategoryName);
  BOOL _IsRemoved(IUnknown* pItem);
  void _Release();

  ICustomDestinationList* m_pDestList;
  IObjectArray* m_pRemovedItems;
  IObjectCollection* m_pTasks;
  CStringArray m_arrCategoryNames;
  CPtrArray m_arrCategories;  // IObjectCollection* for each name
  UINT m_nMaxSlots;
  BOOL m_bAutoCommit;
  BOOL m_bInitialized;
  CDWordArray m_arrKnownCategories;  // KNOWNDESTCATEGORY, in the order added
  CString m_strAppID;
};
#endif  // !_AFX_WIN16

#endif  // __AFXADV_H__
