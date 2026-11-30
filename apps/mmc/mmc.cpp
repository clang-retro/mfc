// mmc.cpp - the management console: a frame with the scope tree on the
// left, the result list on the right, the snap-ins' toolbars above them
// and a status bar, over the node manager in console.cpp. It hosts the
// snap-ins registered under HKLM\Software\Microsoft\MMC\SnapIns and saves
// the console in a file of its own.
//
//   mmc [file]
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "console.h"

#include <commdlg.h>
#include <shellapi.h>
#include <windowsx.h>
#include <string>
#include <vector>

CComModule _Module;

namespace {

enum {
  ID_FILE_NEW = 100,
  ID_FILE_OPEN,
  ID_FILE_SAVE,
  ID_FILE_SAVEAS,
  ID_FILE_SNAPINS,
  ID_FILE_EXIT,
  ID_VIEW_LARGE = 200,
  ID_VIEW_SMALL,
  ID_VIEW_LIST,
  ID_VIEW_DETAIL,
  ID_HELP_ABOUT = 300,
  ID_ACTION_FIRST = 0x1000,  // the target's context menu, in order
  IDC_TREE = 10,
  IDC_LIST,
  IDC_TOOLBARS,
  IDC_STATUS,
  IDC_AVAILABLE = 20,
  IDC_ADDED,
  IDC_ADD,
  IDC_REMOVE,
};

const WCHAR kFrameClass[] = L"ClangRetroMMC";
const WCHAR kTitle[] = L"Management Console";
const int kToolbarHeight = 28;

struct Frame {
  HWND hwnd = nullptr, tree = nullptr, list = nullptr, toolbars = nullptr, status = nullptr;
  HMENU action = nullptr;
  mmc::Console console;
  std::wstring path;
  int split = 220;  // the tree's width
  bool dragging = false;
  std::vector<mmc::MenuItem> actionItems;
  mmc::Console::Target actionTarget;
};

Frame* g_frame;

void UpdateTitle(Frame* f) {
  std::wstring t = kTitle;
  if (!f->path.empty()) {
    size_t slash = f->path.find_last_of(L"\\/");
    t = f->path.substr(slash == std::wstring::npos ? 0 : slash + 1) + L" - " + t;
  }
  SetWindowTextW(f->hwnd, t.c_str());
}

void Layout(Frame* f) {
  RECT rc;
  GetClientRect(f->hwnd, &rc);
  SendMessageW(f->status, WM_SIZE, 0, 0);
  RECT rs;
  GetWindowRect(f->status, &rs);
  int sh = rs.bottom - rs.top;
  int top = kToolbarHeight, h = rc.bottom - top - sh;
  if (h < 0) h = 0;
  MoveWindow(f->toolbars, 0, 0, rc.right, kToolbarHeight, TRUE);
  MoveWindow(f->tree, 0, top, f->split, h, TRUE);
  MoveWindow(f->list, f->split + 4, top, rc.right - f->split - 4, h, TRUE);
  f->console.LayoutToolbars();
}

bool AskSave(Frame* f);

bool SaveAs(Frame* f) {
  WCHAR sz[MAX_PATH] = L"Console1.msc";
  OPENFILENAMEW ofn = {};
  ofn.lStructSize = sizeof(ofn);
  ofn.hwndOwner = f->hwnd;
  ofn.lpstrFilter = L"Console files (*.msc)\0*.msc\0All files\0*.*\0";
  ofn.lpstrFile = sz;
  ofn.nMaxFile = MAX_PATH;
  ofn.lpstrDefExt = L"msc";
  ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
  if (!GetSaveFileNameW(&ofn)) return false;
  if (FAILED(f->console.Save(sz))) {
    MessageBoxW(f->hwnd, L"The console could not be saved.", kTitle, MB_ICONERROR);
    return false;
  }
  f->path = sz;
  UpdateTitle(f);
  return true;
}

bool Save(Frame* f) {
  if (f->path.empty()) return SaveAs(f);
  if (FAILED(f->console.Save(f->path.c_str()))) {
    MessageBoxW(f->hwnd, L"The console could not be saved.", kTitle, MB_ICONERROR);
    return false;
  }
  return true;
}

bool AskSave(Frame* f) {
  if (!f->console.Dirty() || f->console.Snapins().empty()) return true;
  int r = MessageBoxW(f->hwnd, L"Save the console settings?", kTitle, MB_YESNOCANCEL | MB_ICONQUESTION);
  if (r == IDCANCEL) return false;
  return r == IDNO || Save(f);
}

void Open(Frame* f, LPCWSTR path) {
  HRESULT hr = f->console.Load(path);
  if (FAILED(hr)) {
    MessageBoxW(f->hwnd, L"The file is not a console file.", kTitle, MB_ICONERROR);
    return;
  }
  if (hr == S_FALSE)
    MessageBoxW(f->hwnd, L"Some of the console's snap-ins are no longer registered.", kTitle, MB_ICONWARNING);
  f->path = path;
  UpdateTitle(f);
}

// ---------------------------------------------------------------------
// Add/Remove Snap-in: the registered stand-alone snap-ins and the ones
// the console has, in a dialog made in memory.

struct DlgBuilder {
  std::vector<WORD> w;
  void Align() {
    if (w.size() % 2) w.push_back(0);
  }
  void Str(LPCWSTR s) {
    for (; *s; s++) w.push_back((WORD)*s);
    w.push_back(0);
  }
  void Item(DWORD style, short x, short y, short cx, short cy, WORD id, WORD cls, LPCWSTR text) {
    Align();
    DLGITEMTEMPLATE t = {(DWORD)(style | WS_CHILD | WS_VISIBLE), 0, x, y, cx, cy, id};
    const WORD* p = (const WORD*)&t;
    w.insert(w.end(), p, p + sizeof(t) / sizeof(WORD));
    w.push_back(0xFFFF);
    w.push_back(cls);
    Str(text);
    w.push_back(0);
  }
};

INT_PTR CALLBACK SnapinsProc(HWND hDlg, UINT msg, WPARAM wp, LPARAM lp) {
  Frame* f = g_frame;
  static std::vector<mmc::Console::Registered> s_reg;
  auto fill = [&]() {
    HWND added = GetDlgItem(hDlg, IDC_ADDED);
    SendMessageW(added, LB_RESETCONTENT, 0, 0);
    for (auto& s : f->console.Snapins()) {
      if (s->extension) continue;
      int i = (int)SendMessageW(added, LB_ADDSTRING, 0, (LPARAM)s->name.c_str());
      SendMessageW(added, LB_SETITEMDATA, i, (LPARAM)s.get());
    }
  };
  switch (msg) {
    case WM_INITDIALOG: {
      s_reg = mmc::Console::RegisteredSnapins();
      HWND avail = GetDlgItem(hDlg, IDC_AVAILABLE);
      for (size_t i = 0; i < s_reg.size(); i++) {
        if (!s_reg[i].standalone) continue;
        int n = (int)SendMessageW(avail, LB_ADDSTRING, 0, (LPARAM)s_reg[i].name.c_str());
        SendMessageW(avail, LB_SETITEMDATA, n, (LPARAM)i);
      }
      fill();
      return TRUE;
    }
    case WM_COMMAND:
      switch (LOWORD(wp)) {
        case IDC_ADD: {
          HWND avail = GetDlgItem(hDlg, IDC_AVAILABLE);
          int n = (int)SendMessageW(avail, LB_GETCURSEL, 0, 0);
          if (n < 0) return TRUE;
          size_t i = (size_t)SendMessageW(avail, LB_GETITEMDATA, n, 0);
          if (i < s_reg.size() && FAILED(f->console.AddSnapin(s_reg[i].clsid)))
            MessageBoxW(hDlg, L"The snap-in could not be loaded.", kTitle, MB_ICONERROR);
          fill();
          return TRUE;
        }
        case IDC_REMOVE: {
          HWND added = GetDlgItem(hDlg, IDC_ADDED);
          int n = (int)SendMessageW(added, LB_GETCURSEL, 0, 0);
          if (n < 0) return TRUE;
          f->console.RemoveSnapin((mmc::Snapin*)SendMessageW(added, LB_GETITEMDATA, n, 0));
          fill();
          return TRUE;
        }
        case IDC_AVAILABLE:
          if (HIWORD(wp) == LBN_DBLCLK) SendMessageW(hDlg, WM_COMMAND, IDC_ADD, 0);
          return TRUE;
        case IDOK:
        case IDCANCEL: EndDialog(hDlg, LOWORD(wp)); return TRUE;
      }
      break;
  }
  (void)lp;
  return FALSE;
}

void Snapins(Frame* f) {
  DlgBuilder b;
  DLGTEMPLATE t = {WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | DS_SETFONT | DS_CENTER, 0, 7, 0, 0, 300, 170};
  const WORD* p = (const WORD*)&t;
  b.w.insert(b.w.end(), p, p + sizeof(t) / sizeof(WORD));
  b.w.push_back(0);  // no menu
  b.w.push_back(0);  // the dialog class
  b.Str(L"Add or Remove Snap-ins");
  b.w.push_back(8);
  b.Str(L"MS Shell Dlg");
  b.Item(SS_LEFT, 7, 7, 120, 10, 0xFFFF, 0x0082, L"&Available snap-ins:");
  b.Item(LBS_NOTIFY | WS_BORDER | WS_VSCROLL | WS_TABSTOP, 7, 19, 120, 120, IDC_AVAILABLE, 0x0083, L"");
  b.Item(BS_PUSHBUTTON | WS_TABSTOP, 133, 50, 34, 14, IDC_ADD, 0x0080, L"&Add >");
  b.Item(BS_PUSHBUTTON | WS_TABSTOP, 133, 70, 34, 14, IDC_REMOVE, 0x0080, L"< &Remove");
  b.Item(SS_LEFT, 173, 7, 120, 10, 0xFFFF, 0x0082, L"&Selected snap-ins:");
  b.Item(LBS_NOTIFY | WS_BORDER | WS_VSCROLL | WS_TABSTOP, 173, 19, 120, 120, IDC_ADDED, 0x0083, L"");
  b.Item(BS_DEFPUSHBUTTON | WS_TABSTOP, 243, 149, 50, 14, IDOK, 0x0080, L"OK");
  b.Align();
  DialogBoxIndirectParamW(GetModuleHandleW(NULL), (LPCDLGTEMPLATEW)b.w.data(), f->hwnd, SnapinsProc, 0);
}

// ---------------------------------------------------------------------
// The Action menu: the target's context menu, made as it opens.

void FillAction(Frame* f) {
  HMENU m = f->action;
  while (GetMenuItemCount(m) > 0) DeleteMenu(m, 0, MF_BYPOSITION);
  f->actionTarget = f->console.Current();
  f->actionItems = f->console.MenuItems(f->actionTarget);
  for (size_t i = 0; i < f->actionItems.size(); i++) {
    const mmc::MenuItem& it = f->actionItems[i];
    if (it.fFlags & MF_SEPARATOR) {
      AppendMenuW(m, MF_SEPARATOR, 0, NULL);
      continue;
    }
    AppendMenuW(m, MF_STRING | (it.fFlags & (MF_GRAYED | MF_DISABLED | MF_CHECKED)), ID_ACTION_FIRST + i,
                it.name.c_str());
  }
  if (f->actionItems.empty()) AppendMenuW(m, MF_STRING | MF_GRAYED, 0, L"(No actions)");
}

void RunVerb(Frame* f, MMC_CONSOLE_VERB v) { f->console.RunVerb(f->console.Current(), v); }

LRESULT CALLBACK FrameProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  Frame* f = g_frame;
  LRESULT lr = 0;
  if (f && f->console.Main() && f->console.OnMessage(msg, wp, lp, &lr)) return lr;
  switch (msg) {
    case WM_CREATE: {
      f->hwnd = hwnd;
      f->toolbars = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, 0, 0, hwnd,
                                    (HMENU)(INT_PTR)IDC_TOOLBARS, NULL, NULL);
      f->tree = CreateWindowExW(WS_EX_CLIENTEDGE, WC_TREEVIEWW, L"",
                                WS_CHILD | WS_VISIBLE | WS_TABSTOP | TVS_HASBUTTONS | TVS_HASLINES | TVS_LINESATROOT |
                                    TVS_SHOWSELALWAYS | TVS_EDITLABELS,
                                0, 0, 0, 0, hwnd, (HMENU)(INT_PTR)IDC_TREE, NULL, NULL);
      f->list = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                                WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SHOWSELALWAYS | LVS_EDITLABELS,
                                0, 0, 0, 0, hwnd, (HMENU)(INT_PTR)IDC_LIST, NULL, NULL);
      f->status = CreateWindowExW(0, STATUSCLASSNAMEW, L"", WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, 0, 0, 0, 0, hwnd,
                                  (HMENU)(INT_PTR)IDC_STATUS, NULL, NULL);
      f->console.Attach(hwnd, f->tree, f->list, f->toolbars, f->status);
      f->console.Select(f->console.Root());
      return 0;
    }
    case WM_SIZE: Layout(f); return 0;
    case WM_LBUTTONDOWN:
      if (GET_X_LPARAM(lp) >= f->split && GET_X_LPARAM(lp) < f->split + 4) {
        f->dragging = true;
        SetCapture(hwnd);
      }
      return 0;
    case WM_MOUSEMOVE:
      if (f->dragging) {
        RECT rc;
        GetClientRect(hwnd, &rc);
        int x = GET_X_LPARAM(lp);
        f->split = x < 60 ? 60 : x > rc.right - 60 ? rc.right - 60 : x;
        Layout(f);
      }
      return 0;
    case WM_LBUTTONUP:
      if (f->dragging) {
        f->dragging = false;
        ReleaseCapture();
      }
      return 0;
    case WM_SETCURSOR:
      if (LOWORD(lp) == HTCLIENT) {
        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(hwnd, &pt);
        if (pt.x >= f->split && pt.x < f->split + 4 && pt.y > kToolbarHeight) {
          SetCursor(LoadCursor(NULL, IDC_SIZEWE));
          return TRUE;
        }
      }
      break;
    case WM_NOTIFY: {
      NMHDR* pnm = (NMHDR*)lp;
      if (f->console.OnNotify(pnm, &lr)) return lr;
      if (pnm->code == NM_CLICK || pnm->code == TBN_DROPDOWN) break;
      // A snap-in toolbar's button: its WM_COMMAND comes below.
      break;
    }
    case WM_INITMENUPOPUP:
      if ((HMENU)wp == f->action) FillAction(f);
      if (HMENU view = GetSubMenu(GetMenu(hwnd), 2); (HMENU)wp == view) {
        LONG mode = f->console.ViewMode();
        CheckMenuRadioItem(view, ID_VIEW_LARGE, ID_VIEW_DETAIL,
                           mode == MMCLV_VIEWSTYLE_ICON        ? ID_VIEW_LARGE
                           : mode == MMCLV_VIEWSTYLE_SMALLICON ? ID_VIEW_SMALL
                           : mode == MMCLV_VIEWSTYLE_LIST      ? ID_VIEW_LIST
                                                               : ID_VIEW_DETAIL,
                           MF_BYCOMMAND);
      }
      return 0;
    case WM_COMMAND: {
      UINT id = LOWORD(wp);
      // A button of a snap-in's toolbar.
      if (lp) {
        for (mmc::ToolbarSite* t : f->console.AttachedToolbars())
          if (t->m_hwnd == (HWND)lp) {
            f->console.ToolbarCommand(t, (int)id);
            return 0;
          }
      }
      if (id >= ID_ACTION_FIRST && id < ID_ACTION_FIRST + f->actionItems.size()) {
        f->console.MenuCommand(f->actionTarget, f->actionItems[id - ID_ACTION_FIRST]);
        return 0;
      }
      switch (id) {
        case ID_FILE_NEW:
          if (AskSave(f)) {
            f->console.Select(f->console.Root());
            f->console.RemoveAll();
            f->path.clear();
            UpdateTitle(f);
          }
          return 0;
        case ID_FILE_OPEN: {
          if (!AskSave(f)) return 0;
          WCHAR sz[MAX_PATH] = L"";
          OPENFILENAMEW ofn = {};
          ofn.lStructSize = sizeof(ofn);
          ofn.hwndOwner = hwnd;
          ofn.lpstrFilter = L"Console files (*.msc)\0*.msc\0All files\0*.*\0";
          ofn.lpstrFile = sz;
          ofn.nMaxFile = MAX_PATH;
          ofn.Flags = OFN_FILEMUSTEXIST;
          if (GetOpenFileNameW(&ofn)) Open(f, sz);
          return 0;
        }
        case ID_FILE_SAVE: Save(f); return 0;
        case ID_FILE_SAVEAS: SaveAs(f); return 0;
        case ID_FILE_SNAPINS: Snapins(f); return 0;
        case ID_FILE_EXIT: SendMessageW(hwnd, WM_CLOSE, 0, 0); return 0;
        case ID_VIEW_LARGE: f->console.SetViewMode(MMCLV_VIEWSTYLE_ICON); return 0;
        case ID_VIEW_SMALL: f->console.SetViewMode(MMCLV_VIEWSTYLE_SMALLICON); return 0;
        case ID_VIEW_LIST: f->console.SetViewMode(MMCLV_VIEWSTYLE_LIST); return 0;
        case ID_VIEW_DETAIL: f->console.SetViewMode(MMCLV_VIEWSTYLE_REPORT); return 0;
        case ID_HELP_ABOUT:
          MessageBoxW(hwnd, L"Management Console\nPart of clang-retro MFC.", kTitle, MB_ICONINFORMATION);
          return 0;
        case 'D': RunVerb(f, MMC_VERB_DELETE); return 0;
        case 'R': RunVerb(f, MMC_VERB_REFRESH); return 0;
        case 'P': RunVerb(f, MMC_VERB_PROPERTIES); return 0;
        case 'N': RunVerb(f, MMC_VERB_RENAME); return 0;
      }
      break;
    }
    case WM_CLOSE:
      if (AskSave(f)) DestroyWindow(hwnd);
      return 0;
    case WM_DESTROY:
      f->console.Select(f->console.Root());
      f->console.RemoveAll();
      f->console.Detach();
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcW(hwnd, msg, wp, lp);
}

