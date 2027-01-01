// dispcall.cpp - DispCallFunc: a call to a function, or to a method in
// an object's vtable, whose arguments are only known as VARIANTs.
//
// The arguments are sorted the way the platform's convention passes
// them (the System V convention on x86-64; AAPCS64, with Apple's packed
// stack, on arm64): integers and pointers into the integer registers,
// floating-point values into the vector registers, and what does not
// fit onto the stack, in order. The call then goes through one fixed
// prototype that fills every register and a run of stack slots, which a
// callee with fewer parameters ignores.
//
// On 32-bit x86 (the System V i386 convention, which methods use too:
// the object is the first argument), every argument goes onto the stack
// in 4-byte words, and the call goes through a prototype with a run of
// words. The caller removes the arguments, so a callee with fewer
// parameters ignores the others.
//
// The 68k does the same. On 32-bit PowerPC with the System V convention
// (Linux), integers go into r3 to r10, floating-point values into f1 to
// f8, and the rest onto the stack. Mac OS X on PowerPC has no support yet.
//
// WebAssembly checks the type of each indirect call, so no one prototype
// fits all functions. There the function is called from JavaScript, with
// one value of the right type (i32, i64, f32 or f64) for each parameter.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "winport.h"

#include <oleauto.h>
#include <stdint.h>
#include <string.h>

#include <string>
#include <vector>

#ifdef __wasm__
#include <emscripten/em_js.h>
#endif

namespace {

#if defined(__x86_64__)
const int kIntRegs = 6;
#elif defined(__aarch64__)
const int kIntRegs = 8;
#endif
#if defined(__x86_64__) || defined(__aarch64__)
const int kFpRegs = 8;
const int kStackSlots = 16;

struct Args {
  uint64_t ints[8] = {};
  int nInts = 0;
  uint64_t fps[kFpRegs] = {};
  int nFps = 0;
  std::vector<BYTE> stack;
  std::vector<std::vector<BYTE>> copies;  // arm64: large values passed by address
  bool bad = false;

  void OnStack(const void* p, size_t size, size_t align) {
#if defined(__APPLE__) && defined(__aarch64__)
    // Apple's arm64 packs arguments on the stack by their own size.
    (void)align;
    size_t a = size >= 8 ? 8 : size;
#else
    // Elsewhere each takes whole eight-byte slots.
    (void)size;
    size_t a = align < 8 ? 8 : align;
#endif
    while (stack.size() % a) stack.push_back(0);
    const BYTE* b = (const BYTE*)p;
    stack.insert(stack.end(), b, b + size);
#if !(defined(__APPLE__) && defined(__aarch64__))
    while (stack.size() % 8) stack.push_back(0);
#endif
    if (stack.size() > kStackSlots * 8) bad = true;
  }
  // An integer or pointer `size` bytes wide, already extended to 64 bits.
  void Int(uint64_t v, size_t size) {
    if (nInts < kIntRegs) {
      ints[nInts++] = v;
      return;
    }
    OnStack(&v, size, size);
  }
  void Float(float f) {
    uint64_t bits = 0;
    memcpy(&bits, &f, sizeof f);
    if (nFps < kFpRegs) {
      fps[nFps++] = bits;
      return;
    }
    OnStack(&f, sizeof f, sizeof f);
  }
  void Double(double d) {
    uint64_t bits;
    memcpy(&bits, &d, sizeof d);
    if (nFps < kFpRegs) {
      fps[nFps++] = bits;
      return;
    }
    OnStack(&d, sizeof d, sizeof d);
  }
  // A structure passed by value: a VARIANT or a DECIMAL.
  void Struct(const void* p, size_t size) {
#if defined(__x86_64__)
    if (size > 16) {
      OnStack(p, size, 8);  // the MEMORY class: a copy on the stack
      return;
    }
#else
    if (size > 16) {
      // AAPCS64: a copy made by the caller, passed by its address.
      copies.emplace_back((const BYTE*)p, (const BYTE*)p + size);
      Int((uint64_t)(uintptr_t)copies.back().data(), 8);
      return;
    }
#endif
    // Two eight-byte integer parts: both in registers or both on the stack.
    uint64_t parts[2] = {};
    memcpy(parts, p, size);
    int n = (int)((size + 7) / 8);
    if (nInts + n <= kIntRegs) {
      for (int i = 0; i < n; i++) ints[nInts++] = parts[i];
    } else {
#if defined(__aarch64__)
      nInts = kIntRegs;  // AAPCS64: no more integer registers after this
#endif
      OnStack(parts, (size_t)n * 8, 8);
    }
  }
};

double AsDouble(uint64_t bits) {
  double d;
  memcpy(&d, &bits, sizeof d);
  return d;
}

#define WINPORT_DC_ARGS(T)                                                                        \
  T, T, T, T, T, T, T, T, double, double, double, double, double, double, double, double, uint64_t, \
      uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t,     \
      uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t

#if defined(__x86_64__)
// Six integer registers, then the eight vector ones.
typedef uint64_t (*IntFn)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, double, double,
                          double, double, double, double, double, double, uint64_t, uint64_t, uint64_t,
                          uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t,
                          uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
typedef double (*FpFn)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, double, double, double,
                       double, double, double, double, double, uint64_t, uint64_t, uint64_t, uint64_t,
                       uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t,
                       uint64_t, uint64_t, uint64_t, uint64_t);
