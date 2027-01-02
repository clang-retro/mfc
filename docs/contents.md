# What is there

* Core (`afx.h`, `afxcoll.h`, `afxtempl.h`, `afxstr.h`): CObject and
  CRuntimeClass with dynamic creation and serialization, CString
  (CStringA/CStringW), the collection classes and templates, CFile,
  CStdioFile, CMemFile, CArchive, CTime and CTimeSpan (from
  `atltime.h`, as in MFC 7, with CFileTime and CFileTimeSpan), exceptions, and
  the memory diagnostics (CMemoryState, AfxCheckMemory, afxMemDF,
  AfxSetAllocHook, AfxDoForAllObjects and the leak report at exit).
* Windows (`afxwin.h`): CWinApp, CWinThread, CWnd and message maps,
  command routing and idle updates, GDI objects and device contexts,
  standard controls (and CCheckListBox), CDialog with DDX/DDV, frames,
  documents and views (SDI and MDI), CScrollView, printing.
* `afxext.h`: CToolBar, CStatusBar, CDialogBar, docking and floating
  (dock bars, CMiniFrameWnd, drag and drop, CDockState), CSplitterWnd (static and dynamic, with split boxes and shared
  scroll bars), CReBar (toolbars, dialog bars and other windows in
  its bands), CFormView, CEditView, CBitmapButton, CRectTracker.
* `afxrich.h`: CRichEditView and CRichEditDoc (rich text or plain text
  files, formatting the selection, find and replace, printing), with
  OLE objects in the text through CRichEditCntrItem (Insert Object,
  Paste Special, the selected item). CRichEditDoc is a COleServerDoc,
  so a program serves its documents by overriding OnGetEmbeddedItem.
* `afxdb.h`: CDatabase, CRecordset (snapshot, dynaset and forward-only,
  with RFX for the usual types, bookmarks and parameters, output
  parameters of procedures included),
  CRecordView and the DDX_Field functions, CDBException, CDBVariant.
* `afxoledb.h`: COleDBRecordView, a form view over a CRowset from the
  OLE DB consumer templates (`atldbcli.h`) that moves with the record
  commands and writes the form back to the row.
* `afxdao.h`: the DAO classes over the DAO 3.6 engine (or 3.5):
  CDaoWorkspace, CDaoDatabase, CDaoTableDef, CDaoQueryDef,
  CDaoRecordset with the DFX_ functions, CDaoRecordView and the
  DDX_Field functions for DAO, CDaoException and the info structures.
* `afxdisp.h`: automation clients (COleDispatchDriver and the variant,
  date, currency and safe array classes) and servers: dispatch maps on
  any CCmdTarget, interface maps, aggregation, COleObjectFactory with
  registration and licensing, AfxOleLockApp and the /Automation start,
  connection points (connection maps, CConnectionPoint,
  AfxConnectionAdvise) and type libraries (DECLARE_OLETYPELIB,
  IMPLEMENT_OLETYPELIB, AfxOleRegisterTypeLib).
* `afxole.h`: data transfer: COleDataSource (cached and delayed data,
  the clipboard, DoDragDrop), COleDataObject, COleDropSource and
  COleDropTarget, with the CView drag and drop handlers. Containers:
  COleDocument (flat or compound files), COleClientItem (new, pasted,
  dropped, linked, static and cloned objects, verbs, drawing, the
  clipboard), COleStreamFile, CMonikerFile and CAsyncMonikerFile
  (downloads through URL monikers, which need urlmon.dll from Internet
  Explorer 3 or later), AfxOleSetEditMenu. Programs can include
  `afxolecl.rc` for the container messages. Servers: COleServerDoc,
  COleServerItem (drawing, extents, verbs, data, the clipboard),
  COleLinkingDoc (links to a file and to its items through monikers,
  the running object table and IOleItemContainer, Link Source data on
  the clipboard, and links to the objects a container embeds),
  COleTemplateServer (registration, one object per process for SDI),
  AfxOleRegisterServerClass, AfxOleUnregisterServerClass and
  AfxOleRegisterHelper (registry entries with %1 to %9 substitutions),
  CWinApp::RegisterShellFileTypes, and the embedded menus of SetServerInfo, with
  `afxolesv.rc` for the Update and Exit menu text. In-place activation
  on both sides: the container's frame takes the object's toolbars and
  shared menu through COleFrameHook (IOleInPlaceFrame), and the server
  shows its view in a COleIPFrameWnd with a COleResizeBar, from the
  in-place resources of SetServerInfo and CDocTemplate::CreateOleFrame.
* `afxdocob.h`: Active Documents: CDocObjectServer (IOleDocument,
  IOleDocumentView, IOleCommandTarget, IPrint) made by
  COleServerDoc::GetDocObjectServer, CDocObjectServerItem, OLE command
  maps (BEGIN_OLECMD_MAP, ON_OLECMD and the ON_OLECMD_* entries) with
  COleCmdUI, which gives update handlers' state and text to QueryStatus,
  COleDocIPFrameWnd, whose Help popup goes into the container's Help
  menu, and the container's COleDocObjectItem; COleTemplateServer
  registers OAT_DOC_OBJECT_SERVER classes as DocObjects.
