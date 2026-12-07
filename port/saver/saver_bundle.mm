// saver_bundle.mm - the principal class of a Mac OS X .saver bundle: a
// ScreenSaverView that runs the screen saver of a Windows program in it
// (see port/src/saver_host.h). tools/build-sdk-samples.py compiles it
// once for each screen saver, with:
//
//   WINPORT_SAVER_CLASS  the name of the class, which must be different
//                        for each screen saver (System Preferences loads
//                        all of them in one process)
//
// One screen saver runs in a process. With more than one screen, the
// screen saver engine makes one view for each screen: the screen saver
// draws in the first view that starts, and the other views stay black.
// When that view stops, the screen saver moves to another view that runs.
//
// On macOS 10.15 and later, the screen saver engine loads the bundle into
// legacyScreenSaver, a process of its own. On macOS 14 and later, that
// process does not call stopAnimation when the screen saver stops, it
// does not stop, and it makes a new view each time that the screen saver
// starts. Thus:
//
// - A view that starts takes the screen saver from a view that is not in
//   a visible window (see Shows).
// - When the engine sends com.apple.screensaver.willstop, and the process
//   is legacyScreenSaver and has no preview view, the process stops
//   (exit). The engine starts it again the next time.
//
// It uses only the API of Mac OS X 10.0, and it is built without ARC.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#import <AppKit/AppKit.h>
#import <ScreenSaver/ScreenSaver.h>

#include <stdlib.h>

#include "../src/saver_host.h"

#ifndef WINPORT_SAVER_CLASS
#error "define WINPORT_SAVER_CLASS"
#endif

@interface WINPORT_SAVER_CLASS : ScreenSaverView
@end

// The views that animate, in the order they started, and the one that
// has the screen saver.
static const int kMaxViews = 16;
static WINPORT_SAVER_CLASS* g_views[kMaxViews];
static int g_count;
static WINPORT_SAVER_CLASS* g_attached;

// Whether the process is legacyScreenSaver of macOS 10.15 and later (and
// not the ScreenSaverEngine or System Preferences of older versions).
static BOOL InLegacyHost() {
  NSString* ident = [[NSBundle mainBundle] bundleIdentifier];
  return ident && [ident rangeOfString:@"legacyScreenSaver"].location != NSNotFound;
}

// Whether the view v is in a window that is on the screen.
static BOOL Shows(NSView* v) {
  NSWindow* w = [v window];
  return w != nil && [w isVisible];
}

// Removes a view from the views that animate.
static void Forget(WINPORT_SAVER_CLASS* v) {
  for (int i = 0; i < g_count; i++)
    if (g_views[i] == v) {
      for (int j = i + 1; j < g_count; j++) g_views[j - 1] = g_views[j];
      g_count--;
      return;
    }
}

@implementation WINPORT_SAVER_CLASS

// The number of views of this process that are previews (in the Screen
// Saver panel of System Preferences or System Settings).
static int g_previews;

// initWithFrame:isPreview: sets a frame rate of 60 frames a second. In
// legacyScreenSaver, the first view starts to observe the notification
// com.apple.screensaver.willstop (see engineWillStop:).
- (id)initWithFrame:(NSRect)frame isPreview:(BOOL)isPreview {
  self = [super initWithFrame:frame isPreview:isPreview];
  if (!self) return nil;
  [self setAnimationTimeInterval:1.0 / 60.0];
  if (isPreview) g_previews++;
  static BOOL observing;
  if (!observing && InLegacyHost()) {
    observing = YES;
    [[NSDistributedNotificationCenter defaultCenter] addObserver:[self class]
                                                        selector:@selector(engineWillStop:)
                                                            name:@"com.apple.screensaver.willstop"
                                                          object:nil];
  }
  return self;
}

// engineWillStop: stops legacyScreenSaver when the screen saver stops,
// because the process does not stop the views itself. A process that
// shows a preview continues.
+ (void)engineWillStop:(NSNotification*)note {
  (void)note;
  if (g_previews == 0) exit(0);
}

// attach puts the screen saver in this view, and starts it the first time.
- (void)attach {
  NSSize size = [self bounds].size;
  g_attached = self;
  if (WinportSaverRunning()) {
    WinportSaverMove(self, (int)size.width, (int)size.height);
    return;
  }
  NSString* exe = [[[NSBundle bundleForClass:[self class]] executablePath] lastPathComponent];
  NSString* program = [exe stringByAppendingString:@".scr"];
  WinportSaverStart(self, (int)size.width, (int)size.height, [program cString]);
}

// detach takes the screen saver out of this view, and gives it to the
// next view that animates.
- (void)detach {
  if (g_attached != self) return;
  WinportSaverDetach();
  g_attached = nil;
  if (g_count > 0) [g_views[0] attach];
}

// startAnimation starts the animation, and gives the screen saver to this
// view when no other view has it.
- (void)startAnimation {
  [super startAnimation];
  Forget(self);
  if (g_count < kMaxViews) g_views[g_count++] = self;
  if (g_attached && g_attached != self && !Shows(g_attached)) [self takeOver];
  if (!g_attached) [self attach];
}

// takeOver takes the screen saver from the view that has it, which is
// not on the screen: on macOS 14 and later, that view did not get
// stopAnimation.
- (void)takeOver {
  WINPORT_SAVER_CLASS* old = g_attached;
  Forget(old);
  WinportSaverDetach();
  g_attached = nil;
  [self attach];
}

// stopAnimation stops the animation, and takes the screen saver out of
// this view.
- (void)stopAnimation {
  [super stopAnimation];
  Forget(self);
  [self detach];
}

// animateOneFrame runs the screen saver for one frame.
- (void)animateOneFrame {
  if (g_attached && g_attached != self && Shows(self) && !Shows(g_attached)) [self takeOver];
  if (g_attached == self) WinportSaverFrame();
}

// setFrameSize: gives the screen saver the new size of the view.
- (void)setFrameSize:(NSSize)size {
  [super setFrameSize:size];
  if (g_attached == self) WinportSaverMove(self, (int)size.width, (int)size.height);
}

// drawRect: paints the view black. The screen saver draws in a subview.
- (void)drawRect:(NSRect)rect {
  [[NSColor blackColor] set];
  NSRectFill(rect);
}

// isOpaque tells AppKit that the view paints all of its area.
- (BOOL)isOpaque {
  return YES;
}

// hasConfigureSheet: the settings dialog of the screen saver is not
// available in System Preferences.
- (BOOL)hasConfigureSheet {
  return NO;
}

// dealloc takes the screen saver out of the view before it goes.
- (void)dealloc {
  if ([self isPreview]) g_previews--;
  Forget(self);
  [self detach];
  [super dealloc];
}

@end