#define WINPORT_DC_CALL(f, a, s)                                                                      \
  f(a.ints[0], a.ints[1], a.ints[2], a.ints[3], a.ints[4], a.ints[5], AsDouble(a.fps[0]),           \
    AsDouble(a.fps[1]), AsDouble(a.fps[2]), AsDouble(a.fps[3]), AsDouble(a.fps[4]),                 \
    AsDouble(a.fps[5]), AsDouble(a.fps[6]), AsDouble(a.fps[7]), s[0], s[1], s[2], s[3], s[4], s[5], \
    s[6], s[7], s[8], s[9], s[10], s[11], s[12], s[13], s[14], s[15])
#else
typedef uint64_t (*IntFn)(WINPORT_DC_ARGS(uint64_t));
typedef double (*FpFn)(WINPORT_DC_ARGS(uint64_t));
#define WINPORT_DC_CALL(f, a, s)                                                                     \
  f(a.ints[0], a.ints[1], a.ints[2], a.ints[3], a.ints[4], a.ints[5], a.ints[6], a.ints[7],        \
    AsDouble(a.fps[0]), AsDouble(a.fps[1]), AsDouble(a.fps[2]), AsDouble(a.fps[3]),                \
    AsDouble(a.fps[4]), AsDouble(a.fps[5]), AsDouble(a.fps[6]), AsDouble(a.fps[7]), s[0], s[1],    \
    s[2], s[3], s[4], s[5], s[6], s[7], s[8], s[9], s[10], s[11], s[12], s[13], s[14], s[15])
#endif

// Calls fn with the arguments in a, for an integer result of any size.
uint64_t CallForInt(void* fn, const Args& a, VARTYPE) {
  uint64_t s[kStackSlots] = {};
  memcpy(s, a.stack.data(), a.stack.size());
  return WINPORT_DC_CALL(((IntFn)fn), a, s);
}

// Calls fn with the arguments in a, for a double result.
double CallForDouble(void* fn, const Args& a) {
  uint64_t s[kStackSlots] = {};
  memcpy(s, a.stack.data(), a.stack.size());
  return WINPORT_DC_CALL(((FpFn)fn), a, s);
}

// Calls fn with the arguments in a, for a float result, which is in the
// low half of the register that a double comes back in.
float CallForFloat(void* fn, const Args& a) {
  double d = CallForDouble(fn, a);
  uint64_t bits;
  memcpy(&bits, &d, sizeof d);
  uint32_t lo = (uint32_t)bits;
  float f;
  memcpy(&f, &lo, sizeof lo);
  return f;
}

#elif defined(__wasm__)

// The arguments: one letter for each parameter's WebAssembly type (i for
// i32, j for i64, f for f32, d for f64), and each value in 8 bytes.
struct Args {
  std::string types;
  std::vector<uint64_t> values;
  std::vector<std::vector<BYTE>> copies;  // structures passed by address
  bool bad = false;

