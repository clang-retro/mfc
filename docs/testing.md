# Testing

`make check` (with the same variables as the build) builds the programs
in `tests/` in ANSI and Unicode and runs them under Wine, starting Xvfb
when there is no display. For a Linux or macOS target it builds `core`,
`memtest`, `wintest`, `disptest`, `isapitest`, `dlgtest`, `sditest`,
`mditest`, `cmntest`, `splittest`, `docktest`, `dbtest`, `rvtest`,
`socktest`, `occtest`, `dlltest`, `inettest`, `oletest`, `iptest`,
`docobtest`, `linktest`, `bindtest`, `richtest`, `richsrvtest`,
`autotest`, `srvtest`, `atlwintest`, `atltest`, `conntest`, `ctltest`,
`wltest`, `dragtest`, `daotest`, `dvtest`, `htmltest`, `atlctltest`,
`atlutiltest`, `cdlgtest`, `vistatest`, `fptest`, `fpctrltest`, `fpframetest`,
`fpribbontest`, `fpribbonxmltest`, `fpwidgettest`, `fppanetest`, `fpdialogtest`, `win7test`, `handlertest`, `rmtest`, `iotest`, `dpitest`, `imetest`, `audiotest`,
`wtltest`, `sstest` and `hlptest` against
the portable layer, and `exttest`, `core`, `sditest`,
`dlgtest` and `dlltest` again with the shared libraries
(`SHARED_TESTS`), and runs them directly; `NATIVE_TESTS` names others to
try.