HMENU MakeMenu(Frame* f) {
  HMENU bar = CreateMenu();
  HMENU file = CreatePopupMenu();
  AppendMenuW(file, MF_STRING, ID_FILE_NEW, L"&New\tCtrl+N");
  AppendMenuW(file, MF_STRING, ID_FILE_OPEN, L"&Open...\tCtrl+O");
  AppendMenuW(file, MF_STRING, ID_FILE_SAVE, L"&Save\tCtrl+S");
  AppendMenuW(file, MF_STRING, ID_FILE_SAVEAS, L"Save &As...");
  AppendMenuW(file, MF_SEPARATOR, 0, NULL);
  AppendMenuW(file, MF_STRING, ID_FILE_SNAPINS, L"Add/Remove Snap-&in...\tCtrl+M");
  AppendMenuW(file, MF_SEPARATOR, 0, NULL);
  AppendMenuW(file, MF_STRING, ID_FILE_EXIT, L"E&xit");
  AppendMenuW(bar, MF_POPUP, (UINT_PTR)file, L"&File");
  f->action = CreatePopupMenu();
  AppendMenuW(bar, MF_POPUP, (UINT_PTR)f->action, L"&Action");
  HMENU view = CreatePopupMenu();
  AppendMenuW(view, MF_STRING, ID_VIEW_LARGE, L"Lar&ge Icons");
  AppendMenuW(view, MF_STRING, ID_VIEW_SMALL, L"S&mall Icons");
  AppendMenuW(view, MF_STRING, ID_VIEW_LIST, L"&List");
  AppendMenuW(view, MF_STRING, ID_VIEW_DETAIL, L"&Detail");
  AppendMenuW(bar, MF_POPUP, (UINT_PTR)view, L"&View");
  HMENU help = CreatePopupMenu();
  AppendMenuW(help, MF_STRING, ID_HELP_ABOUT, L"&About Management Console");
  AppendMenuW(bar, MF_POPUP, (UINT_PTR)help, L"&Help");
  return bar;
}

}  // namespace