* `afxocc.h`: ActiveX control containment after AfxEnableControlContainer:
  COleControlContainer, COleControlSite and COccManager;
  CWnd::CreateControl, InvokeHelper, GetProperty and SetProperty on a
  control's window object, whose window functions (text, styles,
  position, enabling, focus) go to the control; controls in dialog
  templates with their DLGINIT state; event sink maps (ON_EVENT,
  ON_EVENT_RANGE, ON_EVENT_REFLECT, ON_PROPNOTIFY) and the DDX_OC
  functions. Windowless controls (IOleInPlaceSiteWindowless): the
  container draws them in its window's WM_PAINT and passes them mouse,
  keyboard and focus messages. Data binding to OLE DB data source
  controls (DataSource) and to the older ones that make an ICursor
  (IVBDSC; `ocdb.h` declares the cursor interfaces):
  CWnd::BindDefaultProperty binds a control's property to a field of
  the current row, both ways, BindProperty gives a property the data
  source (or the cursor), GetDSCCursor gives its rowset or cursor, the
  dialog editor's bindings in DLGINIT records are made with the dialog,
  and ON_DSCNOTIFY (and ON_DSCNOTIFY_RANGE and _REFLECT) hears of the
  data source control's changes.
  Extended controls (IOleControlSite::GetExtendedControl): the
  extender properties, and the control's own through the same
  IDispatch.
* `afxctl.h`: writing ActiveX controls: COleControl (the OLE control
  interfaces, in-place activation, stock properties, methods and events,
  ambient properties, IViewObject drawing and persistence through
  streams, storages and property bags), COleControlModule, event maps,
  verb maps (ON_OLEVERB, ON_STDOLEVERB), IPerPropertyBrowsing,
  IQuickActivate, GetExtendedControl, the GetControlFlags flags
  (windowlessActivate, clipPaintDC, canOptimizeDraw, noFlickerActivate,
  pointerInactive), IViewObjectEx, IPointerInactive, windowless
  activation (IOleInPlaceObjectWindowless and COleControl's windowless
  SetCapture, SetFocus, GetDC and InvalidateControl),
  DECLARE_OLECREATE_EX, DECLARE_OLECTLTYPE,
  DECLARE_PROPPAGEIDS, CFontHolder, CPictureHolder, CPropExchange and
  the PX_ functions (PX_Picture included), AfxOleRegisterControlClass, licensing (IClassFactory2,
  AfxVerifyLicFile), data path properties (CDataPathProperty,
  CCachedDataPathProperty, PX_DataPath), and property pages:
  COlePropertyPage (IPropertyPage2, made from an ordinary dialog
  template), the DDP_ functions, and the stock pages CColorPropPage,
  CFontPropPage and CPicturePropPage.
* `afxodlgs.h`: the OLE dialogs over oledlg: COleInsertDialog,
  COlePasteSpecialDialog, COleLinksDialog, COleUpdateDialog,
  COleChangeIconDialog, COleConvertDialog, COleBusyDialog,
  COleChangeSourceDialog and COlePropertiesDialog (IOleUIObjInfo), and
  the COleDocument Links, Convert and Change Icon commands.
  COleMessageFilter, which AfxOleInit registers for the thread
  (AfxOleGetMessageFilter): BeginBusyState refuses new calls, and a
  refused call of the program's own is retried, then the Server Busy or
  Not Responding dialog lets the user decide.
* `afxdlgs.h`: the common dialogs (file, color, font, print, page setup,
  find/replace), CPrintDialogEx (PrintDlgEx), and
  CPropertySheet/CPropertyPage, wizards included; Wizard97's watermark,
  header bitmap and header titles, through CPropertySheetEx and
  CPropertyPageEx or MFC 7's constructors on the base classes.
  CFileDialog in the Vista style (IFileOpenDialog / IFileSaveDialog,
  with its events going to the same virtuals and the IFileDialogCustomize
  calls as members), and CFolderPickerDialog.
* `afxdialogex.h`: CDialogEx, with a background color or bitmap.
  `afxtaskdialog.h` (from `afxwin.h`): CTaskDialog over comctl32 6's
  TaskDialogIndirect, found when it runs, so the program still starts
  on Windows 2000 and XP; there (CTaskDialog::IsSupported is FALSE)
  DoModal shows the text in a message box with the common buttons.
* The Windows 7 taskbar (MFC 10): CWinApp::SetAppID (the process's
  explicit application ID), EnableTaskbarInteraction and
  IsTaskbarInteractionEnabled; the frame's button through ITaskbarList3
  (CFrameWnd::SetProgressBarRange, SetProgressBarPosition,
  SetProgressBarState and SetTaskbarOverlayIcon, given again when the
  taskbar makes the button again); CJumpList in `afxadv.h` (tasks,
  separators, the Recent and Frequent categories and the program's own,
  leaving out what the user removed); and the recent file list adding
  to the shell's recent documents under the application ID. Before
  Windows 7 the calls do nothing; so do they without a taskbar, on the
  portable layer.
