// user_gesture.cpp - gestures and touch input (Windows 7): each window's
// gesture configuration, the touch windows, and the handles that
// WM_GESTURE and WM_TOUCH carry. A backend sends a gesture or touch
// points with WinportSendGesture and WinportSendTouch.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "user.h"

#include <map>
#include <mutex>
#include <vector>

using namespace winport;

namespace {

// The wants and blocks of a window's gestures, by gesture ID.
struct GestureState {
  DWORD want[GID_PRESSANDTAP + 1];
  DWORD block[GID_PRESSANDTAP + 1];
  GestureState() {
    // The defaults of Windows: all but rotate, and single-finger pan.
    for (int i = 0; i <= GID_PRESSANDTAP; i++) want[i] = GC_ALLGESTURES, block[i] = 0;
    want[GID_PAN] = GC_PAN | GC_PAN_WITH_SINGLE_FINGER_VERTICALLY | GC_PAN_WITH_SINGLE_FINGER_HORIZONTALLY |
                    GC_PAN_WITH_GUTTER | GC_PAN_WITH_INERTIA;
    want[GID_ROTATE] = 0;
    block[GID_ROTATE] = GC_ROTATE;
  }
};

std::recursive_mutex g_lock;
std::map<HWND, GestureState> g_gestures;
std::map<HWND, ULONG> g_touchWindows;
std::map<UINT_PTR, GESTUREINFO> g_gestureHandles;
std::map<UINT_PTR, std::vector<TOUCHINPUT>> g_touchHandles;
UINT_PTR g_nextHandle = 0x1000;

// The state of a live window, made on first use; NULL for a dead one.
GestureState* StateOf(HWND hWnd) {
  if (!IsWindow(hWnd)) return NULL;
  return &g_gestures[hWnd];
}

}  // namespace

namespace winport {

void ForgetWindowGestures(HWND hWnd) {
  std::lock_guard<std::recursive_mutex> g(g_lock);
  g_gestures.erase(hWnd);
  g_touchWindows.erase(hWnd);
}

}  // namespace winport