  // An integer or pointer `size` bytes wide, already extended to 64 bits.
  void Int(uint64_t v, size_t size) {
    types += size > 4 ? 'j' : 'i';
    values.push_back(v);
  }
  void Float(float f) {
    uint64_t bits = 0;
    memcpy(&bits, &f, sizeof f);
    types += 'f';
    values.push_back(bits);
  }
  void Double(double d) {
    uint64_t bits;
    memcpy(&bits, &d, sizeof d);
    types += 'd';
    values.push_back(bits);
  }
  // A structure passed by value: the caller passes the address of a copy.
  void Struct(const void* p, size_t size) {
    copies.emplace_back((const BYTE*)p, (const BYTE*)p + size);
    Int((uint64_t)(uintptr_t)copies.back().data(), sizeof(void*));
  }
};

// Calls the function at table index fn with the count values at values,
// of the types in types (as in Args), and puts its result of type ret
// (v, i, j, f or d) in the 8 bytes at out.
EM_JS(void, WinportDispCall, (void* fn, const char* types, const uint64_t* values, int count, int ret,
                              uint64_t* out), {
  const mem = new DataView(wasmMemory.buffer);
  const args = [];
  for (let i = 0; i < count; i++) {
    const at = values + i * 8;
    switch (String.fromCharCode(mem.getUint8(types + i))) {
      case 'i': args.push(mem.getInt32(at, true)); break;
      case 'j': args.push(mem.getBigInt64(at, true)); break;
      case 'f': args.push(mem.getFloat32(at, true)); break;
      default: args.push(mem.getFloat64(at, true)); break;
    }
  }
  const r = wasmTable.get(fn)(...args);
  const res = new DataView(wasmMemory.buffer);
  switch (String.fromCharCode(ret)) {
    case 'i': res.setInt32(out, r, true); break;
    case 'j': res.setBigInt64(out, r, true); break;
    case 'f': res.setFloat32(out, r, true); break;
    case 'd': res.setFloat64(out, r, true); break;
  }
});

// Calls fn with the arguments in a, with the return type ret.
uint64_t Call(void* fn, const Args& a, char ret) {
  uint64_t out = 0;
  WinportDispCall(fn, a.types.c_str(), a.values.data(), (int)a.values.size(), ret, &out);
  return out;
}

// Calls fn for an integer result: i64 for 8-byte types, no result for
// VT_EMPTY and VT_VOID, else i32.
uint64_t CallForInt(void* fn, const Args& a, VARTYPE vt) {
  switch (vt) {
    case VT_EMPTY:
    case VT_VOID: return Call(fn, a, 'v');
    case VT_I8:
    case VT_UI8:
    case VT_CY: return Call(fn, a, 'j');
    default: return Call(fn, a, 'i');
  }
}

double CallForDouble(void* fn, const Args& a) {
  uint64_t bits = Call(fn, a, 'd');
  double d;
  memcpy(&d, &bits, sizeof d);
  return d;
}

float CallForFloat(void* fn, const Args& a) {
  uint64_t bits = Call(fn, a, 'f');
  float f;
  memcpy(&f, &bits, sizeof f);
  return f;
}

#elif defined(__powerpc__) && !defined(__powerpc64__) && defined(__ELF__)

const int kPpcInts = 8, kPpcFps = 8, kPpcWords = 32;

// The arguments of a call on 32-bit PowerPC (the System V convention):
// r3 to r10, f1 to f8, and the words on the stack.
struct Args {
  uint32_t ints[kPpcInts] = {};
  int nInts = 0;
  double fps[kPpcFps] = {};
  int nFps = 0;
  uint32_t stack[kPpcWords] = {};
  int nStack = 0;
  std::vector<std::vector<BYTE>> copies;  // structures passed by address
  bool bad = false;

  // Puts a value of 4 or 8 bytes onto the stack, aligned to its size.
  void OnStack(const void* p, size_t size) {
    int words = (int)(size / 4);
    if (words == 2) nStack = (nStack + 1) & ~1;
    if (nStack + words > kPpcWords) {
      bad = true;
      return;
    }
    memcpy(&stack[nStack], p, size);
    nStack += words;
  }
  // An integer or pointer `size` bytes wide, already extended to 64 bits.
  void Int(uint64_t v, size_t size) {
    if (size <= 4) {
      uint32_t w = (uint32_t)v;
      if (nInts < kPpcInts) ints[nInts++] = w;
      else OnStack(&w, sizeof w);
      return;
    }
    // A pair of registers, which starts at r3, r5, r7 or r9.
    nInts = (nInts + 1) & ~1;
    if (nInts < kPpcInts) {
      ints[nInts++] = (uint32_t)(v >> 32);
      ints[nInts++] = (uint32_t)v;
    } else {
      OnStack(&v, sizeof v);
    }
  }
  // A register holds a float as a double.
  void Float(float f) {
    if (nFps < kPpcFps) fps[nFps++] = f;
    else OnStack(&f, sizeof f);
  }
  void Double(double d) {
    if (nFps < kPpcFps) fps[nFps++] = d;
    else OnStack(&d, sizeof d);
  }
  // A structure passed by value: the caller passes the address of a copy.
  void Struct(const void* p, size_t size) {
    copies.emplace_back((const BYTE*)p, (const BYTE*)p + size);
    Int((uintptr_t)copies.back().data(), sizeof(void*));
  }
};

