// audio_hk.h - sound on Haiku through the Media Kit (BSoundPlayer and
// BMediaRecorder), kept apart from the Windows headers so that the
// system's and the layer's types never meet. The interface is the one of
// audio_ca.h.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef _WINPORT_AUDIO_HK_H
#define _WINPORT_AUDIO_HK_H

#include <stddef.h>
#include <stdint.h>

namespace winport {
namespace audio {
namespace hk {

struct Stream;
// Whether the media server has a device that way.
bool Available(bool capture);
// Opens the system mixer (capture false) or the default audio input
// (capture true) for 16-bit frames at rate and channels.
Stream* Open(bool capture, int rate, int channels);
// Queues n frames to play, and waits until there is room for them.
bool Write(Stream* s, const int16_t* frames, size_t n);
// Waits for n frames from the input and gives them; fewer when closing.
size_t Read(Stream* s, int16_t* frames, size_t n);
// Frames written and not yet heard (or captured and not yet read).
size_t Delay(Stream* s);
void Pause(Stream* s, bool on);
// Throws away the frames that wait.
void Drop(Stream* s);
void Close(Stream* s);
// The system beep (the "Beep" sound event).
void Beep();

}  // namespace hk
}  // namespace audio
}  // namespace winport

#endif
