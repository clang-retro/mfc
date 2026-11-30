// mmc.cpp - the functions a snap-in's property pages call (mmc.h):
// MMCPropertyChangeNotify, MMCFreeNotifyHandle, MMCPropertyHelp and
// MMCPropPageCallback, over the handles the port's console makes.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <windows.h>
#include <mmc.h>

namespace {

HWND g_helpWindow;

const WINPORT_MMC_NOTIFY* Handle(LONG_PTR h) {
  const WINPORT_MMC_NOTIFY* p = (const WINPORT_MMC_NOTIFY*)h;
  if (!p || p->cbSize != sizeof(WINPORT_MMC_NOTIFY) || !IsWindow(p->hwnd)) return NULL;
  return p;
}

}  // namespace

extern "C" {

void WINAPI WinportMMCSetHelpWindow(HWND hwnd) { g_helpWindow = hwnd; }

// The page is on its own thread in Windows' console; here it is on the
// console's, and the message reaches it after the page's handler.
HRESULT WINAPI MMCPropertyChangeNotify(LONG_PTR lNotifyHandle, LPARAM param) {
  const WINPORT_MMC_NOTIFY* p = Handle(lNotifyHandle);
  if (!p) return E_INVALIDARG;
  static UINT msg = RegisterWindowMessageW(WINPORT_MMC_PROPERTY_CHANGE);
  return PostMessageW(p->hwnd, msg, (WPARAM)lNotifyHandle, param) ? S_OK : E_FAIL;
}

HRESULT WINAPI MMCFreeNotifyHandle(LONG_PTR lNotifyHandle) {
  const WINPORT_MMC_NOTIFY* p = Handle(lNotifyHandle);
  if (!p) return E_INVALIDARG;
  static UINT msg = RegisterWindowMessageW(WINPORT_MMC_FREE_NOTIFY);
  return PostMessageW(p->hwnd, msg, (WPARAM)lNotifyHandle, 0) ? S_OK : E_FAIL;
}

HRESULT WINAPI MMCPropertyHelp(LPOLESTR pszHelpTopic) {
  if (!g_helpWindow || !IsWindow(g_helpWindow)) return E_FAIL;
  static UINT msg = RegisterWindowMessageW(WINPORT_MMC_PROPERTY_HELP);
  SendMessageW(g_helpWindow, msg, 0, (LPARAM)pszHelpTopic);
  return S_OK;
}

// Windows' console readies MFC's module state for a page here; the
// port's pages need nothing.
HRESULT WINAPI MMCPropPageCallback(void* /*vpsp*/) { return S_OK; }

}  // extern "C"