// Calls fn with the arguments in a. R is the type of the result.
template <class R>
R CallPpc(void* fn, const Args& a) {
  typedef uint32_t W;
  typedef R (*Fn)(W, W, W, W, W, W, W, W, double, double, double, double, double, double, double, double,
                  W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W);
  const uint32_t *i = a.ints, *s = a.stack;
  const double* f = a.fps;
  return ((Fn)fn)(i[0], i[1], i[2], i[3], i[4], i[5], i[6], i[7], f[0], f[1], f[2], f[3], f[4], f[5], f[6],
                  f[7], s[0], s[1], s[2], s[3], s[4], s[5], s[6], s[7], s[8], s[9], s[10], s[11], s[12],
                  s[13], s[14], s[15], s[16], s[17], s[18], s[19], s[20], s[21], s[22], s[23], s[24], s[25],
                  s[26], s[27], s[28], s[29], s[30], s[31]);
}

// Calls fn for an integer result: r3 and r4 for an 8-byte type, else r3.
uint64_t CallForInt(void* fn, const Args& a, VARTYPE vt) {
  if (vt == VT_I8 || vt == VT_UI8 || vt == VT_CY) return CallPpc<uint64_t>(fn, a);
  return CallPpc<uint32_t>(fn, a);
}

double CallForDouble(void* fn, const Args& a) { return CallPpc<double>(fn, a); }
float CallForFloat(void* fn, const Args& a) { return CallPpc<float>(fn, a); }

#endif  // x86-64 and arm64, WebAssembly, or PowerPC

#if defined(__i386__) || defined(__m68k__)
const int kWords = 32;

// The arguments of a call on 32-bit x86 or 68k: 4-byte words on the stack.
struct Words {
  uint32_t w[kWords] = {};
  int n = 0;
  bool bad = false;

  // Puts size bytes from p onto the stack, in whole words.
  void Put(const void* p, size_t size) {
    int words = (int)((size + 3) / 4);
    if (n + words > kWords) {
      bad = true;
      return;
    }
    memcpy(&w[n], p, size);
    n += words;
  }
};

#define WINPORT_DC_WORDS                                                                                \
  uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,  \
      uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,        \
      uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,        \
      uint32_t, uint32_t, uint32_t, uint32_t
typedef uint32_t (*IntFn32)(WINPORT_DC_WORDS);
typedef uint64_t (*Int64Fn32)(WINPORT_DC_WORDS);
typedef double (*FpFn32)(WINPORT_DC_WORDS);
#define WINPORT_DC_CALL32(f, a)                                                                            \
  f(a.w[0], a.w[1], a.w[2], a.w[3], a.w[4], a.w[5], a.w[6], a.w[7], a.w[8], a.w[9], a.w[10], a.w[11],    \
    a.w[12], a.w[13], a.w[14], a.w[15], a.w[16], a.w[17], a.w[18], a.w[19], a.w[20], a.w[21], a.w[22],   \
    a.w[23], a.w[24], a.w[25], a.w[26], a.w[27], a.w[28], a.w[29], a.w[30], a.w[31])