* Preview, thumbnail and search handlers (MFC 10): CDocument's
  GetAdapter (the document as `ATL::IDocument`), LoadDocumentFromStream
  and OnLoadDocumentFromStream (Serialize reads the shell's stream),
  the search chunks (InitializeSearchContent, SetChunkValue,
  BeginReadChunks, ReadNextChunkValue, FindChunk, RemoveChunk and
  ClearChunkList), GetThumbnail and OnDrawThumbnail, the rich preview's
  colors and font (m_clrRichPreviewBackColor, m_clrRichPreviewTextColor,
  m_lfRichPreviewFont and the OnRichPreview*Changed handlers) and
  OnUnloadHandler; CMFCFilterChunkValueImpl (a text or a property value
  and its key); and CMFCPreviewCtrlImpl (the preview's window, with the
  view of a CCreateContext). `atlhandler.h` has the interfaces
  IDocument, IFilterChunkValue and IPreviewCtrl; `atlhandlerimpl.h` has
  the COM handlers CPreviewHandlerImpl (IPreviewHandler,
  IPreviewHandlerVisuals, IOleWindow, IObjectWithSite),
  CThumbnailProviderImpl (IThumbnailProvider) and CSearchFilterImpl
  (IFilter; when IFilter::Init gets attributes, it gives only the chunks
  of those attributes), each with IInitializeWithStream, and the
  ATL_*_ENTRIES macros for their COM maps. The portable layer has the
  headers that they use: `propidl.h` (PROPVARIANT, PropVariantClear,
  PropVariantCopy), `filter.h`, `thumbcache.h`, `propkey.h` and the
  handler interfaces in `shobjidl.h`.
* Gestures and touch (MFC 10): CGestureConfig (the gestures that a
  window wants and blocks, with the system's defaults);
  CWnd::SetGestureConfig, GetGestureConfig and GetCurrentGestureInfo;
  the handlers OnGestureZoom (the change of the distance since the last
  message), OnGesturePan (from the last point to this one),
  OnGestureRotate, OnGestureTwoFingerTap and OnGesturePressAndTap, which
  WM_GESTURE calls with points in client coordinates; and
  RegisterTouchWindow, IsTouchWindow, OnTouchInputs and OnTouchInput for
  WM_TOUCH. A handler that gives TRUE takes the message; otherwise it
  goes to DefWindowProc. The library finds the functions in user32.dll
  when it runs, so before Windows 7 they do nothing. The portable layer
  keeps each window's configuration and touch registration. It reads
  the touch screen on X11 and Wayland and makes WM_TOUCH for a touch
  window, or else GID_BEGIN, pan, zoom, rotate, two-finger tap, press
  and tap, and GID_END, with mouse clicks for a tap (left) and a long
  press (right). A program or test sends gestures and touches with
  WinportSendGesture and WinportSendTouch, or puts fingers on the
  screen with WinportInjectTouch (`winuser.h`).
* The restart manager and application recovery (MFC 10):
  `CWinApp::m_dwRestartManagerSupportFlags` (AFX_RESTART_MANAGER_*),
  RegisterWithRestartManager (RegisterApplicationRestart and the
  recovery callback, found when the program runs, Vista and later),
  the `/RestartByRestartManager:<id>` command line, and
  CDataRecoveryHandler (`afxdatarecovery.h`, from `afxwin.h`): the
  record of the open documents kept through CDocument::OnDocumentEvent,
  autosaving at an interval, at the restart manager's WM_QUERYENDSESSION
  (ENDSESSION_CLOSEAPP) and in the recovery callback, the list of the
  run in the profile, and, in the next run, the autosaved documents
  restored as "[Recovered]" and the others reopened.
* `afxanimationcontroller.h`: the animation classes (MFC 10).
  CAnimationController keeps groups of animation objects
  (CAnimationValue, CAnimationPoint, CAnimationSize, CAnimationColor,
  CAnimationRect) whose variables take transitions (accelerate and
  decelerate, constant, cubic, discrete, instantaneous, linear, linear
  from a speed, parabolic, reversal, the two sinusoidal ones, smooth
  stop, and CCustomTransition over a CCustomInterpolator) and keyframes
  (CKeyFrame, after a transition or at an offset); AnimateGroup makes the
  group's storyboard and schedules it, and the timer plays it, painting
  the related window. The manager, storyboard, variable, timer and
  priority comparison events reach the controller's virtual functions.
  Where Windows has no Windows Animation (before Windows 7), or what it
  has does not animate (Wine's), the library's own manager, timer,
  transition library and factory take its place behind the same COM
  interfaces. Not on the portable layer yet.
* `afxlayout.h`: dynamic layout (MFC 14). CMFCDynamicLayout moves and
  sizes a window's child windows as it is resized, each by a percentage
  of the change in its size (MoveSettings, SizeSettings), not below a
  least size (by default the first one). A dialog, property page or form
  view loads the AFX_DIALOG_LAYOUT resource of its template; any window
  can call CWnd::EnableDynamicLayout and add items, by handle or ID, at
  any size. Not on 16-bit Windows.
* `afxrendertarget.h`: the Direct2D classes (MFC 10). CHwndRenderTarget,
  CDCRenderTarget and CBitmapRenderTarget over CRenderTarget (shapes,
  geometries, meshes, bitmaps, text, layers, clips, transforms); the
  resources made for a target and made again with it (CD2DSolidColorBrush,
  the gradient brushes, CD2DBitmapBrush, CD2DBitmap from a resource, a
  file or an HBITMAP through WIC, CD2DLayer, CD2DMesh) and the ones made
  from the factories (CD2DPathGeometry with CD2DGeometrySink,
  CD2DTextFormat and CD2DTextLayout from DirectWrite); the helper
  structures (CD2DPointF, CD2DRectF, CD2DEllipse, ...); and
  `_AFX_D2D_STATE` with the factories. CWnd::EnableD2DSupport turns a
  window's WM_PAINT into AFX_WM_DRAW2D with the render target, resizes
  the target with the window, and makes it again with its resources
  (AFX_WM_RECREATED2DRESOURCES) when the device goes. Direct2D is loaded
  when first wanted. Where it is not there (before Windows 7) or cannot
  make a render target (no Direct2D device, as in Wine without a GPU),
  a Direct2D the program gives with AfxSetD2DFallback takes its place
  (softgfx's SgfxD2D1CreateFactory and SgfxDWriteCreateFactory), and
  without one the window paints with GDI as before. Where the system has
  no WIC, the program's (AfxSetWICFallback, softgfx's
  SgfxWICCreateImagingFactory) decodes images; a GDI bitmap loads
  without WIC. Not on the portable
  layer yet.
* `afxcmn.h`, `afxcview.h`: the common controls (CReBarCtrl,
  CLinkCtrl, CPagerCtrl and CDragListBox among them), CImageList,
  CListView, CTreeView. CButton has the comctl32 6 and Vista messages
  (command link notes, split button parts, the shield), CSplitButton
  drops down a menu, and CNetAddressCtrl wraps shell32's network address
  control. `afxmt.h`: synchronization objects.
* The Feature Pack's base (MFC 9), so far: CWinAppEx (its settings
  under `Software\<key>\<application>\Workspace`, the window
  placement, and the context menu, keyboard, mouse, shell and tooltip
  managers), CSettingsStore and CSettingsStoreSP (numbers, strings and
  serialized arrays, lists, maps and objects in the registry),
  `afxGlobalData`, and the visual managers (classic, Office XP, Windows,
  Office 2003, VS 2005, Office 2007 in its four styles, VS 2008 and
  Windows 7) that draw the standalone controls: CMFCButton (flat or 3D,
  images for each state, check boxes and radio groups it keeps itself),
  CMFCLinkCtrl, CMFCMenuButton, CMFCColorButton and its palette,
  CMFCEditBrowseCtrl (a file, folder or custom browse button in the
  edit's frame), CMFCMaskedEdit, CMFCFontComboBox and
  CMFCSpinButtonCtrl. Then the bigger controls: CMFCListCtrl and
  CMFCHeaderCtrl (sorting by one column or several, marked in the
  header; each cell's colors and font), CMFCTabCtrl (3D, flat, OneNote,
  VS 2005 and rounded tabs, on the top or bottom, with scroll buttons
  and a close button; AFX_WM_CHANGING_ACTIVE_TAB and
  AFX_WM_CHANGE_ACTIVE_TAB to the parent), CMFCPropertyGridCtrl (groups,
  values edited in place or picked from a list, value lists, colors,
  fonts, files and folders, a description area, AFX_WM_PROPERTY_CHANGED)
  and CMFCShellTreeCtrl and CMFCShellListCtrl (the shell's namespace,
  with the system's icons; on Linux and macOS the portable layer's
  SHGetFileInfo draws them). Then the frames: CFrameWndEx,
  CMDIFrameWndEx and CMDIChildWndEx, with CMFCMenuBar (the window's menu
  moved onto a bar, Alt and F10 to open it), CMFCToolBar (RT_TOOLBAR
  resources, shared and locked images, text labels, tooltips, the
  customize chevron, user toolbars, CMFCToolBarMenuButton and
  CMFCToolBarComboBoxButton), CMFCStatusBar (panes with text, icons,
  animations and progress), and the docking manager with CDockablePane:
  panes docked on any side, resized by their dividers, put on tabs
  together (CTabbedPane), floated in a CPaneFrameWnd or, with other panes
  and dividers between them, in a CMultiPaneFrameWnd, auto-hidden on the
  frame's edge to slide out over the view, and listed on the View menu
  with commands to show and hide them. CPaneDialog puts a dialog template
  in a docking pane. Smart docking (CSmartDockingManager and its guides)
  shows markers while a pane moves, and the pane docks at the marker
  where it is dropped; without it, a pane dropped near an edge of the
  frame docks at that edge. CDockSite and CDockingPanesRow tell which
  panes are docked on each side and in each row. CPaneDivider windows
  divide the rows: the default divider of a row changes its depth, and
  the divider between two panes moves length from one pane to the
  other. CPaneContainerManager and CPaneContainer hold the panes and
  dividers of each row. CWinAppEx::SaveState
  and LoadState keep the layout of the panes in the registry
  (CDockingManager::SaveState and LoadState). An auto-hidden pane shows as a
  CMFCAutoHideButton on its side of the frame: the mouse over the button
  slides the pane out. CMFCReBar is a rebar control as a pane, with
  toolbars and other windows in its bands. A CMFCDropDownToolBarButton
  drops a CMFCDropDownToolBar down under itself when the user clicks its
  arrow, or holds the button down for m_uiShowBarDelay milliseconds. The
  command picked runs and becomes the button's command. The toolbars and
  the menu bar count each command that runs (CMFCCmdUsageCount).
  CMFCToolBar::SaveParameters writes these counts and the toolbar and
  menu options to the MFCToolBarParameters key, and LoadParameters reads
  them. CWinAppEx::SaveState and LoadState call them. With recently used menus
  on, a menu bar's menu first shows the commands used often and a
  button with two arrows (CMFCShowAllButton) that shows the whole menu.
  The rarely used commands then show in a lighter color. The menus are
  CMFCPopupMenu windows that the library draws: the command's image,
  the check, the text, the shortcut key, and an arrow for a submenu. The
  items are the buttons of a CMFCPopupMenuBar. In customize mode a menu
  of the menu bar stays open: the user drags commands into it, moves
  its items, and drags them off. A command dragged over a menu bar item
  opens that item's menu. CContextMenuManager shows its menus as
  CMFCPopupMenu windows too. LoadToolBarEx takes a
  CMFCToolBarInfo with the image resources. CMDIFrameWndEx draws MDI tabs
  over its children. While a menu of the menu bar is open, the mouse over another
  item, or Left and Right, open the next menu. A maximized MDI child puts
  its icon (CMFCToolBarSystemMenuButton) and its minimize, restore and
  close buttons (CMFCToolBarMenuButtonsButton) on the menu bar. The
  Customize window has a Commands tab (the commands by category, and All
  Commands) and a Toolbars tab (show, hide, make, rename, delete and
  reset toolbars, text labels). While it is open, the toolbars are in
  the customize mode: a click selects a button and runs nothing, and the
  mouse drags a button to another place, to another toolbar, or off the
  toolbars to remove it. A command dragged from the Commands tab goes
  onto the toolbar where it is dropped. When the application has user
  tools, a Tools tab adds, removes, renames and moves them, and sets
  their commands, arguments and folders. With a keyboard manager, a
  Keyboard tab assigns, removes and resets the frame's keys. A Menu tab
  sets the menu animation and the menu shadows. With a mouse manager, a
  Mouse tab sets the command of a double click on each view. An Options
  tab sets the full menus, the large icons and the tooltips, and resets
  the usage counts. The Feature Pack's own dialogs
  are there too: CMFCWindowsManagerDialog (the Windows dialog of
  CMDIFrameWndEx, from EnableWindowsDialog), CMFCKeyMapDialog (the keys
  of the commands, with copy and print), CMFCMousePropertyPage (the
  double-click command of each view) and CMFCImageEditorDialog (a pixel
  editor with a pen, fill, line, rectangle, ellipse and pick). CUserTool
  and CUserToolsManager (from CWinAppEx::EnableUserTools) put the user's
  tools in the menu and run them, and keep them in the registry. The
  keyboard manager keeps the frame's keys in the registry and changes
  them (UpdateAccelTable, ResetAll). Then the ribbon: CMFCRibbonBar in place of the frame's
  menu, with the application button and its menu (commands, recent
  files, buttons at the bottom), categories of panels laid out to the
  width (large elements, then small ones three to a column, shown
  smaller and then collapsed to a button that drops the panel down when
  the frame narrows), context categories, the quick access toolbar,
  elements by the tabs, minimizing to the tabs, and tooltips; its
  elements CMFCRibbonButton (with a menu or sub items, split or not),
  CMFCRibbonCheckBox, CMFCRibbonLabel, CMFCRibbonButtonsGroup,
  CMFCRibbonEdit and CMFCRibbonComboBox (real controls), CMFCRibbonFontComboBox,
  CMFCRibbonGallery (in place or dropped down, in groups, owner drawn),
  CMFCRibbonColorButton, CMFCRibbonSlider, CMFCRibbonProgressBar,
  CMFCRibbonLinkCtrl and CMFCRibbonUndoButton, all taking their state
  from the frame's update handlers; and CMFCRibbonStatusBar with
  CMFCRibbonStatusBarPane (text, icons, animations, an extended area at
  the right, the frame's prompts across it). The ribbon and its status
  bar also load from the ribbon designer's XML (LoadFromResource with an
  RT_RIBBON_XML resource, or LoadFromBuffer) and write it back
  (SaveToXMLBuffer, SaveToXMLFile). CMFCRibbonInfo reads and writes one
  document with both bars, CMFCRibbonCollector puts a ribbon and a status
  bar into it, and CMFCRibbonConstructor builds them from it. Key tips (CMFCRibbonKeyTip) show when you push and release Alt
  or F10: on the application button, the tabs and the quick access
  toolbar first, then on the commands of the tab that you choose.
  CMFCRibbonMiniToolBar shows copies of ribbon commands near the mouse,
  alone or above a context menu, and fades as the mouse moves away.
  The Customize window (CMFCRibbonCustomizeDialog with
  CMFCRibbonCustomizePropertyPage) sets the commands of the quick access
  toolbar, their order and the place of the toolbar. It opens from "More
  Commands..." on the toolbar's menu, after the frame gets
  AFX_WM_ON_RIBBON_CUSTOMIZE. CMFCRibbonKeyboardCustomizeDialog gives
  the commands new shortcut keys. Both show the commands in a
  CMFCRibbonCommandsListBox. With a visual manager that draws captions
  (CMFCVisualManagerOffice2007), the ribbon takes the frame's caption:
  it draws the frame's icon, the quick access toolbar, the title and the
  minimize, maximize and close buttons (CMFCRibbonCaptionButton). Each
  context that shows puts its name in the caption, over its tabs, in
  its color (CMFCRibbonContextCaption); a click on the name shows the
  context's category. A drag
  on the caption moves the frame, a double-click maximizes or restores
  it, and a right click opens the system menu. Then the later widgets:
  CDrawingManager (gradients, shadows, highlights and color changes),
  the color controls (CMFCColorBar, CMFCColorMenuButton,
  CMFCColorPickerCtrl and CMFCColorDialog), CMFCCaptionBar (also as a
  message bar), the desktop alert (CMFCDesktopAlertWnd and
  CMFCDesktopAlertDialog), CMFCTasksPane (pages of task groups with
  links and controls; a group opens and closes with animation), the toolbar's control buttons
  (CMFCToolBarEditBoxButton, CMFCToolBarSpinEditBoxButton,
  CMFCToolBarFontComboBox, CMFCToolBarFontSizeComboBox and
  CMFCToolBarDateTimeCtrl), the Outlook bar (CMFCOutlookBar,
  CMFCOutlookBarTabCtrl and CMFCOutlookBarPane, in the classic and the
  Office 2003 layout; in the classic layout the page buttons can slide
  when the page changes), CMFCPropertySheet and CMFCPropertyPage (pages on
  tabs, a list, a tree, an Outlook bar or OneNote tabs, with a page
  header), CTabView (views on tabs) and CVSListBox (a list to edit, with
  buttons to add, delete and move items, and their tooltips). `afxcontrolbars.h` includes
  them all.
* `afxinet.h`: the internet classes over WinINet: CInternetSession
  (OpenURL, options, cookies, the status callback), CHttpConnection and
  CHttpFile, CFtpConnection, CFtpFileFind, CGopherConnection,
  CGopherFile, CGopherLocator and CGopherFileFind, CInternetFile with
  read and write buffers, CInternetException, AfxParseURL and
  AfxParseURLEx.
* `afxisapi.h`: Internet Server API extensions and filters: CHttpServer
  with parse maps, CHttpServerContext, CHttpFilter,
  CHttpFilterContext, CHtmlStream, and the DLL's exported functions.
* `afxhtml.h`: CHtmlView (the WebBrowser control in a view: navigation,
  the browser's properties and events, IDocHostUIHandler through the
  view's On functions) and CDHtmlDialog (a dialog whose face is an HTML
  page: DHTML event maps, the element functions, the DDX_DHtml
  functions, ActiveX controls in the page and their events,
  window.external) and CMultiPageDHtmlDialog (a page's own event map,
  from BEGIN_EMBED_DHTML_EVENT_MAP and the URL map). HTML editing in
  MSHTML's design mode: CHtmlEditCtrlBase's commands, CHtmlEditCtrl,
  CHtmlEditView with its editing command map
  (BEGIN_DHTMLEDITING_CMDMAP) and CHtmlEditDoc.
  `atlcomcli.h` has the CComPtr, CComQIPtr, CComBSTR and CComVariant
  their members use.
* ATL, for COM servers and objects (`atlbase.h`, `atlcom.h`): CComModule
  (ATL 3, with an object map) and CAtlDllModuleT and CAtlExeModuleT
  (ATL 7, with OBJECT_ENTRY_AUTO), CAtlComModule; the registrar that
  runs `.rgs` scripts from REGISTRY resources, files and strings (with
  %MODULE% and replacement maps), also as IRegistrar, and per user with
  AtlSetPerUserRegistration (HKCR as `HKCU\Software\Classes`, type
  libraries with RegisterTypeLibForUser); CRegKey; CComAutoThreadModule
  and CAtlAutoThreadModule, whose threads make the objects of
  DECLARE_CLASSFACTORY_AUTO_THREAD, with CComApartment and
  CComSimpleThreadAllocator; CComGITPtr over the global interface table; CComObjectRootEx and the threading models; CComObject,
  CComObjectNoLock, CComObjectCached, CComObjectGlobal,
  CComObjectStack, CComAggObject, CComPolyObject, CComContainedObject,
  tear-offs and cached tear-offs; BEGIN_COM_MAP with the
  COM_INTERFACE_ENTRY forms (2, IID, IMPL, FUNC, TEAR_OFF,
  CACHED_TEAR_OFF, AGGREGATE, AUTOAGGREGATE, CHAIN, NOINTERFACE, the
  blind ones); the creators and the DECLARE_*AGGREGATABLE macros;
  CComClassFactory, CComClassFactory2 (licensing) and the singleton
  factory; CComCoClass with Error and CreateInstance; the
  DECLARE_REGISTRY forms and the category map; IDispatchImpl over a
  registered type library (or the module's own), ISupportErrorInfoImpl
  and AtlReportError, IProvideClassInfoImpl and
  IProvideClassInfo2Impl; IServiceProviderImpl and the service map
  (SERVICE_ENTRY, SERVICE_ENTRY_CHAIN); _ATL_DEBUG_QI, which writes each
  QueryInterface to the debugger; IConnectionPointImpl,
  IConnectionPointContainerImpl and the connection point map,
  CComDynamicUnkArray and CComUnkArray; CComEnum and CComEnumOnSTL with
  the _Copy policies, and ICollectionOnSTLImpl; IObjectWithSiteImpl and IObjectSafetyImpl.
  `atlimpl.cpp` is there, empty, for the ATL 3 programs that include it.
* ATL's windows (`atlwin.h`): CWindow and its wrappers; message maps
  (BEGIN_MSG_MAP, ALT_MSG_MAP, the MESSAGE_, COMMAND_ and NOTIFY_
  handlers and their ranges, CHAIN_MSG_MAP and its forms, the
  REFLECTED_ handlers, REFLECT_NOTIFICATIONS, FORWARD_NOTIFICATIONS,
  DEFAULT_REFLECTION_HANDLER); CWindowImpl over its own window class
  (DECLARE_WND_CLASS, DECLARE_WND_CLASS_EX) or a superclass
  (DECLARE_WND_SUPERCLASS), with the window procedure thunks of x86,
  x86-64 and arm64 (and fixed functions on WebAssembly, PowerPC and 68k),
  SubclassWindow and OnFinalMessage; the CWinTraits styles;
  CContainedWindow; CDialogImpl and CSimpleDialog.
* ATL's utilities: `atlstr.h` (CString, CStringA and CStringW for
  programs without MFC, and CAtlString for any; the same CStringT as
  MFC's, over string traits of ATL's own); `atlsimpcoll.h` (CSimpleArray,
  CSimpleValArray, CSimpleMap) and `atlcoll.h` (CAtlArray, CAtlList,
  CAtlMap, CRBMap, CRBMultiMap, CAutoPtrArray, CAutoPtrList,
  CInterfaceArray, CInterfaceList and the element traits, CElementTraits
  and CStringElementTraits among them); `atlalloc.h` (the allocators,
  CHeapPtr, CComHeapPtr, CTempBuffer, CAutoPtr, CAutoVectorPtr, CHandle,
  AtlAdd and AtlMultiply); `atlmem.h` (IAtlMemMgr, CWin32Heap,
  CComHeap, CCRTHeap, CLocalHeap, CGlobalHeap); CAtlStringMgr and
  CFixedStringT (the strings accept a string manager and keep their
  own buffers); `atlcur.h` (CComCurrency); AtlGetStringResourceImage,
  AtlCreateTargetDC, AtlDevModeW2A, AtlComPtrAssign and
  AtlComQIPtrAssign; `atlexcept.h` (CAtlException and AtlThrow,
  which throws MFC's exceptions when MFC is in use); `atlsafe.h`
  (CComSafeArray, CComSafeArrayBound); `atlfile.h` (CAtlFile,
  CAtlTemporaryFile, CAtlFileMapping); CComPtr<IDispatch>'s helpers and
  CComDispatchDriver; `atltime.h` (CTime, CTimeSpan, CFileTime,
  CFileTimeSpan); `atlcomtime.h` (COleDateTime and COleDateTimeSpan,
  which MFC's `afxdisp.h` takes from here); `atlsync.h`
  (CCriticalSection, CEvent, CMutex, CSemaphore and CMutexLock, in
  namespace ATL only, as MFC has its own of the same names); `atlenc.h`
  (Base64, UUEncode, quoted-printable, hex, BEncode, EscapeXML and
  AtlUnicodeToUTF8); `atlcrypt.h` (CCryptProv, CCryptHash and the MD5,
  SHA and HMAC hashes, CCryptKey and the derived, random, imported and
  user keys); `atlsocket.h` (CSocketAddr over getaddrinfo, and
  ZEvtSyncSocket, a stream socket with timeouts); `atlmime.h`
  (CMimeMessage, its headers, text, attachments from files and memory in
  base64, uuencoding or quoted-printable, and attached messages;
  non-ASCII headers "B" encoded); `atlsmtpconnection.h` (CSMTPConnection:
  SendMessage, SendRaw and SendSimple, "host:port" taken too);
  `atlhttp.h` (CAtlHttpClient and CAtlNavigateData: kept connections,
  bodies with a length, chunked or to the close, POST in blocks or
  chunked, redirects, a proxy, and CBasicAuthObject; no NTLM); `atlrx.h`
  (CAtlRegExp and CAtlREMatchContext, ATL's syntax with {} for match
  groups); `atlutil.h` (CUrl, AtlEscapeUrl, AtlUnescapeUrl,
  AtlCanonicalizeUrl, AtlCombineUrl, AtlGetErrorDescription, the thread
  traits, CWorkerThread and CThreadPool); `atldbcli.h` (the OLE DB
  consumer templates: CDataSource, CSession with transactions, CTable,
  CCommand with parameters and multiple results, CAccessor over
  BEGIN_COLUMN_MAP, BEGIN_ACCESSOR_MAP and BEGIN_PARAM_MAP classes with
  DEFINE_COMMAND, CDynamicAccessor, CDynamicStringAccessor,
  CManualAccessor, CNoAccessor, CRowset and CNoRowset, CDBPropSet,
  CDBPropIDSet and CDBErrorInfo); `atldb.h` (the OLE DB
  provider templates: BEGIN_PROVIDER_COLUMN_MAP and PROVIDER_COLUMN_ENTRY,
  BEGIN_PROPSET_MAP and CUtlProps, IDBInitializeImpl, IDBPropertiesImpl,
  IDBCreateSessionImpl, IOpenRowsetImpl, IDBCreateCommandImpl,
  ICommandTextImpl, ICommandPropertiesImpl, IAccessorImpl,
  IColumnsInfoImpl, IConvertTypeImpl, IRowsetImpl, IRowsetChangeImpl,
  IRowsetIdentityImpl, IRowsetInfoImpl, CRowsetImpl, and schema rowsets
  over BEGIN_SCHEMA_MAP with CSchemaRowsetImpl and the TABLES, COLUMNS and
  PROVIDER_TYPES rows); `atlsnap.h` (MMC snap-ins:
  CSnapInItemImpl with menus from SNAPINMENUID, toolbars from
  BEGIN_SNAPINTOOLBARID_MAP, commands from BEGIN_SNAPINCOMMAND_MAP,
  IComponentDataImpl, IComponentImpl, IExtendContextMenuImpl,
  IExtendPropertySheetImpl, IExtendControlbarImpl, extension snap-ins
  over BEGIN_EXTENSION_SNAPIN_NODEINFO_MAP and CSnapInPropertyPageImpl);
  `atlperf.h` (performance counters: CPerfObject
  categories with DECLARE_PERF_CATEGORY and BEGIN_COUNTER_MAP, CPerfMon
  with BEGIN_PERF_MAP, instances by number or name, CPerfLock,
  Register through Perflib or lodctr, Collect, and PERFREG_ENTRY with
  the OpenPerfMon, CollectPerfMon and ClosePerfMon exports); `atlimage.h` (CImage: DIB sections made, attached and
  drawn with BitBlt, StretchBlt, AlphaBlend, TransparentBlt, MaskBlt and
  PlgBlt, and BMP, GIF, JPEG, PNG and TIFF read and written through
  GDI+, which starts on first use; an image with an alpha channel keeps
  it unpremultiplied, as Visual C++'s does); `atlpath.h` (CPath, CPathA, CPathW and the
  ATLPath functions over shlwapi); `atlsecurity.h` (CSid and Sids, CAcl,
  CDacl, CSacl, CSecurityDesc, CSecurityAttributes, CAccessToken, and
  AtlGetDacl, AtlSetDacl, AtlGetOwnerSid and AtlSetOwnerSid); and
  CAtlServiceModuleT, a service that is also a COM server.
* ATL's controls (`atlctl.h`): CComControl and CComControlBase
  (windowed and windowless, in-place activation, drawing through
  OnDraw, ambient properties, FireOnChanged and FireOnRequestEdit,
  DoVerbProperties); IOleObjectImpl, IOleInPlaceObjectWindowlessImpl,
  IOleInPlaceActiveObjectImpl, IOleControlImpl, IViewObjectExImpl,
  IQuickActivateImpl, IDataObjectImpl, IRunnableObjectImpl,
  IPointerInactiveImpl, IPerPropertyBrowsingImpl,
  ISpecifyPropertyPagesImpl and IPropertyNotifySinkCP; CStockPropImpl
  (the stock properties the class has members for); IPropertyPageImpl and IPropertyPage2Impl;
  CComCompositeControl. The property map (BEGIN_PROP_MAP, PROP_ENTRY,
  PROP_ENTRY_EX, PROP_DATA_ENTRY, PROP_PAGE) behind IPersistStreamInitImpl,
  IPersistStorageImpl and IPersistPropertyBagImpl, in ATL's stream
  format.
* ATL's event sinks (`atlcom.h`): IDispEventImpl (the handlers' types
  from the type library) and IDispEventSimpleImpl (from _ATL_FUNC_INFO),
  BEGIN_SINK_MAP with SINK_ENTRY, SINK_ENTRY_EX and SINK_ENTRY_INFO,
  AtlAdviseSinkMap. Handlers are named `&CMyDlg::OnClick`; with
  clang-retro's compiler also by plain name, as Visual C++ 6 code does.
* ATL's control host (`atlhost.h`, `atliface.h`): the AtlAxWin window
  classes (and AtlAxWinLic, and the versioned names, AtlAxWin71 to
  AtlAxWin140), which make a control from a CLSID, a ProgID, a URL (the
  WebBrowser control) or MSHTML: text; IAxWinHostWindow and
  IAxWinAmbientDispatch; CAxWindow and CAxWindow2; AtlAxCreateControl
  and its forms, AtlAxAttachControl, AtlAxGetHost and AtlAxGetControl;
  AtlAxDialogBox, AtlAxCreateDialog and CAxDialogImpl, which turn a
  dialog's ActiveX items into host windows and give them their DLGINIT
  state; CWindow::GetDlgControl and GetDlgHost.

## WTL

WTL (the Windows Template Library, under the MS-PL) builds on this ATL.
It is not part of this repository: `tools/fetch-wtl.sh [dir]` downloads
WTL 10.01 from NuGet, checks it against a pinned SHA-256, and puts its
headers in `dir/include` (`build/wtl/include` by default). WTL wants
what Visual C++ gives it:

* `-fms-compatibility` (WTL uses `__if_exists` and Visual C++'s array
  rules). On a MinGW target, stock clang then stops defining `__GNUC__`,
  which MinGW-w64's headers need, so add `-fgnuc-version=4.2.1` too.
  WTL programs are built with both:
  `-fms-compatibility -fgnuc-version=4.2.1`.
* `_MSC_VER` of at least 1400 while `atlapp.h` is read, and only then:
  defined for the whole program, it would change what libc++ and the C
  headers do. `tests/wtltest.cpp` shows the way:
  `#define _MSC_VER 1400`, `#include <atlapp.h>`, `#undef _MSC_VER`.
* `WINVER` and `_WIN32_WINNT` 0x0501 and `_WIN32_IE` 0x0600 or more.
* `atlstr.h` included before WTL's headers, for the CString overloads.

On Linux and macOS, WTL builds with `-fms-compatibility
-fms-compatibility-version=19.29`, and `res2cpp.py` needs WTL's include
directory (`-I build/wtl/include`) for resources that include its
headers. A dialog template WTL builds in memory (CIndirectDialogImpl)
writes its text as `WCHAR`, which is 32 bits there; the dialog functions
read such a template too.

What WTL needs from ATL is here: `_ATL_VER` is 0x0800 (ATL 8, Visual
C++ 2005, unless a program defines another), `ATL::Checked` (the
`_s` string functions, made to throw as ATL's do, in `atlchecked.h`),
ATLVERIFY, ATLENSURE and ATLTRY, the trace categories (CTraceCategory,
`atlTraceUI` and the others), `_AtlWinModule` in `atlbase.h`,
`_DialogSplitHelper`, and `atlhost.h` from `atlwin.h` (define
`_ATL_NO_HOSTING` to leave it out), as in ATL.