extern "C" {

BOOL WINAPI SetGestureConfig(HWND hWnd, DWORD, UINT cIDs, PGESTURECONFIG pConfig, UINT cbSize) {
  std::lock_guard<std::recursive_mutex> g(g_lock);
  GestureState* p = StateOf(hWnd);
  if (p == NULL || pConfig == NULL || cbSize != sizeof(GESTURECONFIG)) {
    SetLastError(ERROR_INVALID_PARAMETER);
    return FALSE;
  }
  for (UINT i = 0; i < cIDs; i++) {
    DWORD id = pConfig[i].dwID;
    if (id == 0) {
      // ID 0: every gesture.
      for (int j = GID_ZOOM; j <= GID_PRESSANDTAP; j++) p->want[j] = pConfig[i].dwWant, p->block[j] = pConfig[i].dwBlock;
    } else if (id >= GID_ZOOM && id <= GID_PRESSANDTAP) {
      p->want[id] = pConfig[i].dwWant;
      p->block[id] = pConfig[i].dwBlock;
    }
  }
  return TRUE;
}

BOOL WINAPI GetGestureConfig(HWND hWnd, DWORD, DWORD, PUINT pcIDs, PGESTURECONFIG pConfig, UINT cbSize) {
  std::lock_guard<std::recursive_mutex> g(g_lock);
  GestureState* p = StateOf(hWnd);
  if (p == NULL || pcIDs == NULL || pConfig == NULL || cbSize != sizeof(GESTURECONFIG)) {
    SetLastError(ERROR_INVALID_PARAMETER);
    return FALSE;
  }
  for (UINT i = 0; i < *pcIDs; i++) {
    DWORD id = pConfig[i].dwID;
    if (id < GID_ZOOM || id > GID_PRESSANDTAP) continue;
    pConfig[i].dwWant = p->want[id];
    pConfig[i].dwBlock = p->block[id];
  }
  return TRUE;
}

BOOL WINAPI GetGestureInfo(HGESTUREINFO hInfo, PGESTUREINFO pInfo) {
  std::lock_guard<std::recursive_mutex> g(g_lock);
  auto it = g_gestureHandles.find((UINT_PTR)hInfo);
  if (it == g_gestureHandles.end() || pInfo == NULL || pInfo->cbSize != sizeof(GESTUREINFO)) {
    SetLastError(ERROR_INVALID_HANDLE);
    return FALSE;
  }
  *pInfo = it->second;
  return TRUE;
}

BOOL WINAPI GetGestureExtraArgs(HGESTUREINFO hInfo, UINT, PBYTE) {
  std::lock_guard<std::recursive_mutex> g(g_lock);
  return g_gestureHandles.count((UINT_PTR)hInfo) != 0;
}

BOOL WINAPI CloseGestureInfoHandle(HGESTUREINFO hInfo) {
  std::lock_guard<std::recursive_mutex> g(g_lock);
  return g_gestureHandles.erase((UINT_PTR)hInfo) != 0;
}

BOOL WINAPI RegisterTouchWindow(HWND hWnd, ULONG ulFlags) {
  std::lock_guard<std::recursive_mutex> g(g_lock);
  if (!IsWindow(hWnd)) return FALSE;
  g_touchWindows[hWnd] = ulFlags;
  return TRUE;
}

BOOL WINAPI UnregisterTouchWindow(HWND hWnd) {
  std::lock_guard<std::recursive_mutex> g(g_lock);
  return g_touchWindows.erase(hWnd) != 0;
}

BOOL WINAPI IsTouchWindow(HWND hWnd, PULONG pulFlags) {
  std::lock_guard<std::recursive_mutex> g(g_lock);
  auto it = g_touchWindows.find(hWnd);
  if (it == g_touchWindows.end() || !IsWindow(hWnd)) return FALSE;
  if (pulFlags != NULL) *pulFlags = it->second;
  return TRUE;
}

BOOL WINAPI GetTouchInputInfo(HTOUCHINPUT hInput, UINT cInputs, PTOUCHINPUT pInputs, int cbSize) {
  std::lock_guard<std::recursive_mutex> g(g_lock);
  auto it = g_touchHandles.find((UINT_PTR)hInput);
  if (it == g_touchHandles.end() || pInputs == NULL || cbSize != (int)sizeof(TOUCHINPUT)) {
    SetLastError(ERROR_INVALID_HANDLE);
    return FALSE;
  }
  for (UINT i = 0; i < cInputs && i < it->second.size(); i++) pInputs[i] = it->second[i];
  return TRUE;
}

BOOL WINAPI CloseTouchInputHandle(HTOUCHINPUT hInput) {
  std::lock_guard<std::recursive_mutex> g(g_lock);
  return g_touchHandles.erase((UINT_PTR)hInput) != 0;
}

LRESULT WINAPI WinportSendGesture(HWND hWnd, const GESTUREINFO* pInfo) {
  if (pInfo == NULL || !IsWindow(hWnd)) return 0;
  UINT_PTR handle;
  {
    std::lock_guard<std::recursive_mutex> g(g_lock);
    // A gesture the window does not want is not sent; begin and end are.
    GestureState* p = StateOf(hWnd);
    DWORD id = pInfo->dwID;
    if (id >= GID_ZOOM && id <= GID_PRESSANDTAP && (p->want[id] & GC_ALLGESTURES) == 0) return 0;
    handle = g_nextHandle++;
    GESTUREINFO info = *pInfo;
    info.cbSize = sizeof(GESTUREINFO);
    info.hwndTarget = hWnd;
    g_gestureHandles[handle] = info;
  }
  LRESULT lResult = SendMessageW(hWnd, WM_GESTURE, pInfo->dwID, (LPARAM)handle);
  // A window that does not close the handle leaves it to DefWindowProc;
  // nothing here passes it on, so it goes now.
  CloseGestureInfoHandle((HGESTUREINFO)handle);
  return lResult;
}

LRESULT WINAPI WinportSendTouch(HWND hWnd, const TOUCHINPUT* pInputs, UINT cInputs) {
  if (pInputs == NULL || cInputs == 0 || !IsTouchWindow(hWnd, NULL)) return 0;
  UINT_PTR handle;
  {
    std::lock_guard<std::recursive_mutex> g(g_lock);
    handle = g_nextHandle++;
    g_touchHandles[handle].assign(pInputs, pInputs + cInputs);
  }
  LRESULT lResult = SendMessageW(hWnd, WM_TOUCH, MAKEWPARAM(cInputs, 0), (LPARAM)handle);
  CloseTouchInputHandle((HTOUCHINPUT)handle);
  return lResult;
}

}  // extern "C"
