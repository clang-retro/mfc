// audio_haiku.cpp - sound on Haiku through the Media Kit. A BSoundPlayer
// plays to the system mixer, which takes any rate and channel count. A
// BMediaRecorder records from the default audio input; the frames it
// gives are changed here to the rate and channels that were asked for.
// The Media Kit calls both from threads of its own; a ring between them
// and the layer's writes and reads lets those block the way the other
// devices do.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#if defined(__HAIKU__)
#include "audio_hk.h"

#include <Beep.h>
#include <MediaDefs.h>
#include <MediaNode.h>
#include <MediaRecorder.h>
#include <MediaRoster.h>
#include <SoundPlayer.h>

#include <string.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <vector>

namespace winport {
namespace audio {
namespace hk {

struct Stream {
  bool capture = false;
  int rate = 0, channels = 1;
  BSoundPlayer* player = nullptr;
  BMediaRecorder* recorder = nullptr;
  std::mutex lock;
  std::condition_variable changed;
  std::deque<int16_t> ring;
  size_t ringLimit = 0;  // samples
  size_t lastBuffer = 0; // frames of sound in the buffer the mixer has now
  bool paused = false, closing = false;
  // The capture converter: where it is between two input frames, and
  // the last input frame (at the output's channels).
  double pos = 0;
  std::vector<double> last;
  bool haveLast = false;
};

namespace {

// Output: fills a buffer that the mixer asks for from the ring, and with
// silence for what the ring does not have.
void PlayBuffer(void* cookie, void* buffer, size_t size, const media_raw_audio_format& format) {
  Stream* s = (Stream*)cookie;
  int16_t* out = (int16_t*)buffer;
  size_t samples = size / sizeof(int16_t);
  std::lock_guard<std::mutex> g(s->lock);
  size_t n = 0;
  if (!s->paused && !s->closing) {
    n = std::min(samples, s->ring.size());
    n -= n % s->channels;
    for (size_t k = 0; k < n; k++) {
      out[k] = s->ring.front();
      s->ring.pop_front();
    }
  }
  memset(out + n, 0, (samples - n) * sizeof(int16_t));
  s->lastBuffer = n / s->channels;
  s->changed.notify_all();
}

// One input sample as a number from -1 to 1.
double Sample(const void* data, size_t i, uint32 type) {
  switch (type) {
    case media_raw_audio_format::B_AUDIO_FLOAT: return ((const float*)data)[i];
    case media_raw_audio_format::B_AUDIO_DOUBLE: return ((const double*)data)[i];
    case media_raw_audio_format::B_AUDIO_INT: return ((const int32*)data)[i] / 2147483648.0;
    case media_raw_audio_format::B_AUDIO_SHORT: return ((const int16*)data)[i] / 32768.0;
    case media_raw_audio_format::B_AUDIO_CHAR: return ((const int8*)data)[i] / 128.0;
    case media_raw_audio_format::B_AUDIO_UCHAR: return (((const uint8*)data)[i] - 128) / 128.0;
  }
  return 0;
}

// The size of one input sample, or 0 for a type the converter does not
// read.
size_t SampleSize(uint32 type) {
  switch (type) {
    case media_raw_audio_format::B_AUDIO_FLOAT: return 4;
    case media_raw_audio_format::B_AUDIO_DOUBLE: return 8;
    case media_raw_audio_format::B_AUDIO_INT: return 4;
    case media_raw_audio_format::B_AUDIO_SHORT: return 2;
    case media_raw_audio_format::B_AUDIO_CHAR:
    case media_raw_audio_format::B_AUDIO_UCHAR: return 1;
  }
  return 0;
}

// A sample from -1 to 1 as a 16-bit one.
int16_t ToShort(double v) {
  v *= 32767.0;
  if (v > 32767) v = 32767;
  if (v < -32768) v = -32768;
  return (int16_t)(v < 0 ? v - 0.5 : v + 0.5);
}

// Input: changes a buffer from the recorder to the rate and channels of
// the stream (linear steps between frames) and puts it in the ring.
void RecordBuffer(void* cookie, bigtime_t, void* data, size_t size, const media_format& format) {
  Stream* s = (Stream*)cookie;
  const media_raw_audio_format& raw = format.u.raw_audio;
  size_t each = SampleSize(raw.format);
  int inChannels = (int)raw.channel_count;
  if (each == 0 || inChannels <= 0 || raw.frame_rate <= 0) return;
  size_t frames = size / (each * inChannels);
  double step = raw.frame_rate / s->rate;
  std::lock_guard<std::mutex> g(s->lock);
  if (s->closing) return;
  std::vector<double> cur(s->channels);
  for (size_t f = 0; f < frames; f++) {
    // This input frame at the stream's channels: mono is the mean, and
    // stereo from mono is the one channel twice.
    for (int c = 0; c < s->channels; c++) {
      double v = 0;
      if (s->channels == 1) {
        for (int k = 0; k < inChannels; k++) v += Sample(data, f * inChannels + k, raw.format);
        v /= inChannels;
      } else {
        v = Sample(data, f * inChannels + std::min(c, inChannels - 1), raw.format);
      }
      cur[c] = v;
    }
    if (!s->haveLast) {
      s->last = cur;
      s->haveLast = true;
      s->pos = 0;
    }
    // The output frames between the last input frame and this one.
    while (s->pos < 1) {
      for (int c = 0; c < s->channels; c++)
        s->ring.push_back(ToShort(s->last[c] + (cur[c] - s->last[c]) * s->pos));
      s->pos += step;
    }
    s->pos -= 1;
    s->last = cur;
  }
  // Keep at most a second; a reader that falls behind loses the oldest.
  while (s->ring.size() > s->ringLimit) s->ring.pop_front();
  s->changed.notify_all();
}

// Connects a recorder to the default audio input.
bool ConnectInput(BMediaRecorder* r) {
  BMediaRoster* roster = BMediaRoster::Roster();
  if (roster == nullptr) return false;
  media_node node;
  if (roster->GetAudioInput(&node) != B_OK) return false;
  media_format format;
  format.type = B_MEDIA_RAW_AUDIO;
  format.u.raw_audio = media_raw_audio_format::wildcard;
  r->SetAcceptedFormat(format);
  bool ok = r->Connect(node, nullptr, &format) == B_OK;
  roster->ReleaseNode(node);
  return ok;
}

}  // namespace

// Opens and closes a stream once to see whether the device is there.
bool Available(bool capture) {
  static int known[2] = {-1, -1};
  int& k = known[capture ? 1 : 0];
  if (k < 0) {
    Stream* s = Open(capture, 8000, 1);
    k = s != nullptr;
    if (s) Close(s);
  }
  return k == 1;
}

// Opens a player on the system mixer or a recorder on the default input.
Stream* Open(bool capture, int rate, int channels) {
  if (rate <= 0 || channels < 1 || channels > 2) return nullptr;
  Stream* s = new Stream;
  s->capture = capture;
  s->rate = rate;
  s->channels = channels;
  if (capture) {
    s->ringLimit = (size_t)rate * channels;
    s->recorder = new BMediaRecorder("winport capture", B_MEDIA_RAW_AUDIO);
    if (s->recorder->InitCheck() != B_OK || s->recorder->SetHooks(RecordBuffer, nullptr, s) != B_OK ||
        !ConnectInput(s->recorder) || s->recorder->Start() != B_OK) {
      delete s->recorder;
      delete s;
      return nullptr;
    }
    return s;
  }
  // 20 ms buffers, and a ring of three of them, as on macOS.
  size_t bufferFrames = (size_t)std::max(64, rate / 50);
  s->ringLimit = bufferFrames * 3 * channels;
  media_raw_audio_format format = media_raw_audio_format::wildcard;
  format.frame_rate = (float)rate;
  format.channel_count = (uint32)channels;
  format.format = media_raw_audio_format::B_AUDIO_SHORT;
  format.byte_order = B_MEDIA_HOST_ENDIAN;
  format.buffer_size = bufferFrames * channels * sizeof(int16_t);
  s->player = new BSoundPlayer(&format, "winport", PlayBuffer, nullptr, s);
  if (s->player->InitCheck() != B_OK || s->player->Start() != B_OK) {
    delete s->player;
    delete s;
    return nullptr;
  }
  s->player->SetHasData(true);
  return s;
}

// Puts the frames in the ring, and waits while the ring is full.
bool Write(Stream* s, const int16_t* frames, size_t n) {
  size_t samples = n * s->channels, done = 0;
  std::unique_lock<std::mutex> g(s->lock);
  while (done < samples) {
    s->changed.wait(g, [&] { return s->ring.size() < s->ringLimit || s->closing; });
    if (s->closing) return false;
    while (done < samples && s->ring.size() < s->ringLimit) s->ring.push_back(frames[done++]);
  }
  return true;
}

// Takes frames from the ring, and waits until there are enough. It
// waits at most twice the time the frames take, and then gives what is
// there: an input that sends nothing does not block the reader.
size_t Read(Stream* s, int16_t* frames, size_t n) {
  size_t samples = n * s->channels;
  std::unique_lock<std::mutex> g(s->lock);
  auto most = std::chrono::milliseconds(std::max<long>(100, (long)(n * 2000 / (size_t)s->rate)));
  s->changed.wait_for(g, most, [&] { return s->ring.size() >= samples || s->closing; });
  size_t got = std::min(samples, s->ring.size());
  got -= got % s->channels;
  for (size_t k = 0; k < got; k++) {
    frames[k] = s->ring.front();
    s->ring.pop_front();
  }
  return got / s->channels;
}

// Frames that wait in the ring, in the mixer's buffer and in its latency.
size_t Delay(Stream* s) {
  std::lock_guard<std::mutex> g(s->lock);
  if (s->capture) return s->ring.size() / s->channels;
  size_t latency = (size_t)(s->player->Latency() * s->rate / 1000000);
  size_t queued = s->ring.size() / s->channels + s->lastBuffer;
  return queued ? queued + latency : 0;
}

// Stops or starts taking frames from the ring; the mixer gets silence.
void Pause(Stream* s, bool on) {
  std::lock_guard<std::mutex> g(s->lock);
  s->paused = on;
  s->changed.notify_all();
}

// Throws away the frames in the ring.
void Drop(Stream* s) {
  std::lock_guard<std::mutex> g(s->lock);
  s->ring.clear();
  s->lastBuffer = 0;
  s->changed.notify_all();
}

// Stops the player or the recorder and frees the stream.
void Close(Stream* s) {
  {
    std::lock_guard<std::mutex> g(s->lock);
    s->closing = true;
    s->changed.notify_all();
  }
  if (s->player) {
    s->player->Stop();
    delete s->player;
  }
  if (s->recorder) {
    s->recorder->Stop();
    s->recorder->Disconnect();
    delete s->recorder;
  }
  delete s;
}

// Plays the system beep.
void Beep() { beep(); }

}  // namespace hk
}  // namespace audio
}  // namespace winport

#endif
