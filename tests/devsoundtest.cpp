// devsoundtest.cpp - plays a tone on the real sound device and records
// from it, for a machine that has a sound card (the other tests use the
// loopback device). The test passes when waveOut plays the tone in the
// time it takes, the position moves, and waveIn gives the buffers back.
// A host that records the machine's output (QEMU's WAV audio driver)
// can also look for the tone there.
//
// With the argument "--play-only", the test does not record: Haiku in
// QEMU gets no frames from the input of the emulated sound card, and a
// recording there stops the card's output too.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <windows.h>
#include <mmsystem.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include <vector>

static int g_failures = 0;
static bool g_playOnly = false;
#define CHECK(cond)                                          \
  do {                                                       \
    if (!(cond)) {                                           \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
      g_failures++;                                          \
    }                                                        \
  } while (0)

// Waits up to ms milliseconds for a header to come back from the device.
static bool WaitDone(volatile WAVEHDR* h, DWORD ms) {
  DWORD start = GetTickCount();
  while (!(h->dwFlags & WHDR_DONE) && GetTickCount() - start < ms) Sleep(10);
  return (h->dwFlags & WHDR_DONE) != 0;
}

// Plays one second of a 1 kHz tone at 22050 Hz, mono.
static void Play() {
  WAVEFORMATEX f = {};
  f.wFormatTag = WAVE_FORMAT_PCM;
  f.nChannels = 1;
  f.nSamplesPerSec = 22050;
  f.wBitsPerSample = 16;
  f.nBlockAlign = 2;
  f.nAvgBytesPerSec = 44100;
  HWAVEOUT out = NULL;
  MMRESULT r = waveOutOpen(&out, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL);
  printf("waveOutOpen: %u\n", r);
  CHECK(r == MMSYSERR_NOERROR);
  if (r != MMSYSERR_NOERROR) return;
  std::vector<short> tone(22050);
  for (size_t i = 0; i < tone.size(); i++) tone[i] = (short)(12000 * sin(2 * M_PI * 1000 * i / 22050.0));
  WAVEHDR h = {};
  h.lpData = (LPSTR)tone.data();
  h.dwBufferLength = (DWORD)(tone.size() * sizeof(short));
  CHECK(waveOutPrepareHeader(out, &h, sizeof h) == MMSYSERR_NOERROR);
  DWORD start = GetTickCount();
  CHECK(waveOutWrite(out, &h, sizeof h) == MMSYSERR_NOERROR);
  Sleep(300);
  MMTIME t = {};
  t.wType = TIME_SAMPLES;
  CHECK(waveOutGetPosition(out, &t, sizeof t) == MMSYSERR_NOERROR);
  printf("position after 300 ms: %lu samples\n", (unsigned long)t.u.sample);
  CHECK(t.u.sample > 0 && t.u.sample < 22050);
  CHECK(WaitDone(&h, 5000));
  DWORD took = GetTickCount() - start;
  printf("played in %lu ms\n", (unsigned long)took);
  CHECK(took >= 800 && took < 4000);
  waveOutUnprepareHeader(out, &h, sizeof h);
  CHECK(waveOutClose(out) == MMSYSERR_NOERROR);
}

// Records half a second at 8000 Hz, mono.
static void Record() {
  if (waveInGetNumDevs() == 0) {
    printf("note: no input device; recording not tested\n");
    return;
  }
  WAVEFORMATEX f = {};
  f.wFormatTag = WAVE_FORMAT_PCM;
  f.nChannels = 1;
  f.nSamplesPerSec = 8000;
  f.wBitsPerSample = 16;
  f.nBlockAlign = 2;
  f.nAvgBytesPerSec = 16000;
  HWAVEIN in = NULL;
  MMRESULT r = waveInOpen(&in, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL);
  printf("waveInOpen: %u\n", r);
  CHECK(r == MMSYSERR_NOERROR);
  if (r != MMSYSERR_NOERROR) return;
  std::vector<short> buf(4000);
  WAVEHDR h = {};
  h.lpData = (LPSTR)buf.data();
  h.dwBufferLength = (DWORD)(buf.size() * sizeof(short));
  CHECK(waveInPrepareHeader(in, &h, sizeof h) == MMSYSERR_NOERROR);
  CHECK(waveInAddBuffer(in, &h, sizeof h) == MMSYSERR_NOERROR);
  DWORD start = GetTickCount();
  CHECK(waveInStart(in) == MMSYSERR_NOERROR);
  CHECK(WaitDone(&h, 5000));
  printf("recorded %lu bytes in %lu ms\n", (unsigned long)h.dwBytesRecorded, (unsigned long)(GetTickCount() - start));
  CHECK(h.dwBytesRecorded == h.dwBufferLength);
  CHECK(waveInReset(in) == MMSYSERR_NOERROR);
  // After the reset the buffer is back, full or not.
  CHECK(h.dwFlags & WHDR_DONE);
  waveInUnprepareHeader(in, &h, sizeof h);
  CHECK(waveInClose(in) == MMSYSERR_NOERROR);
}

// Plays, records, beeps, and gives the number of failures.
int main(int argc, char** argv) {
  g_playOnly = argc > 1 && strcmp(argv[1], "--play-only") == 0;
  // No buffer: a test that hangs still shows how far it came.
  setvbuf(stdout, NULL, _IONBF, 0);
  printf("output devices %u, input devices %u\n", waveOutGetNumDevs(), waveInGetNumDevs());
  CHECK(waveOutGetNumDevs() >= 1);
  if (waveOutGetNumDevs() >= 1) Play();
  if (g_playOnly)
    printf("note: recording not tested (--play-only)\n");
  else
    Record();
  CHECK(MessageBeep(MB_OK));
  printf("%s: %d failure(s)\n", g_failures ? "FAIL" : "PASS", g_failures);
  return g_failures ? 1 : 0;
}