extern "C" int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nShow) {
  if (FAILED(CoInitialize(NULL))) return 1;
  _Module.Init(NULL, hInst);
  INITCOMMONCONTROLSEX icc = {sizeof(icc), ICC_TREEVIEW_CLASSES | ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES};
  InitCommonControlsEx(&icc);
  static Frame frame;
  g_frame = &frame;
  WNDCLASSW wc = {};
  wc.lpfnWndProc = FrameProc;
  wc.hInstance = hInst;
  wc.hCursor = LoadCursor(NULL, IDC_ARROW);
  wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
  wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
  wc.lpszClassName = kFrameClass;
  RegisterClassW(&wc);
  HWND hwnd = CreateWindowExW(0, kFrameClass, kTitle, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 760, 520,
                              NULL, MakeMenu(&frame), hInst, NULL);
  if (!hwnd) return 1;
  ACCEL accels[] = {
      {FVIRTKEY | FCONTROL, 'N', ID_FILE_NEW},     {FVIRTKEY | FCONTROL, 'O', ID_FILE_OPEN},
      {FVIRTKEY | FCONTROL, 'S', ID_FILE_SAVE},    {FVIRTKEY | FCONTROL, 'M', ID_FILE_SNAPINS},
      {FVIRTKEY, VK_DELETE, 'D'},                  {FVIRTKEY, VK_F5, 'R'},
      {FVIRTKEY | FALT, VK_RETURN, 'P'},           {FVIRTKEY, VK_F2, 'N'},
  };
  HACCEL hAccel = CreateAcceleratorTableW(accels, sizeof(accels) / sizeof(accels[0]));
  // A file named on the command line.
  int argc = 0;
  LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
  if (argv && argc > 1) Open(&frame, argv[1]);
  if (argv) LocalFree(argv);
  UpdateTitle(&frame);
  ShowWindow(hwnd, nShow);
  UpdateWindow(hwnd);
  MSG msg;
  while (GetMessageW(&msg, NULL, 0, 0) > 0) {
    HWND active = GetActiveWindow();
    // A property sheet's own keys first.
    if (active && active != hwnd && PropSheet_GetCurrentPageHwnd(active) && PropSheet_IsDialogMessage(active, &msg)) {
      if (!PropSheet_GetCurrentPageHwnd(active)) DestroyWindow(active);
      continue;
    }
    if (TranslateAcceleratorW(hwnd, hAccel, &msg)) continue;
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  DestroyAcceleratorTable(hAccel);
  _Module.Term();
  CoUninitialize();
  return (int)msg.wParam;
}