// DispCallFunc on 32-bit x86 and 68k: puts each argument onto the stack in its
// own size (a VARIANT or a DECIMAL as a copy), calls the function, and
// reads the result from the integer registers (EAX and EDX, or D0 and
// D1), or from the first floating-point register.
HRESULT DispCall32(void* pvInstance, ULONG_PTR oVft, VARTYPE vtReturn, UINT cActuals, VARTYPE* prgvt,
                   VARIANTARG** prgpvarg, VARIANT* pvargResult) {
  if (cActuals > 0 && (prgvt == NULL || prgpvarg == NULL)) return E_INVALIDARG;
  void* fn = pvInstance ? (*(void***)pvInstance)[oVft / sizeof(void*)] : (void*)oVft;
  if (fn == NULL) return E_INVALIDARG;
  Words a;
  if (pvInstance) a.Put(&pvInstance, sizeof pvInstance);
  for (UINT i = 0; i < cActuals; i++) {
    VARTYPE vt = prgvt[i];
    const VARIANT* v = prgpvarg[i];
    if (v == NULL) return E_INVALIDARG;
    if (vt & (VT_BYREF | VT_ARRAY)) {
      a.Put(&v->byref, sizeof v->byref);
      continue;
    }
    int32_t x = 0;  // a small integer, extended to a word
    switch (vt) {
      case VT_I1: x = v->cVal; a.Put(&x, 4); break;
      case VT_UI1: x = v->bVal; a.Put(&x, 4); break;
      case VT_I2:
      case VT_BOOL: x = v->iVal; a.Put(&x, 4); break;
      case VT_UI2: x = v->uiVal; a.Put(&x, 4); break;
      case VT_I4:
      case VT_UI4:
      case VT_INT:
      case VT_UINT:
      case VT_ERROR:
      case VT_HRESULT: a.Put(&v->lVal, 4); break;
      case VT_I8:
      case VT_UI8:
      case VT_CY: a.Put(&v->llVal, 8); break;
      case VT_R4: a.Put(&v->fltVal, 4); break;
      case VT_R8:
      case VT_DATE: a.Put(&v->dblVal, 8); break;
      case VT_BSTR:
      case VT_UNKNOWN:
      case VT_DISPATCH:
      case VT_PTR:
      case VT_INT_PTR:
      case VT_UINT_PTR:
      case VT_LPSTR:
      case VT_LPWSTR:
      case VT_SAFEARRAY: a.Put(&v->byref, sizeof v->byref); break;
      case VT_VARIANT: a.Put(v, sizeof(VARIANT)); break;
      case VT_DECIMAL: a.Put(v, sizeof(DECIMAL)); break;
      default: return DISP_E_BADVARTYPE;
    }
  }
  if (a.bad) return DISP_E_BADPARAMCOUNT;

  VARIANT r;
  VariantInit(&r);
  switch (vtReturn) {
    case VT_R4: r.fltVal = (float)WINPORT_DC_CALL32(((FpFn32)fn), a); break;
    case VT_R8:
    case VT_DATE: r.dblVal = WINPORT_DC_CALL32(((FpFn32)fn), a); break;
    case VT_VARIANT:
    case VT_DECIMAL:
    case VT_RECORD: return DISP_E_BADVARTYPE;  // returned through memory
    case VT_I8:
    case VT_UI8:
    case VT_CY: r.llVal = (LONGLONG)WINPORT_DC_CALL32(((Int64Fn32)fn), a); break;
    default: {
      uint32_t v = WINPORT_DC_CALL32(((IntFn32)fn), a);
      switch (vtReturn) {
        case VT_I1: r.cVal = (CHAR)v; break;
        case VT_UI1: r.bVal = (BYTE)v; break;
        case VT_I2:
        case VT_BOOL:
        case VT_UI2: r.iVal = (SHORT)v; break;
        default: r.lVal = (LONG)v; break;  // 32-bit values and pointers
      }
    }
  }
  if (pvargResult && vtReturn != VT_EMPTY && vtReturn != VT_VOID) {
    r.vt = vtReturn == VT_HRESULT ? VT_ERROR : vtReturn;
    *pvargResult = r;
  }
  return S_OK;
}
#endif  // 32-bit x86 and 68k

}  // namespace

