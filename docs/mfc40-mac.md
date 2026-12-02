# Comparison with MFC 4.0 for the Macintosh

We compared clang-retro MFC with MFC 4.0 of the Visual C++ 4.0
Cross-Development Edition for the Macintosh (versions 4.0 and 4.0b).
That edition builds Win32 MFC programs for 68k and PowerPC Macs. It
includes MFC for the Mac (static libraries for 68k and PowerPC, and
shared libraries for PowerPC: core, OLE and database).

We used only the public names of the functions in the libraries (the
decorated names that a linker sees). We did not copy code, headers or
data from the product. The repository does not contain files from it,
and the build and the tests do not use it.

## Procedure

1. We listed the public symbols of the libraries and changed them to
   C++ names (`llvm-undname`).
2. We listed the members of the classes in our headers from the clang
   AST of a file that includes all the MFC headers.
3. We compared the two lists by class and member name, also through the
   base classes. We did not compare the parameter types.
4. We built the library for 68k and PowerPC and ran the tests in the
   simulators of clang-retro/mac-sdk.

## Result

The comparison examined 2,452 public and protected members. Our headers
have most of them. The differences are in these groups:

| Group | Examples | Action |
| --- | --- | --- |
| Documented functions that we did not have | `CToolTipCtrl::GetText`, `CToolTipCtrl::HitTest`, `CToolBarCtrl::SaveState`, `CToolBarCtrl::RestoreState`, `CMenu::FromHandlePermanent` | Added |
| Names that a Win32 macro changed in MFC 4.0 | `CTime::GetTickCount` (the macro `GetCurrentTime`), `COleDataSource::WlmOleDoDragDrop` (the macro `DoDragDrop`) | None. Programs use the documented names, which we have. |
| Implementation members of MFC 4.0 | `CRecordset::BindFieldsToColumns`, `CWnd::SubclassCtl3d`, the `CCheckListBox::OnLB...` handlers, the `AfxThunk...` functions of the shared libraries | None. They are not documented. |
| Mac-only members | `CWnd::OnMacintosh` (`WM_MACINTOSH`), `CWnd::OnGrayCtlColor`, `AfxCheckMonochrome`, `CDocument::RecordDataFileOwner`, `CWinApp::CreateInitialDocument`, and the Apple event handlers | Not added. Refer to [Open items](#open-items). |

## Behavior

The tests found one difference in behavior. `CArchive` wrote numbers in
the byte order of the Mac (big-endian). MFC for the Mac writes them in
little-endian byte order, as on Windows, so a document goes between a
Mac and a PC. Now our `CArchive` does the same. Refer to
[macos-classic.md](macos-classic.md#files).

These tests pass on PowerPC. `core` and `oletest` also pass on 68k (a
68000 and a 68020):

| Test | What it tests |
| --- | --- |
| `core` | The core classes, also the byte order of archives |
| `oletest` | An OLE container with objects in the same program, flat and compound files |
| `disptest` | Automation |
| `dbtest` | The ODBC classes over a test driver |
| `memtest` | The memory diagnostics |

## Open items

- COM between programs. MFC 4.0 for the Mac starts an OLE server in a
  different program. Our port does COM in one program only, so
  `srvtest` fails.
- An ODBC driver manager for the classic Mac OS. The ODBC classes
  operate over a driver in the program, but there is no driver manager
  that we can supply. `odbctest` stops early.
- The Mac-only members in the table above. Our port gives Apple events
  (Open Documents, Quit) to the program as Windows messages and the
  command line. A program from MFC 4.0 for the Mac that overrides
  `OnMacintosh` or uses `WM_MACINTOSH` does not compile yet.