For the web (`TARGET=wasm32-unknown-emscripten`), `make check` runs the
tests in Node.js and the showcase sample in headless Chromium. Refer to
[The web](web.md#tests).

For a macOS target on a host that is not macOS, `make check` builds
and links the tests but does not run them. The host cannot run macOS
programs. Set `MFC_TEST_BUILD_ONLY=1` to get this on every host, or
`MFC_TEST_BUILD_ONLY=0` to run the programs. The CI builds the tests
in this mode on Linux, for x86_64 and arm64, against the clean-room
`macos11` sysroot of the nightly toolchain:

    make TARGET=arm64-apple-macos11 SYSROOT=$CLANG_RETRO/macos11/MacOSX.sdk \
      BIN=/usr/lib/llvm-18/bin STDLIB= AR=llvm-ar-18 DLL_LDFLAGS=-fuse-ld=lld
    make check TARGET=arm64-apple-macos11 SYSROOT=$CLANG_RETRO/macos11/MacOSX.sdk \
      BIN=/usr/lib/llvm-18/bin STDLIB= AR=llvm-ar-18 DLL_LDFLAGS=-fuse-ld=lld \
      LDFLAGS=-fuse-ld=lld

## More than one test at a time

Set `MFC_TEST_JOBS` to the number of tests that `make check` builds and
runs at the same time. It applies to the native targets (Linux, macOS).

    make check TARGET=x86_64-linux-gnu STDLIB= AR=ar MFC_TEST_JOBS=4

Set `MFC_TEST_TIMEOUT` to the time limit of one test, in seconds. The
default is 120.

## PowerPC Linux

PowerPC is a big-endian processor. The CI builds the library for 32-bit
PowerPC Linux and runs all the tests with QEMU on an x86-64 computer.
Thus it finds errors in the byte order.

1. Install the cross compiler's libraries and the emulator:

        sudo apt-get install g++-powerpc-linux-gnu qemu-user qemu-user-binfmt

2. Build the static libraries:

        make static TARGET=powerpc-linux-gnu STDLIB= AR=ar CXXFLAGS=-O1

3. Run the tests. `PPC` is the directory of the PowerPC C library:

        PPC=/usr/powerpc-linux-gnu/lib
        TARGET=powerpc-linux-gnu STDLIB= SHARED_TESTS= \
          MFC_TEST_JOBS=4 MFC_TEST_TIMEOUT=600 MFC_TEST_NO_TLS=1 \
          LDFLAGS="-latomic -Wl,--dynamic-linker=$PPC/ld.so.1 -Wl,-rpath,$PPC" \
          sh tests/run-tests.sh

`MFC_TEST_NO_TLS=1` skips the HTTPS part of `inettest`, because Ubuntu
has no OpenSSL library for PowerPC. Do not set `QEMU_LD_PREFIX`: with it,
a program sees the directory of the PowerPC libraries as `/`.

Refer to [Byte order](byte-order.md) for the rules that the tests check.

## The tests

* `core`: CString, collections, CFile, CArchive and serialization,
  CTime, exceptions and run-time classes, on the console; and threads
  made suspended, held while they run (by themselves too), and
  terminated before they start, while they run and while they are held.
* `memtest`: the memory diagnostics in a debug build: DEBUG_NEW and
  object blocks, CMemoryState (Checkpoint, Difference, DumpStatistics,
  DumpAllObjectsSince) caught through afxDump, guard bytes and
  AfxCheckMemory, AfxIsMemoryBlock, AfxDoForAllObjects, tracking turned
  off, the allocation hook and delayed frees, on the console.
* `wintest`: windows and drawing below the MFC classes: window classes
  and windows, the window tree and coordinates, sending and posting,
  the message loop, timers, messages between threads, hooks, ANSI and
  Unicode window procedures, focus, painting and scrolling, memory DCs,
  monochrome bitmaps, DIB sections, raster operations, regions,
  clipping, SaveDC and mapping modes, lines, shapes, fill modes, flood
  fills, paths, text metrics and extents, TextOut and DrawText; glyph
  bitmaps, cubic outlines and a turned glyph from GetGlyphOutline; icons
  whose images are PNG files, from bits and from an icon file; the
  common controls through their messages (status bar, progress,
  trackbar, up-down, header, tabs, hotkey, list and tree views, IP
  address, ComboBoxEx, month calendar, date and time picker, an
  animation from an AVI file) and property sheets; printer
  DCs, a job printed to a file, and the Print and Page Setup dialogs
  driven through their hooks; a window shaped by SetWindowRgn (hit
  testing and clipping) and files dropped on a window (WM_DROPFILES,
  DragQueryFile and DragQueryPoint); a CWnd with a message map; and,
  on Linux and macOS, the monitors (three of them, from
  `WINPORT_MONITORS`, the headless backend's), layered windows, PrintWindow, scroll
  bar and cursor information, flat scroll bars, GradientFill, shadowed
  text, glyph indices and fractional widths, a metafile's description,
  themes (absent), the classic look (the checker of a scroll bar's
  trough, a list box's scroll bar shown again, a trackbar's pointed
  thumb) and the OpenGL pixel formats, DECIMAL conversions and comparison,
  the shell namespace (ID lists, shell folders and their items) with
  SHBrowseForFolder driven through its callback, and shortcuts (every
  IShellLink field through a .lnk file and a stream, the file's header
  and LinkInfo, a target moved with its shortcut found again), on the
  console.
* `disptest`: the automation helpers in `afxdisp.h` (COleDateTime and
  its span, COleCurrency, COleVariant, COleSafeArray) and a
  COleDispatchDriver calling an IDispatch written in the test, on the
  console.
* `autotest`: automation servers: a dispatch map's methods and
  properties called through IDispatch and COleDispatchDriver (argument
  conversion, by-reference arguments, errors, exceptions, the default
  member, derived classes), interface maps, aggregation, a
  COleObjectFactory in the same process and its registry entries, and
  the program started again by COM as a local server (with type
  information from it, natively), on the console.
* `conntest`: connection points and type libraries, on the console: a
  connection map through IConnectionPointContainer and
  IConnectionPoint (enumeration, limits, cookies), AfxConnectionAdvise
  with and without a reference, events fired to dispatch sinks, and the
  type information of IMPLEMENT_OLETYPELIB from a type library the test
  writes and registers.
* `socktest`: `afxsock.h` over the loopback interface: CAsyncSocket
  events, blocking CSocket calls against a server thread, CArchive
  through a CSocketFile, datagrams, errors and cancelling a blocking
  call, and IPv6 datagrams and connections over `::1` with the Ex
  functions (the IPv6 checks run only where the system has IPv6).
* `inettest`: `afxinet.h` against an HTTP server and an FTP server the
  test runs itself: AfxParseURL, OpenURL for http, ftp and file URLs,
  GET, POST and PUT requests (SendRequest, SendRequestEx and
  EndRequest, buffered writes), request headers, status codes and
  QueryInfo, ReadString, cookies, the status callback,
  CInternetException, and FTP directories, files, listings
  (CFtpFileFind), PutFile, GetFile, Rename and Remove, in passive and
  active mode. On Linux and macOS (Windows' WinINet has had no gopher
  since IE 7, and Wine's is a stub) a gopher server too: locators,
  menus, submenus and searches (CGopherFileFind), text, binary and
  gopher+ files, gopher+ attributes, and gopher URLs.
  And HTTPS against `openssl s_server` with a certificate of its own:
  the unknown authority and the wrong host refused, each let go with its
  security flag, through the API and through CHttpFile.
* `isapitest`: `afxisapi.h`, with an extension and a filter called
  through the functions an ISAPI DLL exports by a pretend server:
  CHtmlStream (growing, attached buffers), a parse map's commands
  (the default command, a base class's map, arguments by position and
  by name with defaults, numbers of each ITS_ type, posted form data
  read in parts, ITS_RAW data, parse errors), the reply's status and
  headers, server variables, and CHttpFilter notifications.
* `htmltest`: `afxhtml.h` with a WebBrowser control of the test's own
  (Wine's needs Gecko to show a page), registered for CLSID_WebBrowser
  in the process. First the internet security manager that decides
  window.external: zones (on the port, which has no zone settings of
  its own: local files and res: are the local machine, a share or a
  dotless host the intranet, the rest the internet), what each zone
  allows, security ids, zone mappings, and a service provider's own
  manager asked first. For CHtmlView: the browser filling the view,
  Navigate, the Navigate2 forms and LoadFromResource with their
  arguments, the browser's events reaching the handlers (and a cancel
  going back), the properties, PutProperty and GetProperty, ExecWB,
  File Print, the forms commands, GetSource, the IDocHostUIHandler
  questions and the browser's keys. For CDHtmlDialog, over a page of
  fake elements: the page from the resources and its title, the
  DDX_DHtml functions both ways, the element and control functions, the
  DHTML event map by id, class and tag and the document's events,
  window.external only for a local page, and a new page. For
  CMultiPageDHtmlDialog: each page's embedded map from the URL map, by
  resource id or name, with the dialog's own map on every page, and an
  ActiveX control's events (DHTML_EVENT_AXCONTROL) with by-value and
  by-reference arguments. For HTML editing: CHtmlEditView's start page
  in design mode, the CHtmlEditCtrlBase commands with their arguments
  and values, the page's text both ways, the editing command map
  (enabling, checks, handlers), CHtmlEditDoc saving, a new document and
  opening a URL, and CHtmlEditCtrl.
* `dlgtest`: a dialog with data exchange and validation, common
  controls, and a property sheet; a Wizard97 wizard (CPropertySheetEx
  with a watermark and header bitmap, CPropertyPageEx with header
  titles); CPrintDialogEx's defaults; CDialogEx's background color and
  tiled bitmap, read back from the screen; and a CTaskDialog that drives
  itself from its timer (command links, radio buttons, the check box,
  the progress bar, a click refused by OnCommandControlClick).
* `sditest`: a single-document program with a toolbar, a status bar and
  an edit view; idle command updates, tooltips, saving and loading.
* `mditest`: a multiple-document program whose child frames are split
  into a form view and a scroll view; several documents, the Window menu
  commands, closing.
* `docktest`: toolbars docked side by side and on each edge, floating,
  dragged with the mouse, double-clicked, resized while floating, and
  the layout saved and loaded with SaveBarState and LoadBarState. With
  clang-retro's compiler its message map names handlers both ways.
* `splittest`: a dynamic splitter split by dragging its split boxes and
  with Window > Split from the keyboard, panes scrolling together on
  shared scroll bars, next and previous pane, and unsplitting by
  dragging a bar to the edge.
* `richtest`: a rich edit document and view; bold, italic and paragraph
  alignment on the selection, finding and replacing, saving and loading
  rich text and plain text, page layout for printing, word wrap, an
  object embedded in the text (selected, saved and loaded with it), and
  the Insert Object, Paste Special and Links dialogs.
* `richsrvtest`: CRichEditDoc as a server document, with its container
  in the same program: a new rich text object embedded, its text read
  back through the object's data, a copy saved and loaded again with
  its formatting, and a link to a saved file.
* `dbtest`: `afxdb.h` against an in-memory ODBC driver written in the
  test (`tests/odbcmock.h`), since Wine has no 32-bit ODBC driver to
  test with: opening, moving, filters, sorts and parameters, nulls,
  adding, editing and deleting records, stored procedures (a result
  set, a return value, output and input/output parameters), transactions,
  field info and errors, and a dynaset seeing another connection's
  changes and deletions where a snapshot does not, on the console.
* `odbctest` (Linux and macOS): the same classes and the wide ODBC
  functions against a real driver, SQLite 3 through unixODBC, with text
  outside ASCII going in and coming back: connecting, creating, inserting
  with parameters, reading wide text in pieces, a filtered and sorted
  recordset with a parameter, a transaction rolled back, and the
  driver's errors. Without the driver manager or the driver it notes
  that and passes, unless `MFC_TEST_ODBC=1`; `MFC_TEST_ODBC_DRIVER`
  names the driver's library where none is registered.
* `rvtest`: a CRecordView over the same driver; the form showing the
  current record, edits written back when moving, nulls shown as empty
  fields and indeterminate check boxes, and the record commands enabled
  at each end.
* `atldbtest`: an OLE DB provider made with `atldb.h`, read and changed
  through the consumer templates: its properties before and after
  initializing, a table and a command over its column map, nulls, a
  string too long for its column, a bad ordinal, rows changed, inserted
  and deleted, and its TABLES schema rowset with restrictions.
* `oledbtest`: the OLE DB consumer templates against an OLE DB provider
  written in the test: data sources opened by class ID and ProgID (and a
  password refused), tables and commands through column maps, accessor
  maps, parameter maps and the dynamic, string and manual accessors,
  rows changed, inserted and deleted, a transaction aborted and one
  committed, the provider's error records, and every object, row and
  accessor released at the end; then a COleDBRecordView moving through
  the rows and writing the form back.
* `daotest`: `afxdao.h` against an in-memory DAO engine written in the
  test (`tests/daomock.h`, with the interfaces' stubs generated by
  `tests/gen-daostubs.py`), since Wine has no DAO: the engine made
  through its licence key, workspaces, creating a database with tables,
  fields and indexes and reading their info back, recordsets of each
  type (moves, positions, bookmarks, Find, Seek on an index, filters,
  sorts and Requery), DFX members and nulls, AddNew, Edit, Update,
  CancelUpdate and Delete, parameters of recordsets and querydefs,
  saved and temporary querydefs, transactions and CDaoException, on the
  console.
* `dvtest`: a CDaoRecordView over the same engine: the form showing
  the current record, edits written back when moving, nulls shown as
  empty fields and indeterminate check boxes, and the record commands
  enabled at each end (known from the start, through bookmarks).
* `dragtest`: `afxole.h` in a scroll view: data put on the clipboard
  and read back (cached, rendered when asked for, and as a file),
  a COleDropTarget fed enter, over, leave and drop by hand, scrolling
  near the edges, and a real DoDragDrop from the view onto itself; on
  Linux and macOS, drags from other programs handed in as a backend
  hands them, onto the view (text, the effects going back) and onto a
  window that takes files.
* `cdlgtest`: the common dialogs, driven by their hooks: CFileDialog
  opening a file (its hook turning the first OK down), two files at
  once, and none, saving with the default extension, and a buffer too
  small for the answer; CColorDialog with a color typed in its
  fields; CFontDialog starting from a LOGFONT; and the modeless
  CFindReplaceDialog telling its owner about Find Next, Replace, Replace
  All and its closing.
* `vistatest`: the Vista pieces: a CSplitButton dropping down its menu
  (a resource menu, then the program's own) with the chosen command
  reaching the parent, the split style, size and glyph; a command link's
  note, the ideal size, text margin and image list; CNetAddressCtrl
  where shell32 (or the portable layer) has it; and the Vista-style
  CFileDialog driven by a
  timer: opening a file with a check box and edit box added (the first
  OK turned down), two files at once, saving with the default
  extension, cancelling, and CFolderPickerDialog. On XP the test checks
  the classic fallback instead.
* `iotest`: pipes and serial ports, on the console: CreatePipe and
  PeekNamedPipe (peeked data still read, a broken pipe each way), a
  child (the test itself) with pipes for its standard handles, polled
  and read, and BuildCommDCB; on Linux and macOS also a serial port (a
  pseudo-terminal named as COM9): its DCB and properties, time-outs that
  return at once, wait, or end when the line goes quiet, a command out
  and a reply in, and WaitCommEvent overlapped, ended by data, by
  SetCommMask and by CancelIo.
* `imetest` (Linux and macOS only): input methods, with the text handed
  in as a backend would: a composition begun, changed, finished, taken
  back and ended by ImmNotifyIME; ImmGetCompositionString's strings,
  attributes, clauses and cursor (in bytes for ANSI); DefWindowProc's
  composition window and its WM_IME_CHAR and WM_CHAR (UTF-8 bytes for an
  ANSI window); a window with no input context or a closed one getting
  plain characters; a context of the program's own; the composition and
  candidate windows' places and the caret as where candidates go; and
  the composition font.
* `audiotest`: voice audio, on the console: ACM format details,
  enumeration and suggestion, and streams through mu-law, IMA ADPCM and
  a rate change; a WAVE file written and read through mmio, its buffer
  used directly, and a file in memory; periodic and one-shot timers;
  and, where there is a sound device, a mu-law tone played while
  recording (checked against what was recorded on the loopback device),
  positions, pause, reset, a loop, a recording stopped early, and
  PlaySound.
* `oletest`: an OLE container: objects of a class the test registers
  itself, embedded in a COleDocument, drawn by its view, opened and
  changed through their verbs and the verb menu, saved to flat and
  compound files and loaded again (Save As included), deleted, copied
  through the clipboard and cloned.
* `srvtest`: an OLE server and its container in one program, which COM
  starts again as the server: registration, an embedded object made,
  shown, changed, updated and closed through COleServerDoc and
  COleServerItem, the server's embedded menu and data, the object
  loaded again by a second server process, and its clipboard copy;
  natively also a server's object held directly, its advise
  connections enumerated and its moniker asked for across processes.
* `linktest`: links to a server's files and their items, bound as a
  container's link binds them: to an open document through the running
  object table, and to a closed file whose class the shell registration
  gives, which COM opens hidden and closes when the link lets go. It
  checks the item's moniker, data and notifications, the item container,
  the Link Source data Paste Link uses, links to an object embedded
  in a container's file, the object information the Object Properties
  and Change Source dialogs show, and COleMessageFilter's answers. Then
  the objects a container makes from a file: a link, which keeps its
  picture without the file open and is saved, loaded and bound again; a
  copy embedded from the file; a link from Link Source data; and a
  storage converted to the class the registry's AutoConvertTo names.
  And the OLE dialogs themselves, answered by their hooks: Server Busy,
  Convert, Change Icon, Change Source, Object Properties (its View page
  applying a new scale) and the progress of Update Links.
* `iptest`: in-place activation, with the container and the server in
  one program: the object activated in the container's view, the
  shared menu and its commands (each goes to the side whose popup it
  is on, through the menu descriptor), both sides' accelerators
  (IsAccelerator reading the container's), the server's toolbar in the
  container's frame, resizing through the resize bar, UI deactivation
  and full deactivation, and CRectTracker.
* `docobtest`: Active Documents, with the container and the server in
  one program: a COleDocObjectItem's document site makes the server's
  document a DocObject, which shows over the whole of the container's
  view; the test checks the view's rectangle, the shared menu with
  both Help popups, commands through IOleCommandTarget (standard ones
  and an OLE command map's own, with an update handler's text and
  check), the
  view state, printing through IPrint (the page count, page sets, a
  target printer and the continue callback), closing the view, and the
  DocObject registration.
* `occtest`: ActiveX control containment, with a control of the test's
  own: CWnd::CreateControl in a frame window (properties, methods,
  events and property notifications through event sink maps, ambient
  properties, frozen events, moving, enabling, focus and destroying),
  and a dialog template with controls among ordinary items (made on
  WM_INITDIALOG in the template's tab order, state from DLGINIT after
  its license key, DDX_Control and the DDX_OC functions).
* `exttest`: an extension DLL (`exttest-dll`), with the program and the
  DLL using `mfc.dll`: the DLL's document and view in the program's
  document template, a command routed to the DLL's message map, the
  DLL's serializable class through FromName and CArchive, strings and a
  dialog template from the DLL's resources and the program's from the
  program, AfxGetApp in the DLL, exceptions from one module caught in
  the other, objects and memory freed in the other module, and a
  CStringArray grown in both. It runs only against the shared library,
  as do `core`, `sditest`, `dlgtest` and `dlltest` a second time
  (`SHARED_TESTS`; logs in `tests/sa` and `tests/su`).
* `dlltest`: MFC in a DLL: a control in a regular DLL (`dlltest-dll`,
  built like an `.ocx`) registered through DllRegisterServer, made by
  COM from the registry and hosted by the program (properties, methods
  and events across the two modules), the DLL's own instance, resources
  and CWinApp, a dialog from the DLL's template whose messages run in the
  DLL's state, and unloading through DllCanUnloadNow, with the DLL's
  ExitInstance and window classes. It runs with the static library and
  again with `mfc.dll` (`_AFXDLL` and `_USRDLL`), where AFX_MANAGE_STATE
  switches between the two modules' states.
* `atltest`: a COM server written with ATL (`atltest-dll`), an ATL 3
  one (CComModule and an object map) in the ANSI build and an ATL 7 one
  (CAtlDllModuleT and OBJECT_ENTRY_AUTO) in the Unicode build:
  registration from an `.rgs` script with replacements and from the old
  DECLARE_REGISTRY, CoCreateInstance through the class factories, calls
  through the vtable and through IDispatchImpl over a type library the
  test writes and registers, Error and ISupportErrorInfo (also through
  IDispatch, as an exception), events to a sink made with CComObject
  through the connection point (Advise, Unadvise, the enumerators),
  IProvideClassInfo2, a tear-off and a cached tear-off, aggregation, a
  singleton class factory, unloading through DllCanUnloadNow and
  unregistration; the client's own CComObject, CComObjectStack and
  CComEnum; objects made in a CAtlAutoThreadModule's threads by
  CComClassFactoryAutoThread, CComGITPtr from another thread, a service
  map, ICollectionOnSTLImpl, the free-threaded marshaler, and the
  registrar as IRegistrar, per machine and per user.
* `atlwintest`: ATL's windows without MFC: a CWindowImpl frame with its
  own window class and traits, its message map (MESSAGE_, COMMAND_ and
  NOTIFY_ handlers, a range, bHandled set to FALSE, a chained map,
  GetCurrentMessage) and OnFinalMessage; a CContainedWindow edit control
  on an alternate map of its parent; a superclassed button whose
  notifications its parent reflects; SubclassWindow and
  UnsubclassWindow; CWindow's wrappers; CDialogImpl, modal and
  modeless, and CSimpleDialog.
* `atlctltest`: ATL's controls and their host, without MFC: a windowed
  control (CComControl) with stock and custom properties
  (CStockPropImpl), a property map saved to and loaded from a stream, a
  storage and a property bag, events through the connection point and
  IPropertyNotifySink, IViewObjectEx, IOleObject and IQuickActivate; a
  windowless one; a licensed one (CComClassFactory2); a composite
  control (CComCompositeControl) and a property page
  (IPropertyPageImpl). CAxWindow and AtlAxWin making and attaching
  controls by CLSID and ProgID; event sinks (IDispEventImpl over the
  type library, IDispEventSimpleImpl with _ATL_FUNC_INFO, a sink map
  advised with AtlAdviseSinkMap); and CAxDialogImpl over DIALOG and
  DIALOGEX templates that name controls by CLSID, their saved state
  (and a license key) from DLGINIT, as the dialog editor writes them.
* `atlnettest`: atlsocket.h, atlmime.h, atlsmtpconnection.h and
  atlhttp.h against an HTTP and an SMTP server of the test's own on the
  loopback address: messages and their encodings, mail sent with a
  dot-stuffed line and a refused recipient, and requests with each kind
  of body, POST, redirects, Basic authentication and a proxy.
* `atlsnaptest`: an MMC snap-in made with `atlsnap.h` against a console
  of the test's own: its nodes' data object formats and display info,
  notifications, the context menu from a menu resource and its commands,
  a toolbar from a TOOLBAR resource with button states, a property page
  applied with OK, and an extension snap-in's node map.
* `mmctest`: the console of `apps/mmc` hosting a snap-in and an
  extension made with `atlsnap.h`, created by class ID from the
  registry: the scope tree expanded (the extension's node under each
  folder), the result list with the snap-in's columns, toolbar and
  menu commands, verbs (delete, rename, properties), sorting by the
  snap-in and by a column click, a property sheet whose change reaches
  the snap-in through MMCPropertyChangeNotify, a console saved and
  opened again, and the snap-ins removed. Also CommandLineToArgvW.
* `atlperftest`: performance counters made with `atlperf.h`, registered
  (the service's Performance key and the Perflib names, or only their
  indexes where Perflib's text is not in the registry), published from
  instances in shared memory and collected as the performance DLL would:
  all, by index, too small a buffer, instances released, and
  unregistered.
* `comdeftest` (Windows, Linux and macOS): `comdef.h`'s `_bstr_t`,
  `_variant_t`, `_com_ptr_t` and `_com_error`, and the dispatch helpers
  against an IDispatch of the test's own (methods with values,
  `VARIANT`s and references, properties by value and by reference, and
  a dispatch exception raised and left for GetErrorInfo); on Windows
  against MinGW's headers and comsupp library, elsewhere the portable
  layer's.
* `fptest` (Windows, Linux and macOS): the Feature Pack's base:
  CSettingsStore's values written and read back by type, CWinAppEx's
  settings and managers, each visual manager in turn; CMFCButton as a
  push button (sized to its text and image), check box and radio group;
  the link; the menu button's menu and the color button's palette
  driven from the keyboard; the browse button's frame space and click;
  masked input (refused characters, backspace, delete, the whole text or
  the typed characters); the font combo box's fonts; the spin button.
* `fpctrltest` (Windows, Linux and macOS): the Feature Pack's bigger
  controls: CMFCListCtrl sorting by its own comparison, from code and
  from a header click, with the header's sort marks; CMFCTabCtrl's tabs
  (the active window shown, the parent told and able to refuse, clicks,
  colors, hiding, moving, scrolling when they do not fit); the property
  grid's groups, values, options, colors and value lists, edited in
  place with bad text refused; the shell list and tree over a folder the
  test makes (sorting, sizes, opening a folder, Backspace, the tree and
  list following each other).
* `fpframetest` (Windows, Linux and macOS): the Feature Pack's frames.
  An SDI CFrameWndEx built as AppWizard builds one: the menu moved onto
  the menu bar, the toolbar and status bar laid out with three docking
  panes, a toolbar click and the View menu's commands, a pane put on a
  tab beside another and taken off again, floated and docked, and
  auto-hidden, slid out and back. Then a CMDIFrameWndEx with MDI tabs:
  a tab for each child, picking a tab activates its child, a new title
  shows on its tab, a closed child takes its tab with it. Then a
  CMDIFrameWndEx without tabs: Left, Right and the mouse move the open
  menu along the menu bar (wrapping at the ends, and into a submenu),
  and a maximized child's icon and buttons show on the menu bar (restore
  removes them, a double click on the icon closes the child). The menu
  part posts its keys from the frame's WM_ENTERIDLE, one step each time
  the menu waits, and presses Escape when no step is left. It also
  checks the usage counts (kept in an archive and in the registry, and
  read back) and the
  personalized menus (the short menu, the button that shows all
  commands, basic commands). It runs menu commands with the keys (Down,
  Right into a submenu, Enter), with the underlined letters, and with
  the mouse, and saves pictures of the open menus. In customize mode it
  drags a command into a menu, drags the item off again, and drags a
  command over a menu bar item to open its menu. A context menu from
  CContextMenuManager::TrackPopupMenu returns its command. The
  auto-hide part also moves the mouse over the pane's button: the pane
  slides out after the delay, and back when the mouse goes.
* `fppanetest` (Windows, Linux and macOS): CPaneDialog (the dialog
  template in a pane, DDX, the update handlers, floating and docking)
  and docking at a drop: the smart docking markers (an outer edge, the
  center of a pane to make tabs, an arm of the center guide, a real drag
  with the move messages) and, without the markers, a drop near an edge.
  Then the dock sites and rows (the side of each pane, the row's offset,
  depth and panes, a pane at a point), and the layout in the registry:
  the test saves it, moves the panes, loads it, and checks that each
  pane is on its side again with its size, and that a floating pane
  floats at the same place. Then a CMultiPaneFrameWnd: a second pane
  put below a floating pane, the captions, the divider that the mouse
  moves, a hidden pane, a pane that floats out, the shared frame that
  the saved layout gives back, and the frame that docks
  both of its panes. Then the dividers of the docked rows: the default
  divider on the inner edge of a row, which makes the row deeper when
  the mouse moves it, and the divider between two panes of one row,
  which moves length from one pane to the other. The test also checks
  the offset limits and a share set with
  SetLastPercentInPaneContainer. Then CMFCReBar with two toolbars in its bands (the layout, a command
  from a band, the vertical alignment) and CMFCDropDownToolBar (the
  button's command, the toolbar dropped down under its arrow, Escape,
  a command picked from it, and the toolbar dropped down when the button
  is held). Then the Customize window: its
  categories, a click that selects and runs nothing, a button moved on
  its toolbar and to another toolbar, a button dragged off, Escape, a
  command dragged from the Commands tab, the Toolbars tab, the Keyboard
  tab (a key assigned, a key taken from another command, a key removed),
  the Menu tab (animation and shadows), the Mouse tab (the double-click
  command of a view), the Options tab (full menus, usage counts, large
  icons, tooltips), and the commands running again when the window
  closes.
* `fpdialogtest` (Windows, Linux and macOS): the Feature Pack's own
  dialogs in an MDI frame. User tools: the command IDs, the order, the
  Tools menu with the tools in place of its dummy item, a tool's
  command, the settings in the registry, and the Customize window's
  Tools tab. The Windows dialog: its item in the Window menu, the
  command that opens it, Activate, and Close with two windows selected.
  The key map: the categories, the keys and the descriptions, Copy, a
  sort by a column, and the height of a printed row. The keyboard
  manager: new keys, the settings, and a reset. The mouse page: the
  views, the double-click command of a view, and a change to it. The
  image editor: the pen, fill, the palette, a line, a rectangle, pick,
  clear, and OK, which writes the image back. The test saves a
  screenshot of each dialog.
* `fpwidgettest` (Windows, Linux and macOS): the later widgets.
  CDrawingManager's drawing and color changes; the color bar, color
  button, picker and dialog; the desktop alert (its link, its close
  button, the last position, fading and closing); the caption bar as a
  message bar; the toolbar's edit, spin, font, font size and date
  buttons; the tasks pane (groups, links, update handlers, scrolling,
  a group that closes and opens a step at a time, and at once without
  animation); the Outlook bar in both layouts (page buttons, pages,
  scrolling, the sliding buttons and OnBeforeAnimation, the 2003
  splitter and small buttons); CMFCPropertySheet in each look (where
  the page goes, the navigation and the page kept in step); CVSListBox
  (its buttons, their tooltips and keys, a new item, a rename, a canceled edit, the
  browse button); CTabView in a frame with a document (the active
  view, a tab click, a view added and removed). The test saves a
  screenshot of each widget.
* `fpribbontest` (Windows, Linux and macOS): the Feature Pack's ribbon.
  A CFrameWndEx with a CMFCRibbonBar in place of its menu and a
  CMFCRibbonStatusBar: the layout, clicks on large and small buttons, a
  buttons group and a panel's launch button running their commands on
  the frame, the frame's update handlers disabling and checking them,
  the quick access toolbar, the combo and edit boxes (real controls in
  the ribbon: a pick, typing, Enter, the spin buttons), the gallery
  picked in place and from its popup, the color button, the slider and
  the undo button, a context category shown and hidden, panels
  collapsing in a narrow frame and one dropping down to run a command
  from there, the ribbon minimized with a category dropping down from
  its tab, and the status bar's panes, slider and the frame's prompts.
  Then the key tips: Alt shows them, a tab's key shows the key tips of
  its commands, a command's key runs it, Escape goes back a level, and
  the application button's key opens its menu. Then the mini toolbar: a
  click on a command runs it and closes the toolbar, and a click in the
  frame closes it. Then the Customize window: a command added to the
  quick access toolbar and moved up, the toolbar put below the ribbon,
  and in the keyboard dialog a new key for a command that the frame then
  has. Then the caption: with the Office 2007 look the frame loses its
  own caption and the ribbon draws one, with the quick access toolbar in
  it; a context's name over its tab, whose click shows the context's
  category; its maximize button and a double-click maximize and restore
  the frame; the default look gives the frame its caption again.
* `fpribbonxmltest` (Windows, Linux and macOS): the ribbon from the
  ribbon designer's XML. A CMFCRibbonBar and a CMFCRibbonStatusBar load
  an RT_RIBBON_XML resource: the application button, the main category
  with its recent files and bottom buttons, two categories whose panels
  hold buttons with sub items, a combo box, a buttons group, a color
  button, a check box, a separator, edit boxes, a gallery, a slider, a
  progress bar, a label, an undo button and a link, a context category,
  an element by the tabs, the quick access toolbar and the status bar's
  panes. The ribbon written back with SaveToXMLBuffer loads into a second
  ribbon that is the same and writes the same XML; a text buffer and the
  status bar's own XML load too, and text that is not a ribbon does not.
  A CMFCRibbonCollector puts both bars into a CMFCRibbonInfo, the info
  writes them as one document and reads it back, and a
  CMFCRibbonConstructor builds the same ribbon and status bar from it.
* `win7test` (Windows, Linux and macOS): the Windows 7 taskbar. The
  test puts its own taskbar list and destination list in place of the
  shell's (CoRegisterClassObject) and checks what they are given: the
  application ID, the frame's progress range, position and state and its
  overlay icon, all given again on TaskbarButtonCreated, and a CJumpList
  with tasks, a separator, the known categories and a category of its
  own, less the item the user removed, committed by CommitList or by the
  destructor, or aborted. On the portable layer it checks that the calls
  do nothing. Then the test checks CGestureConfig and, on the portable
  layer, sends gestures and touches to a window
  (WinportSendGesture, WinportSendTouch): a zoom that the window blocks
  does not come, the zoom delta and the pan points, the rotate angle, a
  gesture that the handler does not take, and touch only after
  RegisterTouchWindow. Then it puts fingers on a window with
  WinportInjectTouch: a tap that clicks, a long press that clicks the
  right button, a one-finger pan, a zoom, a rotation, a two-finger tap,
  a press and tap, a mouse drag where the pan is off, and the points
  that a touch window gets.
* `handlertest` (Windows, Linux, macOS and Haiku): the shell's handlers.
  CMFCFilterChunkValueImpl with each type of value; a document's chunks
  (a value takes the place of the value of its key, RemoveChunk,
  ClearChunkList, and OnUnload frees the document); a CSearchFilterImpl
  COM object that loads the document from a stream and gives its text in
  two parts and its title as a value; a CThumbnailProviderImpl that
  gives a bitmap that OnDrawThumbnail drew; and a CPreviewHandlerImpl
  in a host window: the control and its view fill the rectangle, get the
  host's colors and font, move with SetRect, take the focus, give keys
  to the host's IPreviewHandlerFrame, and go away with the document on
  Unload. It saves a picture of the preview.
* `rmtest` (Windows, Linux and macOS): the restart manager. An MDI
  program with every AFX_RESTART_MANAGER_* flag: the
  `/RestartByRestartManager:<id>` command line, the data recovery
  handler told of each new, saved and closed document, a changed
  untitled document autosaved (and left changed), the restart manager's
  WM_QUERYENDSESSION (ENDSESSION_CLOSEAPP) answered without questions
  and keeping the list and the autosave file, then a restarted run
  restoring that document as "[Recovered]" and reopening the saved one,
  and a run that ends normally leaving nothing behind.
* `animtest`: the animation classes. A value animated by a linear
  transition, checked at times given to the manager; each transition of
  the library; a point whose second transition starts at a keyframe
  after the first, a fixed-size rectangle moved between two keyframes,
  and a color; a custom transition; the manager, storyboard and value
  events on a controller; under it, a storyboard repeating between
  keyframes until concluded, a newer storyboard taking a variable over,
  and a variable's bound and rounding; and an animation played by the
  timer, painting its window each frame until it ends and the timer
  stops.
* `layouttest`: dynamic layout. A resizable dialog with an
  AFX_DIALOG_LAYOUT resource, its controls moved and sized by their
  percentages as it grows, back in place at and below its first size,
  and still once the layout is turned off; dialogs with no layout and
  with one in which nothing moves; and a window whose layout the
  program builds with AddItem (by ID and by handle, not twice, not for
  a window that is not its child), an item added after the window grew,
  and a least size below the first one.
* `d2dtest`: the Direct2D classes. The helper structures; the factories,
  made once, with a fallback that cannot be made leaving the system's
  Direct2D; a path geometry made through a sink, with its bounds, hit
  tests and counts; a DirectWrite text format and a layout with a font
  set on part of it; resources on a target that has no Direct2D target
  yet (kept values, the target deleting the ones that delete themselves
  and letting the others go); and a window with Direct2D turned on,
  painted blue through AFX_WM_DRAW2D or, without a Direct2D device (as
  on Wine), with GDI, never both, again when resized, with GDI once
  turned off.
* `atlutiltest`: ATL's utility headers in a program without MFC: CString
  from `atlstr.h` (formatting, string resources, conversions, errors as
  CAtlException); CSimpleArray and CSimpleMap; CAtlArray, CAtlList,
  CAtlMap (rehashing as it grows), CRBMap and CRBMultiMap, and the arrays
  and lists of CAutoPtr and interface pointers; CHeapPtr, CComHeapPtr,
  CTempBuffer, CAutoPtr, CHandle; AtlThrow; the heaps of `atlmem.h`,
  CAtlStringMgr, CFixedStringT, AtlGetStringResourceImage and
  CComCurrency (its arithmetic, rounding and overflow); CComSafeArray of numbers,
  BSTRs and VARIANTs, in one and two dimensions; CComDispatchDriver;
  animated GIFs through GDI+;
  CAtlFile, CAtlTemporaryFile and CAtlFileMapping; CTime, CTimeSpan,
  CFileTime and CFileTimeSpan without MFC; CImage (a 32-bit image with
  alpha through PNG and back and drawn with AlphaBlend, 24 bits through
  BMP, JPEG and a stream, an 8-bit image's color table, SetPixelIndexed
  and a transparent color, a device-dependent bitmap saved, and the file
  dialogs' filter strings); COleDateTime and COleDateTimeSpan; the
  synchronization objects of `atlsync.h` across a second thread;
  Base64, hex, UUEncode, quoted-printable, the B encoding, EscapeXML and
  UTF-8; MD5 and SHA-1 of a known string, and RC4 through a key derived
  from a hash; CSocketAddr; CAtlRegExp (groups, anchors, alternation,
  lazy repeats, negation, abbreviations and the parse errors); CUrl
  cracked and rebuilt, escaping, AtlCanonicalizeUrl and AtlCombineUrl;
  a CWorkerThread with an event and a timer, and a CThreadPool summing
  its requests; CPath; CSid and the
  well-known SIDs, CDacl, CSecurityDesc to SDDL and back, an event created
  through CSecurityAttributes and its DACL read and replaced, a file's
  owner and DACL, and the process's CAccessToken; and CAtlServiceModuleT,
  installed with /Service, started and stopped by the service control
  manager, and removed with /UnregServer.
* `wtltest`: WTL 10 over this ATL, on Windows and natively, built when
  `tools/fetch-wtl.sh` has fetched WTL's headers (skipped otherwise): a CFrameWindowImpl frame
  with CUpdateUI, a message filter and an idle handler, a command bar,
  a toolbar from a toolbar resource in a rebar, a status bar, and a
  splitter of a tree view and a list view; the message cracker maps
  (`atlcrack.h`); a dialog with DDX and CDialogResize; a dialog from
  CIndirectDialogImpl's in-memory template; a modeless property sheet;
  a CScrollWindowImpl view; and WTL's GDI and USER wrappers, CResource
  and CFindFile.
* `hlptest`: the WinHelp viewer, with three help files in
  `tests/winhelp`: the text, tables, pictures, hotspots, popups,
  macros, keywords, `[MAP]` numbers and the Help Topics dialog box.
  Refer to [docs/winhelp.md](winhelp.md).
* `ctltest`: writing a control with COleControl, the test being both
  its server and its container: stock and custom properties, a method,
  stock and custom events, verbs from its message map (ON_OLEVERB,
  ON_STDOLEVERB), the font object, ambient properties, frozen
  events, activation and focus, the container's extended control
  (its extender properties, moving and hiding the control through it,
  and the control's own properties and methods), drawing in its window
  and through IViewObject, its state through IPersistStreamInit,
  IPersistPropertyBag and IPersistStorage into new instances, the
  registry keys of AfxOleRegisterControlClass, and the control's
  COlePropertyPage, through IPropertyPage (its size and title, DDP_ and
  DDX values from and to one or two controls, dirty controls, Apply)
  and in the property frame of the Properties verb or of
  COleControlSite::ShowPropertyFrame, which also shows the stock color
  page; IViewObjectEx hit testing, drawing clipped to the control's
  bounds or with the DC left as it is (the clipPaintDC and
  canOptimizeDraw flags), and IPointerInactive for a control with the
  pointerInactive flag; the stock color, font and picture pages
  setting the control's colors, font and picture; CPictureHolder (its
  kinds of picture, drawing one, PX_Picture); IPerPropertyBrowsing
  and IQuickActivate; and licensing, through IClassFactory2 with and
  without a license file (AfxVerifyLicFile) and a run-time key, also
  from CreateControl; and downloads of a local file through
  CMonikerFile, CAsyncMonikerFile and a CCachedDataPathProperty loaded
  from a property bag (PX_DataPath).
* `cmntest`: a CReBar with a toolbar, a combo box and a second row in
  its bands (the frame's layout as rows come and go, idle updates of
  the bands' controls), CReBarCtrl, CCheckListBox (item data, clicks
  on the box, the space bar, disabled items, three states), a
  CDragListBox drag, CLinkCtrl (in comctl32 6, from the test's
  manifest) and CPagerCtrl.
* `wltest`: windowless controls, with a COleControl of the test's own
  in a frame window: drawing in the container's window (checked by its
  pixels) and InvalidateControl, mouse messages with capture, focus and
  keys, the control's own GetDC, drag and drop through the drop target
  the container made for the frame (entering, leaving for the frame,
  coming back, the drop and its data), moving, hiding and destroying,
  and the same control made windowed when it does not ask for windowless
  activation.
* `bindtest`: data binding, with a data source control and bound
  controls of the test's own: properties bound to fields follow the
  current row (and null fields and no row), changes to the fields, and
  set the fields, and the other controls bound to them; a property
  given the data source; the data source control's rowset; unbinding;
  destroying the bound controls or the data source control first; a
  data source without a row position; bindings from a dialog
  template's DLGINIT records; an older data source control that makes
  an ICursor, with the same bindings; and ON_DSCNOTIFY, which hears of
  each step of a change and can refuse it.

The GUI tests drive themselves with timers, check what they see, and
save screenshots (PNG when ImageMagick is installed) next to their logs
in `build/<triple>/tests/a` and `tests/u`. CI runs them on every pull
request with the stock MinGW-w64 toolchain.