// Calls a function, or the method at offset oVft in the vtable of
// pvInstance, with the arguments in prgpvarg, and puts the result of type
// vtReturn in pvargResult.
extern "C" HRESULT WINAPI DispCallFunc(void* pvInstance, ULONG_PTR oVft, CALLCONV, VARTYPE vtReturn,
                                       UINT cActuals, VARTYPE* prgvt, VARIANTARG** prgpvarg,
                                       VARIANT* pvargResult) {
#if defined(__i386__) || defined(__m68k__)
  return DispCall32(pvInstance, oVft, vtReturn, cActuals, prgvt, prgpvarg, pvargResult);
#elif defined(__x86_64__) || defined(__aarch64__) || defined(__wasm__) || \
    (defined(__powerpc__) && !defined(__powerpc64__) && defined(__ELF__))
  if (cActuals > 0 && (prgvt == NULL || prgpvarg == NULL)) return E_INVALIDARG;
  void* fn = pvInstance ? (*(void***)pvInstance)[oVft / sizeof(void*)] : (void*)oVft;
  if (fn == NULL) return E_INVALIDARG;
  Args a;
  if (pvInstance) a.Int((uint64_t)(uintptr_t)pvInstance, sizeof(void*));
  for (UINT i = 0; i < cActuals; i++) {
    VARTYPE vt = prgvt[i];
    const VARIANT* v = prgpvarg[i];
    if (v == NULL) return E_INVALIDARG;
    if (vt & (VT_BYREF | VT_ARRAY)) {
      a.Int((uint64_t)(uintptr_t)v->byref, sizeof(void*));
      continue;
    }
    switch (vt) {
      case VT_I1: a.Int((uint64_t)(int64_t)v->cVal, 1); break;
      case VT_UI1: a.Int(v->bVal, 1); break;
      case VT_I2:
      case VT_BOOL: a.Int((uint64_t)(int64_t)v->iVal, 2); break;
      case VT_UI2: a.Int(v->uiVal, 2); break;
      case VT_I4:
      case VT_INT:
      case VT_ERROR:
      case VT_HRESULT: a.Int((uint64_t)(int64_t)v->lVal, 4); break;
      case VT_UI4:
      case VT_UINT: a.Int((uint32_t)v->lVal, 4); break;
      case VT_I8:
      case VT_UI8:
      case VT_CY: a.Int((uint64_t)v->llVal, 8); break;
      case VT_R4: a.Float(v->fltVal); break;
      case VT_R8:
      case VT_DATE: a.Double(v->dblVal); break;
      case VT_BSTR:
      case VT_UNKNOWN:
      case VT_DISPATCH:
      case VT_PTR:
      case VT_INT_PTR:
      case VT_UINT_PTR:
      case VT_LPSTR:
      case VT_LPWSTR:
      case VT_SAFEARRAY: a.Int((uint64_t)(uintptr_t)v->byref, sizeof(void*)); break;
      case VT_VARIANT: a.Struct(v, sizeof(VARIANT)); break;
      case VT_DECIMAL: a.Struct(v, sizeof(DECIMAL)); break;
      default: return DISP_E_BADVARTYPE;
    }
  }
  if (a.bad) return DISP_E_BADPARAMCOUNT;

  VARIANT r;
  VariantInit(&r);
  switch (vtReturn) {
    case VT_R4: r.fltVal = CallForFloat(fn, a); break;
    case VT_R8:
    case VT_DATE: r.dblVal = CallForDouble(fn, a); break;
    case VT_VARIANT:
    case VT_DECIMAL:
    case VT_RECORD: return DISP_E_BADVARTYPE;  // returned through memory
    default: {
      uint64_t v = CallForInt(fn, a, vtReturn);
      switch (vtReturn) {
        case VT_I1: r.cVal = (CHAR)v; break;
        case VT_UI1: r.bVal = (BYTE)v; break;
        case VT_I2:
        case VT_BOOL:
        case VT_UI2: r.iVal = (SHORT)v; break;
        case VT_I4:
        case VT_UI4:
        case VT_INT:
        case VT_UINT:
        case VT_ERROR:
        case VT_HRESULT: r.lVal = (LONG)v; break;
        case VT_I8:
        case VT_UI8:
        case VT_CY: r.llVal = (LONGLONG)v; break;
        default: r.byref = (void*)(uintptr_t)v; break;
      }
    }
  }
  if (pvargResult && vtReturn != VT_EMPTY && vtReturn != VT_VOID) {
    r.vt = vtReturn == VT_HRESULT ? VT_ERROR : vtReturn;
    *pvargResult = r;
  }
  return S_OK;
#else
  (void)pvInstance, (void)oVft, (void)vtReturn, (void)cActuals, (void)prgvt, (void)prgpvarg,
      (void)pvargResult;
  return E_NOTIMPL;
#endif
}
