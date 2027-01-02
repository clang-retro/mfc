// user_touch.cpp - touch points from a touch screen, as Windows 7 turns
// them into messages.
//
// A touch starts a session on its top-level window, which lasts until the
// last finger leaves the screen. When the window under the first finger
// (or one of its parents) is a touch window (RegisterTouchWindow), each
// point goes to it as WM_TOUCH. Otherwise the points become gestures for
// the window under the first finger: GID_BEGIN, then a pan with one or
// two fingers, a zoom, a rotation, a two-finger tap or a press and tap,
// then GID_END. A short tap becomes a left click, a long press a right
// click, and a one-finger drag where the window does not take the pan
// gesture becomes a mouse drag.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "user.h"

#include <math.h>

#include <map>
#include <vector>

using namespace winport;

namespace {

const int kSlop = 5;               // pixels a finger moves before it drags
const int kZoomSlop = 8;           // pixels the fingers' distance changes before a zoom
const double kRotateSlop = 0.15;   // radians the fingers turn before a rotation
const DWORD kTapTime = 500;        // ms: a tap is shorter
const DWORD kHoldTime = 1000;      // ms: a press this long is a right click
const DWORD kPressFirst = 150;     // ms: press and tap holds one finger this much first
const DWORD kMouseDrag = 0xFFFF;   // the session drags the mouse
const DWORD kFinished = 0xFFFE;    // the session's gesture has ended
const double kPi = 3.14159265358979323846;

// One finger on the screen, in screen coordinates.
struct Contact {
  DWORD id;
  POINT pt, start;
  DWORD downTime;
  bool primary;
};

// The fingers on one top-level window, from the first down to the last up.
struct TouchSession {
  HWND top = NULL;
  HWND target = NULL;       // the touch window, or the window under the first finger
  bool touchMode = false;   // WM_TOUCH rather than gestures
  std::vector<Contact> contacts;
  DWORD gesture = 0;        // the gesture going on, a kMouseDrag or kFinished, or 0
  bool multi = false;       // two fingers were down
  bool moved = false;       // a finger went past the slop
  double d0 = 0, a0 = 0;    // the two fingers' distance and angle at the start
  POINT c0 = {0, 0};        // and their center
  DWORD secondDown = 0;     // when the second finger came down
};

/// @return the sessions, made on first use and never destroyed (see
/// Tables in user_gesture.cpp).
std::map<HWND, TouchSession>& Sessions() {
  static std::map<HWND, TouchSession>* p = new std::map<HWND, TouchSession>;
  return *p;
}

/// @return the distance between two points.
double Distance(POINT a, POINT b) { return hypot((double)(b.x - a.x), (double)(b.y - a.y)); }

/// @return the angle of the line from a to b, in radians, counterclockwise
/// on the screen.
double Angle(POINT a, POINT b) { return atan2((double)(a.y - b.y), (double)(b.x - a.x)); }

/// @return the point halfway between two points.
POINT Center(POINT a, POINT b) { return POINT{(a.x + b.x) / 2, (a.y + b.y) / 2}; }

/// Sends the session's target one gesture message.
/// @param s       the session.
/// @param dwID    the GID_ value.
/// @param dwFlags GF_BEGIN, GF_END or 0.
/// @param pt      the gesture's place, in screen coordinates.
/// @param ullArgs the gesture's argument.
void Send(TouchSession& s, DWORD dwID, DWORD dwFlags, POINT pt, ULONGLONG ullArgs) {
  GESTUREINFO gi;
  memset(&gi, 0, sizeof(gi));
  gi.cbSize = sizeof(gi);
  gi.dwFlags = dwFlags;
  gi.dwID = dwID;
  gi.ptsLocation.x = (SHORT)pt.x;
  gi.ptsLocation.y = (SHORT)pt.y;
  gi.dwSequenceID = GetTickCount();
  gi.ullArguments = ullArgs;
  WinportSendGesture(s.target, &gi);
}

/// Sends a mouse message at a screen point, as a mouse on the top-level
/// window would.
/// @param s   the session.
/// @param msg the WM_ mouse message.
/// @param pt  the point, in screen coordinates.
void Mouse(TouchSession& s, UINT msg, POINT pt) {
  Window* top = GetWindow(s.top);
  if (top == NULL) return;
  WPARAM keys = msg == WM_LBUTTONDOWN || msg == WM_MOUSEMOVE ? MK_LBUTTON : msg == WM_RBUTTONDOWN ? MK_RBUTTON : 0;
  if (s.gesture != kMouseDrag && msg == WM_MOUSEMOVE) keys = 0;
  MouseInput(top, msg, pt.x - top->rect.left, pt.y - top->rect.top, keys);
}

/// The argument and place of the two-finger gesture going on.
/// @param s      the session, with two fingers down.
/// @param pArgs  receives the argument.
/// @return the place, in screen coordinates.
POINT TwoFingerArgs(const TouchSession& s, ULONGLONG* pArgs) {
  POINT a = s.contacts[0].pt, b = s.contacts[1].pt;
  double d = Distance(a, b);
  if (s.gesture == GID_ROTATE) {
    double angle = Angle(a, b) - s.a0;
    while (angle > kPi) angle -= 2 * kPi;
    while (angle < -kPi) angle += 2 * kPi;
    *pArgs = GID_ROTATE_ANGLE_TO_ARGUMENT(angle);
  } else {
    *pArgs = (ULONGLONG)(d + 0.5);
  }
  return Center(a, b);
}

/// Ends the gesture going on, if any, with GF_END.
void EndGesture(TouchSession& s) {
  if (s.gesture == GID_PAN && s.contacts.size() == 1) {
    Send(s, GID_PAN, GF_END, s.contacts[0].pt, 0);
  } else if ((s.gesture == GID_PAN || s.gesture == GID_ZOOM || s.gesture == GID_ROTATE) && s.contacts.size() >= 2) {
    ULONGLONG args;
    POINT pt = TwoFingerArgs(s, &args);
    Send(s, s.gesture, GF_END, pt, args);
  } else if (s.gesture == kMouseDrag && !s.contacts.empty()) {
    Mouse(s, WM_LBUTTONUP, s.contacts[0].pt);
  }
  s.gesture = kFinished;
}

/// A finger moved: pans, zooms, rotates or drags the mouse.
void OnMove(TouchSession& s) {
  if (s.gesture == kFinished) return;
  if (s.contacts.size() == 1 && !s.multi) {
    Contact& c = s.contacts[0];
    if (s.gesture == 0 && Distance(c.start, c.pt) > kSlop) {
      s.moved = true;
      if (GestureWanted(s.target, GID_PAN)) {
        s.gesture = GID_PAN;
        Send(s, GID_PAN, GF_BEGIN, c.pt, 0);
      } else {
        s.gesture = kMouseDrag;
        Mouse(s, WM_LBUTTONDOWN, c.start);
        Mouse(s, WM_MOUSEMOVE, c.pt);
      }
    } else if (s.gesture == GID_PAN) {
      Send(s, GID_PAN, 0, c.pt, 0);
    } else if (s.gesture == kMouseDrag) {
      Mouse(s, WM_MOUSEMOVE, c.pt);
    }
    return;
  }
  if (s.contacts.size() < 2) return;
  POINT a = s.contacts[0].pt, b = s.contacts[1].pt;
  if (s.gesture == 0) {
    double d = Distance(a, b);
    double turn = fabs(Angle(a, b) - s.a0);
    if (turn > kPi) turn = 2 * kPi - turn;
    DWORD id = 0;
    if (fabs(d - s.d0) > kZoomSlop && GestureWanted(s.target, GID_ZOOM))
      id = GID_ZOOM;
    else if (turn > kRotateSlop && GestureWanted(s.target, GID_ROTATE))
      id = GID_ROTATE;
    else if (Distance(Center(a, b), s.c0) > kSlop && GestureWanted(s.target, GID_PAN))
      id = GID_PAN;
    if (id == 0) return;
    s.moved = true;
    s.gesture = id;
    ULONGLONG args;
    POINT pt = TwoFingerArgs(s, &args);
    Send(s, id, GF_BEGIN, pt, args);
    return;
  }
  if (s.gesture == GID_PAN || s.gesture == GID_ZOOM || s.gesture == GID_ROTATE) {
    ULONGLONG args;
    POINT pt = TwoFingerArgs(s, &args);
    Send(s, s.gesture, 0, pt, args);
  }
}

/// A second finger came down: the two-finger gestures measure from here.
void OnSecondDown(TouchSession& s) {
  // A one-finger pan goes on with two fingers; a mouse drag ends.
  if (s.gesture == kMouseDrag) EndGesture(s);
  s.multi = true;
  s.secondDown = s.contacts[1].downTime;
  s.d0 = Distance(s.contacts[0].pt, s.contacts[1].pt);
  s.a0 = Angle(s.contacts[0].pt, s.contacts[1].pt);
  s.c0 = Center(s.contacts[0].pt, s.contacts[1].pt);
}

/// A finger is about to leave the screen: taps, clicks, and the ends of
/// the gestures.
/// @param s     the session, with the finger still in it.
/// @param index the finger's index in s.contacts.
void OnUp(TouchSession& s, size_t index) {
  DWORD now = GetTickCount();
  if (s.contacts.size() == 2 && s.gesture == 0 && !s.moved && now - s.secondDown < kTapTime) {
    const Contact& first = s.contacts[0];
    const Contact& second = s.contacts[1];
    if (index == 1 && second.downTime - first.downTime >= kPressFirst) {
      // Press and tap: the argument is the tap's offset from the press.
      if (GestureWanted(s.target, GID_PRESSANDTAP))
        Send(s, GID_PRESSANDTAP, GF_BEGIN | GF_END, first.pt,
             (ULONGLONG)(DWORD)MAKELONG((SHORT)(second.pt.x - first.pt.x), (SHORT)(second.pt.y - first.pt.y)));
    } else if (GestureWanted(s.target, GID_TWOFINGERTAP)) {
      Send(s, GID_TWOFINGERTAP, GF_BEGIN | GF_END, Center(first.pt, second.pt),
           (ULONGLONG)(Distance(first.pt, second.pt) + 0.5));
    }
    s.gesture = kFinished;
    return;
  }
  if (s.contacts.size() == 2 && s.gesture != kFinished) {
    EndGesture(s);
    return;
  }
  if (s.contacts.size() != 1) return;
  const Contact& c = s.contacts[0];
  if (s.gesture == 0 && !s.multi && !s.moved) {
    // A tap clicks; a long press clicks the right button.
    bool right = now - c.downTime >= kHoldTime;
    Mouse(s, WM_MOUSEMOVE, c.pt);
    Mouse(s, right ? WM_RBUTTONDOWN : WM_LBUTTONDOWN, c.pt);
    Mouse(s, right ? WM_RBUTTONUP : WM_LBUTTONUP, c.pt);
  } else if (s.gesture != kFinished) {
    EndGesture(s);
  }
}

/// Sends a touch window every finger of its session, with the one that
/// changed carrying its event.
void SendTouch(TouchSession& s, DWORD id, DWORD flags) {
  std::vector<TOUCHINPUT> inputs;
  DWORD now = GetTickCount();
  for (const Contact& c : s.contacts) {
    TOUCHINPUT ti;
    memset(&ti, 0, sizeof(ti));
    ti.x = c.pt.x * 100;
    ti.y = c.pt.y * 100;
    ti.dwID = c.id;
    ti.dwFlags = (c.id == id ? flags : TOUCHEVENTF_MOVE) | TOUCHEVENTF_INRANGE | (c.primary ? TOUCHEVENTF_PRIMARY : 0);
    if (c.id == id && (flags & TOUCHEVENTF_UP)) ti.dwFlags &= ~TOUCHEVENTF_INRANGE;
    ti.dwTime = now;
    inputs.push_back(ti);
  }
  if (!inputs.empty()) WinportSendTouch(s.target, inputs.data(), (UINT)inputs.size());
}

/// @return the session that has the finger dwID, or NULL.
TouchSession* SessionOf(DWORD dwID) {
  for (auto& it : Sessions())
    for (const Contact& c : it.second.contacts)
      if (c.id == dwID) return &it.second;
  return NULL;
}

/// Starts a session on a top-level window for a finger at a screen point.
TouchSession& StartSession(HWND hTop, POINT pt) {
  TouchSession& s = Sessions()[hTop];
  s = TouchSession();
  s.top = hTop;
  HWND hTarget = WindowFromPoint(pt);
  if (hTarget == NULL || GetAncestor(hTarget, GA_ROOT) != hTop) hTarget = hTop;
  s.target = hTarget;
  for (HWND h = hTarget; h != NULL; h = h == hTop ? NULL : GetAncestor(h, GA_PARENT)) {
    if (IsTouchWindow(h, NULL)) {
      s.touchMode = true;
      s.target = h;
      break;
    }
  }
  if (!s.touchMode) {
    GESTURENOTIFYSTRUCT gns;
    memset(&gns, 0, sizeof(gns));
    gns.cbSize = sizeof(gns);
    gns.hwndTarget = s.target;
    gns.ptsLocation.x = (SHORT)pt.x;
    gns.ptsLocation.y = (SHORT)pt.y;
    SendMessageW(s.target, WM_GESTURENOTIFY, 0, (LPARAM)&gns);
    Send(s, GID_BEGIN, GF_BEGIN, pt, 0);
  }
  return s;
}

/// Takes one touch point at a screen position.
/// @param hTop    the top-level window under a finger that comes down.
/// @param dwID    the finger.
/// @param pt      the point, in screen coordinates.
/// @param dwFlags TOUCHEVENTF_DOWN, TOUCHEVENTF_MOVE or TOUCHEVENTF_UP.
void TouchAt(HWND hTop, DWORD dwID, POINT pt, DWORD dwFlags) {
  TouchSession* ps = SessionOf(dwID);
  if (dwFlags & TOUCHEVENTF_DOWN) {
    if (ps != NULL) return;  // already down
    auto it = Sessions().find(hTop);
    ps = it != Sessions().end() && !it->second.contacts.empty() ? &it->second : &StartSession(hTop, pt);
    TouchSession& s = *ps;
    Contact c = {dwID, pt, pt, GetTickCount(), s.contacts.empty()};
    s.contacts.push_back(c);
    if (s.touchMode)
      SendTouch(s, dwID, TOUCHEVENTF_DOWN);
    else if (s.contacts.size() == 2)
      OnSecondDown(s);
    return;
  }
  if (ps == NULL) return;
  TouchSession& s = *ps;
  size_t index = 0;
  while (s.contacts[index].id != dwID) index++;
  if (dwFlags & TOUCHEVENTF_MOVE) {
    if (s.contacts[index].pt.x == pt.x && s.contacts[index].pt.y == pt.y) return;
    s.contacts[index].pt = pt;
    if (s.touchMode)
      SendTouch(s, dwID, TOUCHEVENTF_MOVE);
    else
      OnMove(s);
    return;
  }
  if (dwFlags & TOUCHEVENTF_UP) {
    s.contacts[index].pt = pt;
    if (s.touchMode)
      SendTouch(s, dwID, TOUCHEVENTF_UP);
    else
      OnUp(s, index);
    s.contacts.erase(s.contacts.begin() + index);
    if (s.contacts.empty()) {
      if (!s.touchMode && IsWindow(s.target)) Send(s, GID_END, GF_END, pt, 0);
      Sessions().erase(s.top);
    }
  }
}

}  // namespace

namespace winport {

void TouchInput(Window* top, DWORD id, int x, int y, DWORD flags) {
  if (!GetWindow(top->hwnd)) return;
  POINT pt = {top->rect.left + x, top->rect.top + y};
  TouchAt(top->hwnd, id, pt, flags);
}

}  // namespace winport

extern "C" {

BOOL WINAPI WinportInjectTouch(DWORD dwID, int x, int y, DWORD dwFlags) {
  POINT pt = {x, y};
  HWND hTop = NULL;
  if (dwFlags & TOUCHEVENTF_DOWN) {
    HWND h = WindowFromPoint(pt);
    hTop = h != NULL ? GetAncestor(h, GA_ROOT) : NULL;
    if (hTop == NULL) return FALSE;
  } else if (SessionOf(dwID) == NULL) {
    return FALSE;
  }
  TouchAt(hTop, dwID, pt, dwFlags);
  return TRUE;
}

}  // extern "C"
