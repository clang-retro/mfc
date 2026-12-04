// uianimation.cpp - the library's own Windows Animation: an animation
// manager, its variables and storyboards, the transition library, the
// transition factory and a timer, behind the same COM interfaces
// (uianimation.h) as Windows' own. CAnimationController takes these when
// Windows has no Windows Animation (before Windows 7) or when what it has
// does not animate (Wine's is mostly stubs).
//
// A storyboard is resolved when it starts: each transition gets its start
// time (after the variable's last transition, or at a keyframe), the
// variable's value and velocity there, and its duration; a keyframe gets
// its time from the transition it follows or the keyframe it is offset
// from. Update evaluates each playing storyboard at the time given.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <afxwin.h>

#if !defined(_AFX_WIN16) && !defined(_WINPORT)

#include <uianimation.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// The interfaces' IDs, here so that no import library needs them.
static const IID _afxIidAnimManager = {0x9169896c, 0xac8d, 0x4e7d, {0x94, 0xe5, 0x67, 0xfa, 0x4d, 0xc2, 0xf2, 0xe8}};
static const IID _afxIidAnimVariable = {0x8ceeb155, 0x2849, 0x4ce5, {0x94, 0x48, 0x91, 0xff, 0x70, 0xe1, 0xe4, 0xd9}};
static const IID _afxIidAnimStoryboard = {0xa8ff128f, 0x9bf9, 0x4af1, {0x9e, 0x67, 0xe5, 0xe4, 0x10, 0xde, 0xfb, 0x84}};
static const IID _afxIidAnimTransition = {0xdc6ce252, 0xf731, 0x41cf, {0xb6, 0x10, 0x61, 0x4b, 0x6c, 0xa0, 0x49, 0xad}};
static const IID _afxIidAnimLibrary = {0xca5a14b1, 0xd24f, 0x48b8, {0x8f, 0xe4, 0xc7, 0x81, 0x69, 0xba, 0x95, 0x4e}};
static const IID _afxIidAnimInterpolator = {0x7815cbba, 0xddf7, 0x478c, {0xa4, 0x6c, 0x7b, 0x6c, 0x73, 0x8b, 0x79, 0x78}};
static const IID _afxIidAnimFactory = {0xfcd91e03, 0x3e3b, 0x45ad, {0xbb, 0xb1, 0x6d, 0xfc, 0x81, 0x53, 0x74, 0x3d}};
static const IID _afxIidAnimTimer = {0x6b0efad1, 0xa053, 0x41d6, {0x90, 0x85, 0x33, 0xa6, 0x89, 0x14, 0x46, 0x65}};
static const IID _afxIidAnimTimerUpdate = {0x195509b7, 0x5d5e, 0x4e3e, {0xb2, 0x78, 0xee, 0x37, 0x59, 0xb3, 0x67, 0xad}};
static const IID _afxIidAnimTimerClient = {0xbedb4db6, 0x94fa, 0x4bfb, {0xa4, 0x7f, 0xef, 0x2d, 0x9e, 0x40, 0x8c, 0x25}};

#define _AFX_ANIM_E_FAIL ((HRESULT)0x80004005L)
#define _AFX_ANIM_E_STATE ((HRESULT)0x8002080FL)  // UI_E_STORYBOARD_ACTIVE

template <class T>
static void _AfxAnimSet(T*& p, T* pNew) {
  if (pNew != NULL) pNew->AddRef();
  if (p != NULL) p->Release();
  p = pNew;
}

#define _AFX_ANIM_IUNKNOWN(iid1, iid2)                                              \
  STDMETHOD(QueryInterface)(REFIID riid, void** ppv) {                             \
    if (ppv == NULL) return E_POINTER;                                             \
    if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, iid1) || IsEqualIID(riid, iid2)) { \
      *ppv = this;                                                                 \
      AddRef();                                                                    \
      return S_OK;                                                                 \
    }                                                                              \
    *ppv = NULL;                                                                   \
    return E_NOINTERFACE;                                                          \
  }                                                                                \
  STDMETHOD_(ULONG, AddRef)() { return ++m_nRef; }                                 \
  STDMETHOD_(ULONG, Release)() {                                                   \
    ULONG n = --m_nRef;                                                            \
    if (n == 0) delete this;                                                       \
    return n;                                                                      \
  }                                                                                \
  ULONG m_nRef = 1;

// ---------------------------------------------------------------------
// The library's interpolators: one for each transition of the library.

class _AfxAnimInterp : public IUIAnimationInterpolator {
public:
  virtual ~_AfxAnimInterp() {}
  _AFX_ANIM_IUNKNOWN(_afxIidAnimInterpolator, _afxIidAnimInterpolator)

  STDMETHOD(SetInitialValueAndVelocity)(double initialValue, double initialVelocity) {
    m_v0 = initialValue;
    m_vel0 = initialVelocity;
    Init();
    return S_OK;
  }
  STDMETHOD(SetDuration)(double duration) {
    m_d = duration < 0 ? 0 : duration;
    return S_OK;
  }
  STDMETHOD(GetDuration)(double* duration) {
    if (duration == NULL) return E_POINTER;
    *duration = m_d;
    return S_OK;
  }
  STDMETHOD(GetFinalValue)(double* value) {
    if (value == NULL) return E_POINTER;
    *value = Value(m_d);
    return S_OK;
  }
  STDMETHOD(InterpolateValue)(double offset, double* value) {
    if (value == NULL) return E_POINTER;
    *value = Value(offset < 0 ? 0 : offset > m_d ? m_d : offset);
    return S_OK;
  }
  STDMETHOD(InterpolateVelocity)(double offset, double* velocity) {
    if (velocity == NULL) return E_POINTER;
    *velocity = Velocity(offset < 0 ? 0 : offset > m_d ? m_d : offset);
    return S_OK;
  }
  STDMETHOD(GetDependencies)(UI_ANIMATION_DEPENDENCIES* pValue, UI_ANIMATION_DEPENDENCIES* pVelocity,
                             UI_ANIMATION_DEPENDENCIES* pDuration) {
    if (pValue != NULL) *pValue = m_depValue;
    if (pVelocity != NULL) *pVelocity = m_depVelocity;
    if (pDuration != NULL) *pDuration = m_depDuration;
    return S_OK;
  }

protected:
  // After the initial value and velocity: the duration, and what follows.
  virtual void Init() {}
  virtual double Value(double t) = 0;
  virtual double Velocity(double t) = 0;

  double m_v0 = 0, m_vel0 = 0, m_d = 0;
  UI_ANIMATION_DEPENDENCIES m_depValue = UI_ANIMATION_DEPENDENCY_NONE;
  UI_ANIMATION_DEPENDENCIES m_depVelocity = UI_ANIMATION_DEPENDENCY_NONE;
  UI_ANIMATION_DEPENDENCIES m_depDuration = UI_ANIMATION_DEPENDENCY_NONE;
};

static const UI_ANIMATION_DEPENDENCIES _afxDepAll = (UI_ANIMATION_DEPENDENCIES)(
    UI_ANIMATION_DEPENDENCY_INTERMEDIATE_VALUES | UI_ANIMATION_DEPENDENCY_FINAL_VALUE |
    UI_ANIMATION_DEPENDENCY_FINAL_VELOCITY | UI_ANIMATION_DEPENDENCY_DURATION);
static const UI_ANIMATION_DEPENDENCIES _afxDepValues = (UI_ANIMATION_DEPENDENCIES)(
    UI_ANIMATION_DEPENDENCY_INTERMEDIATE_VALUES | UI_ANIMATION_DEPENDENCY_FINAL_VALUE);

class _AfxAnimInstantaneous : public _AfxAnimInterp {
public:
  explicit _AfxAnimInstantaneous(double dFinal) : m_final(dFinal) { m_depValue = UI_ANIMATION_DEPENDENCY_INTERMEDIATE_VALUES; }
  double Value(double) { return m_final; }
  double Velocity(double) { return 0; }
  double m_final;
};

class _AfxAnimConstant : public _AfxAnimInterp {
public:
  explicit _AfxAnimConstant(double d) {
    m_d = d;
    m_depValue = _afxDepValues;
  }
  double Value(double) { return m_v0; }
  double Velocity(double) { return 0; }
};

class _AfxAnimDiscrete : public _AfxAnimInterp {
public:
  _AfxAnimDiscrete(double delay, double dFinal, double hold) : m_delay(delay), m_final(dFinal) {
    m_d = delay + hold;
    m_depValue = UI_ANIMATION_DEPENDENCY_INTERMEDIATE_VALUES;
  }
  double Value(double t) { return t < m_delay ? m_v0 : m_final; }
  double Velocity(double) { return 0; }
  double m_delay, m_final;
};

class _AfxAnimLinear : public _AfxAnimInterp {
public:
  _AfxAnimLinear(double d, double dFinal, double dSpeed = 0) : m_final(dFinal), m_speed(dSpeed) {
    m_d = d;
    m_depValue = UI_ANIMATION_DEPENDENCY_INTERMEDIATE_VALUES;
    if (m_speed > 0) m_depDuration = UI_ANIMATION_DEPENDENCY_DURATION;
  }
  void Init() {
    if (m_speed > 0) m_d = fabs(m_final - m_v0) / m_speed;
  }
  double Value(double t) { return m_d > 0 ? m_v0 + (m_final - m_v0) * t / m_d : m_final; }
  double Velocity(double) { return m_d > 0 ? (m_final - m_v0) / m_d : 0; }
  double m_final, m_speed;
};

class _AfxAnimSinVelocity : public _AfxAnimInterp {
public:
  _AfxAnimSinVelocity(double d, double period) : m_period(period > 0 ? period : 1) {
    m_d = d;
    m_depValue = _afxDepAll;
    m_depVelocity = _afxDepAll;
  }
  double Value(double t) { return m_v0 + m_vel0 * m_period / (2 * M_PI) * sin(2 * M_PI * t / m_period); }
  double Velocity(double t) { return m_vel0 * cos(2 * M_PI * t / m_period); }
  double m_period;
};

class _AfxAnimSinRange : public _AfxAnimInterp {
public:
  _AfxAnimSinRange(double d, double dMin, double dMax, double period, UI_ANIMATION_SLOPE slope)
      : m_center((dMin + dMax) / 2), m_amp((dMax - dMin) / 2), m_period(period > 0 ? period : 1), m_slope(slope) {
    m_d = d;
    m_depValue = _afxDepValues;
  }
  void Init() {
    double s = m_amp != 0 ? (m_v0 - m_center) / m_amp : 0;
    s = s < -1 ? -1 : s > 1 ? 1 : s;
    m_phase = m_slope == UI_ANIMATION_SLOPE_INCREASING ? asin(s) : M_PI - asin(s);
  }
  double Value(double t) { return m_center + m_amp * sin(m_phase + 2 * M_PI * t / m_period); }
  double Velocity(double t) { return m_amp * 2 * M_PI / m_period * cos(m_phase + 2 * M_PI * t / m_period); }
  double m_center, m_amp, m_period, m_phase = 0;
  UI_ANIMATION_SLOPE m_slope;
};

// Speeds up at a constant rate for the first part, keeps the speed, and
// slows down for the last part.
class _AfxAnimAccelDecel : public _AfxAnimInterp {
public:
  _AfxAnimAccelDecel(double d, double dFinal, double ar, double dr) : m_final(dFinal) {
    m_d = d;
    if (ar < 0) ar = 0;
    if (dr < 0) dr = 0;
    if (ar + dr > 1) {
      double s = ar + dr;
      ar /= s;
      dr /= s;
    }
    m_ar = ar;
    m_dr = dr;
    m_depValue = UI_ANIMATION_DEPENDENCY_INTERMEDIATE_VALUES;
  }
  double Peak() const {
    double den = m_d * (1 - m_ar / 2 - m_dr / 2);
    return den > 0 ? (m_final - m_v0) / den : 0;
  }
  double Value(double t) {
    if (m_d <= 0) return m_final;
    double vp = Peak(), ta = m_ar * m_d, td = m_dr * m_d, tc = m_d - ta - td;
    if (t <= ta) return m_v0 + (ta > 0 ? vp * t * t / (2 * ta) : 0);
    double x = m_v0 + vp * ta / 2;
    if (t <= ta + tc) return x + vp * (t - ta);
    x += vp * tc;
    double u = t - ta - tc;
    return td > 0 ? x + vp * u - vp * u * u / (2 * td) : m_final;
  }
  double Velocity(double t) {
    double vp = Peak(), ta = m_ar * m_d, td = m_dr * m_d;
    if (t < ta) return vp * t / ta;
    if (t <= m_d - td) return vp;
    return td > 0 ? vp * (m_d - t) / td : 0;
  }
  double m_final, m_ar, m_dr;
};

class _AfxAnimReversal : public _AfxAnimInterp {
public:
  explicit _AfxAnimReversal(double d) {
    m_d = d;
    m_depValue = _afxDepAll;
    m_depVelocity = _afxDepAll;
  }
  double Value(double t) { return m_d > 0 ? m_v0 + m_vel0 * t - m_vel0 * t * t / m_d : m_v0; }
  double Velocity(double t) { return m_d > 0 ? m_vel0 - 2 * m_vel0 * t / m_d : -m_vel0; }
};

// A cubic from the initial value and velocity to the final ones.
class _AfxAnimCubic : public _AfxAnimInterp {
public:
  _AfxAnimCubic(double d, double dFinal, double dFinalVelocity) : m_final(dFinal), m_finalVel(dFinalVelocity) {
    m_d = d;
    m_depValue = UI_ANIMATION_DEPENDENCY_INTERMEDIATE_VALUES;
    m_depVelocity = UI_ANIMATION_DEPENDENCY_INTERMEDIATE_VALUES;
  }
  double Value(double t) {
    if (m_d <= 0) return m_final;
    double s = t / m_d, s2 = s * s, s3 = s2 * s;
    return (2 * s3 - 3 * s2 + 1) * m_v0 + (s3 - 2 * s2 + s) * m_d * m_vel0 + (-2 * s3 + 3 * s2) * m_final +
           (s3 - s2) * m_d * m_finalVel;
  }
  double Velocity(double t) {
    if (m_d <= 0) return m_finalVel;
    double s = t / m_d, s2 = s * s;
    return ((6 * s2 - 6 * s) * m_v0 + (-6 * s2 + 6 * s) * m_final) / m_d + (3 * s2 - 4 * s + 1) * m_vel0 +
           (3 * s2 - 2 * s) * m_finalVel;
  }
  double m_final, m_finalVel;
};

// Slows down to a stop at the final value, in at most the time given.
class _AfxAnimSmoothStop : public _AfxAnimCubic {
public:
  _AfxAnimSmoothStop(double dMax, double dFinal) : _AfxAnimCubic(dMax, dFinal, 0), m_max(dMax) {
    m_depDuration = UI_ANIMATION_DEPENDENCY_DURATION;
  }
  void Init() {
    double dist = m_final - m_v0;
    if (dist == 0 && m_vel0 == 0)
      m_d = 0;
    else if (m_vel0 != 0 && dist / m_vel0 > 0 && 2 * dist / m_vel0 < m_max)
      m_d = 2 * dist / m_vel0;
    else
      m_d = m_max;
  }
  double m_max;
};

// A parabola that ends at the final value and velocity with the
// acceleration given; the duration is where it meets the initial value.
class _AfxAnimParabolic : public _AfxAnimInterp {
public:
  _AfxAnimParabolic(double dFinal, double dFinalVelocity, double a) : m_final(dFinal), m_finalVel(dFinalVelocity), m_a(a) {
    m_depValue = UI_ANIMATION_DEPENDENCY_INTERMEDIATE_VALUES;
    m_depVelocity = UI_ANIMATION_DEPENDENCY_INTERMEDIATE_VALUES;
    m_depDuration = UI_ANIMATION_DEPENDENCY_DURATION;
  }
  void Init() {
    // a/2 d^2 - vf d + (final - v0) = 0
    double c = m_final - m_v0;
    m_d = 0;
    if (m_a == 0) {
      if (m_finalVel != 0 && c / m_finalVel > 0) m_d = c / m_finalVel;
      return;
    }
    double disc = m_finalVel * m_finalVel - 2 * m_a * c;
    if (disc < 0) return;
    double r1 = (m_finalVel - sqrt(disc)) / m_a, r2 = (m_finalVel + sqrt(disc)) / m_a;
    if (r1 > r2) {
      double r = r1;
      r1 = r2;
      r2 = r;
    }
    m_d = r1 > 0 ? r1 : r2 > 0 ? r2 : 0;
  }
  double Value(double t) {
    double u = t - m_d;
    return m_final + m_finalVel * u + m_a / 2 * u * u;
  }
  double Velocity(double t) { return m_finalVel + m_a * (t - m_d); }
  double m_final, m_finalVel, m_a;
};

// ---------------------------------------------------------------------
// A transition: an interpolator, perhaps with its initial value and
// velocity given.

class _AfxAnimTransition : public IUIAnimationTransition {
public:
  explicit _AfxAnimTransition(IUIAnimationInterpolator* pInterp) : m_pInterp(pInterp) { m_pInterp->AddRef(); }
  virtual ~_AfxAnimTransition() { m_pInterp->Release(); }
  _AFX_ANIM_IUNKNOWN(_afxIidAnimTransition, _afxIidAnimTransition)

  STDMETHOD(SetInitialValue)(double value) {
    m_dInitValue = value;
    m_bInitValue = TRUE;
    return S_OK;
  }
  STDMETHOD(SetInitialVelocity)(double velocity) {
    m_dInitVelocity = velocity;
    m_bInitVelocity = TRUE;
    return S_OK;
  }
  STDMETHOD(IsDurationKnown)() {
    UI_ANIMATION_DEPENDENCIES dep = UI_ANIMATION_DEPENDENCY_NONE;
    m_pInterp->GetDependencies(NULL, NULL, &dep);
    if (dep == UI_ANIMATION_DEPENDENCY_NONE) return S_OK;
    if (m_bInitValue && m_bInitVelocity) {
      m_pInterp->SetInitialValueAndVelocity(m_dInitValue, m_dInitVelocity);
      return S_OK;
    }
    return S_FALSE;
  }
  STDMETHOD(GetDuration)(double* duration) {
    if (duration == NULL) return E_POINTER;
    if (IsDurationKnown() != S_OK) return _AFX_ANIM_E_FAIL;
    return m_pInterp->GetDuration(duration);
  }

  IUIAnimationInterpolator* m_pInterp;
  BOOL m_bInitValue = FALSE, m_bInitVelocity = FALSE;
  double m_dInitValue = 0, m_dInitVelocity = 0;
  IUnknown* m_pStoryboard = NULL;  // the storyboard it was added to, not held
};

static _AfxAnimTransition* _AfxAnimFromTransition(IUIAnimationTransition* p) {
  // Only the library's own transitions go into its storyboards.
  return static_cast<_AfxAnimTransition*>(p);
}

static HRESULT _AfxAnimNewTransition(_AfxAnimInterp* pInterp, IUIAnimationTransition** ppTransition) {
  if (ppTransition == NULL) {
    pInterp->Release();
    return E_POINTER;
  }
  *ppTransition = new _AfxAnimTransition(pInterp);
  pInterp->Release();
  return S_OK;
}

class _AfxAnimLibrary : public IUIAnimationTransitionLibrary {
public:
  virtual ~_AfxAnimLibrary() {}
  _AFX_ANIM_IUNKNOWN(_afxIidAnimLibrary, _afxIidAnimLibrary)

  STDMETHOD(CreateInstantaneousTransition)(double finalValue, IUIAnimationTransition** pp) {
    return _AfxAnimNewTransition(new _AfxAnimInstantaneous(finalValue), pp);
  }
  STDMETHOD(CreateConstantTransition)(double duration, IUIAnimationTransition** pp) {
    return _AfxAnimNewTransition(new _AfxAnimConstant(duration), pp);
  }
  STDMETHOD(CreateDiscreteTransition)(double delay, double finalValue, double hold, IUIAnimationTransition** pp) {
    return _AfxAnimNewTransition(new _AfxAnimDiscrete(delay, finalValue, hold), pp);
  }
  STDMETHOD(CreateLinearTransition)(double duration, double finalValue, IUIAnimationTransition** pp) {
    return _AfxAnimNewTransition(new _AfxAnimLinear(duration, finalValue), pp);
  }
  STDMETHOD(CreateLinearTransitionFromSpeed)(double speed, double finalValue, IUIAnimationTransition** pp) {
    if (speed <= 0) return E_INVALIDARG;
    return _AfxAnimNewTransition(new _AfxAnimLinear(0, finalValue, speed), pp);
  }
  STDMETHOD(CreateSinusoidalTransitionFromVelocity)(double duration, double period, IUIAnimationTransition** pp) {
    return _AfxAnimNewTransition(new _AfxAnimSinVelocity(duration, period), pp);
  }
  STDMETHOD(CreateSinusoidalTransitionFromRange)(double duration, double minimumValue, double maximumValue,
                                                 double period, UI_ANIMATION_SLOPE slope, IUIAnimationTransition** pp) {
    return _AfxAnimNewTransition(new _AfxAnimSinRange(duration, minimumValue, maximumValue, period, slope), pp);
  }
  STDMETHOD(CreateAccelerateDecelerateTransition)(double duration, double finalValue, double accelerationRatio,
                                                  double decelerationRatio, IUIAnimationTransition** pp) {
    return _AfxAnimNewTransition(new _AfxAnimAccelDecel(duration, finalValue, accelerationRatio, decelerationRatio),
                                 pp);
  }
  STDMETHOD(CreateReversalTransition)(double duration, IUIAnimationTransition** pp) {
    return _AfxAnimNewTransition(new _AfxAnimReversal(duration), pp);
  }
  STDMETHOD(CreateCubicTransition)(double duration, double finalValue, double finalVelocity,
                                   IUIAnimationTransition** pp) {
    return _AfxAnimNewTransition(new _AfxAnimCubic(duration, finalValue, finalVelocity), pp);
  }
  STDMETHOD(CreateSmoothStopTransition)(double maximumDuration, double finalValue, IUIAnimationTransition** pp) {
    return _AfxAnimNewTransition(new _AfxAnimSmoothStop(maximumDuration, finalValue), pp);
  }
  STDMETHOD(CreateParabolicTransitionFromAcceleration)(double finalValue, double finalVelocity, double acceleration,
                                                       IUIAnimationTransition** pp) {
    return _AfxAnimNewTransition(new _AfxAnimParabolic(finalValue, finalVelocity, acceleration), pp);
  }
};

class _AfxAnimFactory : public IUIAnimationTransitionFactory {
public:
  virtual ~_AfxAnimFactory() {}
  _AFX_ANIM_IUNKNOWN(_afxIidAnimFactory, _afxIidAnimFactory)

  STDMETHOD(CreateTransition)(IUIAnimationInterpolator* pInterp, IUIAnimationTransition** pp) {
    if (pp == NULL) return E_POINTER;
    *pp = NULL;
    if (pInterp == NULL) return E_INVALIDARG;
    *pp = new _AfxAnimTransition(pInterp);
    return S_OK;
  }
};

// ---------------------------------------------------------------------
// The manager, its variables and storyboards

class _AfxAnimManager;
class _AfxAnimStoryboard;

class _AfxAnimVariable : public IUIAnimationVariable {
public:
  _AfxAnimVariable(_AfxAnimManager* pManager, double dValue);
  virtual ~_AfxAnimVariable();
  _AFX_ANIM_IUNKNOWN(_afxIidAnimVariable, _afxIidAnimVariable)

  STDMETHOD(GetValue)(double* value) {
    if (value == NULL) return E_POINTER;
    *value = m_dValue;
    return S_OK;
  }
  STDMETHOD(GetFinalValue)(double* value) {
    if (value == NULL) return E_POINTER;
    *value = m_dFinal;
    return S_OK;
  }
  STDMETHOD(GetPreviousValue)(double* value) {
    if (value == NULL) return E_POINTER;
    *value = m_dPrevious;
    return S_OK;
  }
  STDMETHOD(GetIntegerValue)(int* value) {
    if (value == NULL) return E_POINTER;
    *value = Round(m_dValue);
    return S_OK;
  }
  STDMETHOD(GetFinalIntegerValue)(int* value) {
    if (value == NULL) return E_POINTER;
    *value = Round(m_dFinal);
    return S_OK;
  }
  STDMETHOD(GetPreviousIntegerValue)(int* value) {
    if (value == NULL) return E_POINTER;
    *value = Round(m_dPrevious);
    return S_OK;
  }
  STDMETHOD(GetCurrentStoryboard)(IUIAnimationStoryboard** storyboard);
  STDMETHOD(SetLowerBound)(double bound) {
    m_dLower = bound;
    m_bLower = TRUE;
    return S_OK;
  }
  STDMETHOD(SetUpperBound)(double bound) {
    m_dUpper = bound;
    m_bUpper = TRUE;
    return S_OK;
  }
  STDMETHOD(SetRoundingMode)(UI_ANIMATION_ROUNDING_MODE mode) {
    m_rounding = mode;
    return S_OK;
  }
  STDMETHOD(SetTag)(IUnknown* object, unsigned int id) {
    _AfxAnimSet(m_pTagObject, object);
    m_nTag = id;
    return S_OK;
  }
  STDMETHOD(GetTag)(IUnknown** object, unsigned int* id) {
    if (object != NULL) {
      *object = m_pTagObject;
      if (m_pTagObject != NULL) m_pTagObject->AddRef();
    }
    if (id != NULL) *id = m_nTag;
    return S_OK;
  }
  STDMETHOD(SetVariableChangeHandler)(IUIAnimationVariableChangeHandler* handler) {
    _AfxAnimSet(m_pChange, handler);
    return S_OK;
  }
  STDMETHOD(SetVariableIntegerChangeHandler)(IUIAnimationVariableIntegerChangeHandler* handler) {
    _AfxAnimSet(m_pIntChange, handler);
    return S_OK;
  }

  int Round(double d) const {
    if (m_rounding == UI_ANIMATION_ROUNDING_FLOOR) return (int)floor(d);
    if (m_rounding == UI_ANIMATION_ROUNDING_CEILING) return (int)ceil(d);
    return (int)floor(d + 0.5);
  }
  double Clamp(double d) const {
    if (m_bLower && d < m_dLower) d = m_dLower;
    if (m_bUpper && d > m_dUpper) d = m_dUpper;
    return d;
  }
  // The new value from a storyboard; TRUE if it changed.
  BOOL SetValue(double dValue, double dVelocity, IUIAnimationStoryboard* pStoryboard) {
    dValue = Clamp(dValue);
    m_dVelocity = dVelocity;
    if (dValue == m_dValue) return FALSE;
    double dPrev = m_dValue;
    int nPrev = Round(dPrev);
    m_dPrevious = dPrev;
    m_dValue = dValue;
    AddRef();
    if (m_pChange != NULL) m_pChange->OnValueChanged(pStoryboard, this, dValue, dPrev);
    if (m_pIntChange != NULL && Round(dValue) != nPrev)
      m_pIntChange->OnIntegerValueChanged(pStoryboard, this, Round(dValue), nPrev);
    Release();
    return TRUE;
  }

  _AfxAnimManager* m_pManager;
  double m_dValue, m_dPrevious, m_dFinal, m_dVelocity = 0;
  double m_dLower = 0, m_dUpper = 0;
  BOOL m_bLower = FALSE, m_bUpper = FALSE;
  UI_ANIMATION_ROUNDING_MODE m_rounding = UI_ANIMATION_ROUNDING_NEAREST;
  IUnknown* m_pTagObject = NULL;
  unsigned int m_nTag = 0;
  IUIAnimationVariableChangeHandler* m_pChange = NULL;
  IUIAnimationVariableIntegerChangeHandler* m_pIntChange = NULL;
  _AfxAnimStoryboard* m_pCurrent = NULL;  // the storyboard playing it, not held
};

// A keyframe: the storyboard's start, the end of a transition, or an
// offset from another keyframe.
struct _AfxAnimKeyframe {
  int nKind;  // 0 at an offset, 1 after a transition
  _AfxAnimKeyframe* pBase;
  double dOffset;
  int nEntry;  // the transition it follows
  double dTime;
};

struct _AfxAnimEntry {
  _AfxAnimVariable* pVar;
  _AfxAnimTransition* pTrans;
  _AfxAnimKeyframe* pStart;
  _AfxAnimKeyframe* pEnd;
  double t0, t1, dFinal, dFinalVel;
};

class _AfxAnimStoryboard : public IUIAnimationStoryboard {
public:
  explicit _AfxAnimStoryboard(_AfxAnimManager* pManager);
  virtual ~_AfxAnimStoryboard();
  _AFX_ANIM_IUNKNOWN(_afxIidAnimStoryboard, _afxIidAnimStoryboard)

  STDMETHOD(AddTransition)(IUIAnimationVariable* variable, IUIAnimationTransition* transition) {
    return _Add(variable, transition, NULL, NULL);
  }
  STDMETHOD(AddKeyframeAtOffset)(UI_ANIMATION_KEYFRAME existing, double offset, UI_ANIMATION_KEYFRAME* keyframe) {
    if (keyframe == NULL) return E_POINTER;
    if (m_status != UI_ANIMATION_STORYBOARD_BUILDING) return _AFX_ANIM_E_STATE;
    _AfxAnimKeyframe* pBase = _Keyframe(existing);
    if (existing != UI_ANIMATION_KEYFRAME_STORYBOARD_START && pBase == NULL) return E_INVALIDARG;
    _AfxAnimKeyframe* pKey = new _AfxAnimKeyframe;
    pKey->nKind = 0;
    pKey->pBase = pBase;
    pKey->dOffset = offset;
    pKey->nEntry = -1;
    pKey->dTime = 0;
    m_arKeyframes.Add(pKey);
    *keyframe = (UI_ANIMATION_KEYFRAME)pKey;
    return S_OK;
  }
  STDMETHOD(AddKeyframeAfterTransition)(IUIAnimationTransition* transition, UI_ANIMATION_KEYFRAME* keyframe) {
    if (keyframe == NULL) return E_POINTER;
    if (m_status != UI_ANIMATION_STORYBOARD_BUILDING) return _AFX_ANIM_E_STATE;
    for (int i = 0; i < m_arEntries.GetSize(); i++) {
      if (m_arEntries[i]->pTrans == (_AfxAnimTransition*)transition) {
        _AfxAnimKeyframe* pKey = new _AfxAnimKeyframe;
        pKey->nKind = 1;
        pKey->pBase = NULL;
        pKey->dOffset = 0;
        pKey->nEntry = i;
        pKey->dTime = 0;
        m_arKeyframes.Add(pKey);
        *keyframe = (UI_ANIMATION_KEYFRAME)pKey;
        return S_OK;
      }
    }
    return E_INVALIDARG;
  }
  STDMETHOD(AddTransitionAtKeyframe)(IUIAnimationVariable* variable, IUIAnimationTransition* transition,
                                     UI_ANIMATION_KEYFRAME startKeyframe) {
    _AfxAnimKeyframe* pStart = _Keyframe(startKeyframe);
    if (startKeyframe != UI_ANIMATION_KEYFRAME_STORYBOARD_START && pStart == NULL) return E_INVALIDARG;
    return _Add(variable, transition, pStart != NULL ? pStart : &m_kfStart, NULL);
  }
  STDMETHOD(AddTransitionBetweenKeyframes)(IUIAnimationVariable* variable, IUIAnimationTransition* transition,
                                           UI_ANIMATION_KEYFRAME startKeyframe, UI_ANIMATION_KEYFRAME endKeyframe) {
    _AfxAnimKeyframe* pStart = _Keyframe(startKeyframe);
    _AfxAnimKeyframe* pEnd = _Keyframe(endKeyframe);
    if ((startKeyframe != UI_ANIMATION_KEYFRAME_STORYBOARD_START && pStart == NULL) || pEnd == NULL)
      return E_INVALIDARG;
    return _Add(variable, transition, pStart != NULL ? pStart : &m_kfStart, pEnd);
  }
  STDMETHOD(RepeatBetweenKeyframes)(UI_ANIMATION_KEYFRAME startKeyframe, UI_ANIMATION_KEYFRAME endKeyframe,
                                    int repetitionCount) {
    if (m_status != UI_ANIMATION_STORYBOARD_BUILDING) return _AFX_ANIM_E_STATE;
    if (m_pRepeatStart != NULL) return _AFX_ANIM_E_FAIL;  // one repeat here
    _AfxAnimKeyframe* pStart = _Keyframe(startKeyframe);
    _AfxAnimKeyframe* pEnd = _Keyframe(endKeyframe);
    if ((startKeyframe != UI_ANIMATION_KEYFRAME_STORYBOARD_START && pStart == NULL) || pEnd == NULL)
      return E_INVALIDARG;
    m_pRepeatStart = pStart != NULL ? pStart : &m_kfStart;
    m_pRepeatEnd = pEnd;
    m_nRepeat = repetitionCount;
    return S_OK;
  }
  STDMETHOD(HoldVariable)(IUIAnimationVariable* variable) {
    if (variable == NULL) return E_INVALIDARG;
    if (m_status != UI_ANIMATION_STORYBOARD_BUILDING) return _AFX_ANIM_E_STATE;
    _AddVar((_AfxAnimVariable*)variable);
    return S_OK;
  }
  STDMETHOD(SetLongestAcceptableDelay)(double delay) {
    m_dLongestDelay = delay;
    return S_OK;
  }
  STDMETHOD(Schedule)(double timeNow, UI_ANIMATION_SCHEDULING_RESULT* result);
  STDMETHOD(Conclude)() {
    if (m_nRepeat < 0) m_bConclude = TRUE;
    return S_OK;
  }
  STDMETHOD(Finish)(double completionDeadline);
  STDMETHOD(Abandon)();
  STDMETHOD(SetTag)(IUnknown* object, unsigned int id) {
    _AfxAnimSet(m_pTagObject, object);
    m_nTag = id;
    return S_OK;
  }
  STDMETHOD(GetTag)(IUnknown** object, unsigned int* id) {
    if (object != NULL) {
      *object = m_pTagObject;
      if (m_pTagObject != NULL) m_pTagObject->AddRef();
    }
    if (id != NULL) *id = m_nTag;
    return S_OK;
  }
  STDMETHOD(GetStatus)(UI_ANIMATION_STORYBOARD_STATUS* status) {
    if (status == NULL) return E_POINTER;
    *status = m_status;
    return S_OK;
  }
  STDMETHOD(GetElapsedTime)(double* elapsedTime) {
    if (elapsedTime == NULL) return E_POINTER;
    *elapsedTime = m_status == UI_ANIMATION_STORYBOARD_PLAYING || m_status == UI_ANIMATION_STORYBOARD_FINISHED
                       ? m_dElapsed
                       : 0;
    return S_OK;
  }
  STDMETHOD(SetStoryboardEventHandler)(IUIAnimationStoryboardEventHandler* handler) {
    _AfxAnimSet(m_pHandler, handler);
    return S_OK;
  }

  HRESULT _Add(IUIAnimationVariable* variable, IUIAnimationTransition* transition, _AfxAnimKeyframe* pStart,
               _AfxAnimKeyframe* pEnd) {
    if (variable == NULL || transition == NULL) return E_INVALIDARG;
    if (m_status != UI_ANIMATION_STORYBOARD_BUILDING) return _AFX_ANIM_E_STATE;
    _AfxAnimTransition* pTrans = _AfxAnimFromTransition(transition);
    if (pTrans->m_pStoryboard != NULL) return _AFX_ANIM_E_FAIL;  // in a storyboard already
    pTrans->m_pStoryboard = this;
    _AfxAnimEntry* pEntry = new _AfxAnimEntry;
    pEntry->pVar = (_AfxAnimVariable*)variable;
    pEntry->pVar->AddRef();
    pEntry->pTrans = pTrans;
    pTrans->AddRef();
    pEntry->pStart = pStart;
    pEntry->pEnd = pEnd;
    pEntry->t0 = pEntry->t1 = pEntry->dFinal = pEntry->dFinalVel = 0;
    m_arEntries.Add(pEntry);
    _AddVar(pEntry->pVar);
    return S_OK;
  }
  void _AddVar(_AfxAnimVariable* pVar) {
    for (int i = 0; i < m_arVars.GetSize(); i++)
      if (m_arVars[i] == pVar) return;
    pVar->AddRef();
    m_arVars.Add(pVar);
    m_arStartValue.Add(0);
    m_arTrimmed.Add(FALSE);
  }
  _AfxAnimKeyframe* _Keyframe(UI_ANIMATION_KEYFRAME key) {
    if (key == UI_ANIMATION_KEYFRAME_STORYBOARD_START || key == NULL) return NULL;
    for (int i = 0; i < m_arKeyframes.GetSize(); i++)
      if ((UI_ANIMATION_KEYFRAME)m_arKeyframes[i] == key) return m_arKeyframes[i];
    return NULL;
  }
  double _KeyTime(_AfxAnimKeyframe* pKey) {
    if (pKey == NULL || pKey == &m_kfStart) return 0;
    if (pKey->nKind == 1) return m_arEntries[pKey->nEntry]->t1;
    return _KeyTime(pKey->pBase) + pKey->dOffset;
  }
  int _VarIndex(_AfxAnimVariable* pVar) const {
    for (int i = 0; i < m_arVars.GetSize(); i++)
      if (m_arVars[i] == pVar) return i;
    return -1;
  }
  // The variable's value and velocity at time t of the storyboard's own
  // time, from the first nUpTo transitions (all for -1): the transition
  // that started last by then gives it, or the value it started with.
  double _Eval(int nVar, double t, double* pVelocity, int nUpTo) {
    _AfxAnimVariable* pVar = m_arVars[nVar];
    int nCount = nUpTo < 0 ? (int)m_arEntries.GetSize() : nUpTo;
    _AfxAnimEntry* pBest = NULL;
    for (int i = 0; i < nCount; i++) {
      _AfxAnimEntry* p = m_arEntries[i];
      if (p->pVar == pVar && p->t0 <= t && (pBest == NULL || p->t0 >= pBest->t0)) pBest = p;
    }
    double d, vel;
    if (pBest == NULL) {
      d = m_arStartValue[nVar];
      vel = m_arStartVelocity[nVar];
    } else if (t < pBest->t1) {
      pBest->pTrans->m_pInterp->InterpolateValue(t - pBest->t0, &d);
      pBest->pTrans->m_pInterp->InterpolateVelocity(t - pBest->t0, &vel);
    } else {
      d = pBest->dFinal;
      vel = t == pBest->t1 ? pBest->dFinalVel : 0;  // moving on into the next transition
    }
    if (pVelocity != NULL) *pVelocity = vel;
    return d;
  }
  // The transitions' times, values and durations, as the storyboard starts.
  void _Resolve() {
    m_arStartVelocity.SetSize(m_arVars.GetSize());
    CArray<double, double> arCursor;
    arCursor.SetSize(m_arVars.GetSize());
    for (int i = 0; i < m_arVars.GetSize(); i++) {
      m_arStartValue[i] = m_arVars[i]->m_dValue;
      m_arStartVelocity[i] = m_arVars[i]->m_pCurrent != NULL ? m_arVars[i]->m_dVelocity : 0;
      arCursor[i] = 0;
    }
    for (int i = 0; i < m_arEntries.GetSize(); i++) {
      _AfxAnimEntry* p = m_arEntries[i];
      int nVar = _VarIndex(p->pVar);
      double t0 = p->pStart != NULL ? _KeyTime(p->pStart) : arCursor[nVar];
      double vel = 0;
      double v0 = _Eval(nVar, t0, &vel, i);
      _AfxAnimTransition* pTrans = p->pTrans;
      if (pTrans->m_bInitValue) v0 = pTrans->m_dInitValue;
      if (pTrans->m_bInitVelocity) vel = pTrans->m_dInitVelocity;
      pTrans->m_pInterp->SetInitialValueAndVelocity(v0, vel);
      if (p->pEnd != NULL) {
        double t1 = _KeyTime(p->pEnd);
        pTrans->m_pInterp->SetDuration(t1 > t0 ? t1 - t0 : 0);
      }
      double d = 0;
      pTrans->m_pInterp->GetDuration(&d);
      if (d < 0) d = 0;
      p->t0 = t0;
      p->t1 = t0 + d;
      pTrans->m_pInterp->InterpolateValue(d, &p->dFinal);
      pTrans->m_pInterp->InterpolateVelocity(d, &p->dFinalVel);
      if (p->t1 > arCursor[nVar]) arCursor[nVar] = p->t1;
    }
    m_dEnd = 0;
    for (int i = 0; i < m_arEntries.GetSize(); i++)
      if (m_arEntries[i]->t1 > m_dEnd) m_dEnd = m_arEntries[i]->t1;
    for (int i = 0; i < m_arKeyframes.GetSize(); i++) {
      m_arKeyframes[i]->dTime = _KeyTime(m_arKeyframes[i]);
      if (m_arKeyframes[i]->dTime > m_dEnd) m_dEnd = m_arKeyframes[i]->dTime;
    }
    if (m_pRepeatStart != NULL) {
      m_dRepeatStart = _KeyTime(m_pRepeatStart);
      m_dRepeatLength = _KeyTime(m_pRepeatEnd) - m_dRepeatStart;
      if (m_dRepeatLength <= 0) m_pRepeatStart = NULL;
    }
    for (int i = 0; i < m_arVars.GetSize(); i++) {
      double vel;
      m_arVars[i]->m_dFinal = m_arVars[i]->Clamp(_Eval(i, m_dEnd, &vel, -1));
    }
  }
  // The storyboard's time for the time since it started: repeats folded.
  double _Map(double t, BOOL* pbDone) {
    *pbDone = FALSE;
    if (m_pRepeatStart == NULL || t < m_dRepeatStart) {
      *pbDone = t >= m_dEnd;
      return t < m_dEnd ? t : m_dEnd;
    }
    double u = t - m_dRepeatStart;
    int nIter = (int)floor(u / m_dRepeatLength);
    int nCount = m_nRepeat;
    if (nCount < 0) {
      if (!m_bConclude) return m_dRepeatStart + fmod(u, m_dRepeatLength);
      if (m_nConcludeAt < 0) m_nConcludeAt = nIter + 1;
      nCount = m_nConcludeAt;
    }
    if (nIter < nCount) return m_dRepeatStart + fmod(u, m_dRepeatLength);
    double tc = t - (nCount - 1) * m_dRepeatLength;
    if (nCount == 0) tc = t;  // no passes: as if not repeated
    *pbDone = tc >= m_dEnd;
    return tc < m_dEnd ? tc : m_dEnd;
  }
  void _SetStatus(UI_ANIMATION_STORYBOARD_STATUS status) {
    UI_ANIMATION_STORYBOARD_STATUS prev = m_status;
    if (prev == status) return;
    m_status = status;
    if (m_pHandler != NULL) m_pHandler->OnStoryboardStatusChanged(this, status, prev);
  }
  void _Start() {
    _Resolve();
    for (int i = 0; i < m_arVars.GetSize(); i++)
      if (!m_arTrimmed[i]) m_arVars[i]->m_pCurrent = this;
    _SetStatus(UI_ANIMATION_STORYBOARD_PLAYING);
  }
  // Values for time t since the start; TRUE if any changed. *pbDone when
  // the storyboard is over.
  BOOL _Update(double t, BOOL* pbDone) {
    m_dElapsed = t;
    double tm = _Map(t, pbDone);
    BOOL bChanged = FALSE;
    for (int i = 0; i < m_arVars.GetSize(); i++) {
      if (m_arTrimmed[i]) continue;
      double vel = 0;
      double d = _Eval(i, tm, &vel, -1);
      if (*pbDone) vel = 0;
      if (m_arVars[i]->SetValue(d, vel, this)) bChanged = TRUE;
    }
    return bChanged;
  }
  void _Release() {
    for (int i = 0; i < m_arVars.GetSize(); i++)
      if (m_arVars[i]->m_pCurrent == this) m_arVars[i]->m_pCurrent = NULL;
  }

  _AfxAnimManager* m_pManager;
  UI_ANIMATION_STORYBOARD_STATUS m_status = UI_ANIMATION_STORYBOARD_BUILDING;
  CArray<_AfxAnimEntry*, _AfxAnimEntry*> m_arEntries;
  CArray<_AfxAnimKeyframe*, _AfxAnimKeyframe*> m_arKeyframes;
  _AfxAnimKeyframe m_kfStart;
  CArray<_AfxAnimVariable*, _AfxAnimVariable*> m_arVars;
  CArray<double, double> m_arStartValue, m_arStartVelocity;
  CArray<BOOL, BOOL> m_arTrimmed;
  _AfxAnimKeyframe *m_pRepeatStart = NULL, *m_pRepeatEnd = NULL;
  int m_nRepeat = 0, m_nConcludeAt = -1;
  BOOL m_bConclude = FALSE;
  double m_dRepeatStart = 0, m_dRepeatLength = 0;
  double m_dStart = 0, m_dEnd = 0, m_dElapsed = 0, m_dLongestDelay = -1;
  IUnknown* m_pTagObject = NULL;
  unsigned int m_nTag = 0;
  IUIAnimationStoryboardEventHandler* m_pHandler = NULL;
};

class _AfxAnimManager : public IUIAnimationManager, public IUIAnimationTimerUpdateHandler {
public:
  _AfxAnimManager() {}
  virtual ~_AfxAnimManager() { Shutdown(); }

  STDMETHOD(QueryInterface)(REFIID riid, void** ppv) {
    if (ppv == NULL) return E_POINTER;
    if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, _afxIidAnimManager))
      *ppv = static_cast<IUIAnimationManager*>(this);
    else if (IsEqualIID(riid, _afxIidAnimTimerUpdate))
      *ppv = static_cast<IUIAnimationTimerUpdateHandler*>(this);
    else {
      *ppv = NULL;
      return E_NOINTERFACE;
    }
    AddRef();
    return S_OK;
  }
  STDMETHOD_(ULONG, AddRef)() { return ++m_nRef; }
  STDMETHOD_(ULONG, Release)() {
    ULONG n = --m_nRef;
    if (n == 0) delete this;
    return n;
  }
  ULONG m_nRef = 1;

  STDMETHOD(CreateAnimationVariable)(double initialValue, IUIAnimationVariable** variable) {
    if (variable == NULL) return E_POINTER;
    *variable = new _AfxAnimVariable(this, initialValue);
    return S_OK;
  }
  STDMETHOD(ScheduleTransition)(IUIAnimationVariable* variable, IUIAnimationTransition* transition, double timeNow) {
    IUIAnimationStoryboard* pStoryboard = NULL;
    CreateStoryboard(&pStoryboard);
    HRESULT hr = pStoryboard->AddTransition(variable, transition);
    if (SUCCEEDED(hr)) hr = pStoryboard->Schedule(timeNow, NULL);
    pStoryboard->Release();
    return hr;
  }
  STDMETHOD(CreateStoryboard)(IUIAnimationStoryboard** storyboard) {
    if (storyboard == NULL) return E_POINTER;
    *storyboard = new _AfxAnimStoryboard(this);
    return S_OK;
  }
  STDMETHOD(FinishAllStoryboards)(double completionDeadline) {
    while (m_arScheduled.GetSize() > 0) m_arScheduled[0]->Finish(completionDeadline);
    return S_OK;
  }
  STDMETHOD(AbandonAllStoryboards)() {
    while (m_arScheduled.GetSize() > 0) m_arScheduled[0]->Abandon();
    return S_OK;
  }
  STDMETHOD(Update)(double timeNow, UI_ANIMATION_UPDATE_RESULT* updateResult);
  STDMETHOD(GetVariableFromTag)(IUnknown* object, UINT32 id, IUIAnimationVariable** variable) {
    if (variable == NULL) return E_POINTER;
    *variable = NULL;
    for (int i = 0; i < m_arVariables.GetSize(); i++) {
      if (m_arVariables[i]->m_pTagObject == object && m_arVariables[i]->m_nTag == id) {
        *variable = m_arVariables[i];
        (*variable)->AddRef();
        return S_OK;
      }
    }
    return _AFX_ANIM_E_FAIL;
  }
  STDMETHOD(GetStoryboardFromTag)(IUnknown* object, UINT32 id, IUIAnimationStoryboard** storyboard) {
    if (storyboard == NULL) return E_POINTER;
    *storyboard = NULL;
    for (int i = 0; i < m_arStoryboards.GetSize(); i++) {
      if (m_arStoryboards[i]->m_pTagObject == object && m_arStoryboards[i]->m_nTag == id) {
        *storyboard = m_arStoryboards[i];
        (*storyboard)->AddRef();
        return S_OK;
      }
    }
    return _AFX_ANIM_E_FAIL;
  }
  STDMETHOD(GetStatus)(UI_ANIMATION_MANAGER_STATUS* status) {
    if (status == NULL) return E_POINTER;
    *status = m_status;
    return S_OK;
  }
  STDMETHOD(SetAnimationMode)(UI_ANIMATION_MODE mode) {
    m_mode = mode;
    return S_OK;
  }
  STDMETHOD(Pause)() {
    if (!m_bPaused) {
      m_bPaused = TRUE;
      m_bPauseStart = FALSE;
    }
    return S_OK;
  }
  STDMETHOD(Resume)() {
    m_bPaused = FALSE;
    return S_OK;
  }
  STDMETHOD(SetManagerEventHandler)(IUIAnimationManagerEventHandler* handler) {
    _AfxAnimSet(m_pHandler, handler);
    return S_OK;
  }
  STDMETHOD(SetCancelPriorityComparison)(IUIAnimationPriorityComparison* comparison) {
    _AfxAnimSet(m_pCancel, comparison);
    return S_OK;
  }
  STDMETHOD(SetTrimPriorityComparison)(IUIAnimationPriorityComparison* comparison) {
    _AfxAnimSet(m_pTrim, comparison);
    return S_OK;
  }
  STDMETHOD(SetCompressPriorityComparison)(IUIAnimationPriorityComparison* comparison) {
    _AfxAnimSet(m_pCompress, comparison);
    return S_OK;
  }
  STDMETHOD(SetConcludePriorityComparison)(IUIAnimationPriorityComparison* comparison) {
    _AfxAnimSet(m_pConclude, comparison);
    return S_OK;
  }
  STDMETHOD(SetDefaultLongestAcceptableDelay)(double delay) {
    m_dLongestDelay = delay;
    return S_OK;
  }
  STDMETHOD(Shutdown)() {
    AbandonAllStoryboards();
    _AfxAnimSet(m_pHandler, (IUIAnimationManagerEventHandler*)NULL);
    _AfxAnimSet(m_pCancel, (IUIAnimationPriorityComparison*)NULL);
    _AfxAnimSet(m_pTrim, (IUIAnimationPriorityComparison*)NULL);
    _AfxAnimSet(m_pCompress, (IUIAnimationPriorityComparison*)NULL);
    _AfxAnimSet(m_pConclude, (IUIAnimationPriorityComparison*)NULL);
    _AfxAnimSet(m_pClient, (IUIAnimationTimerClientEventHandler*)NULL);
    return S_OK;
  }

  // IUIAnimationTimerUpdateHandler
  STDMETHOD(OnUpdate)(double timeNow, UI_ANIMATION_UPDATE_RESULT* result) { return Update(timeNow, result); }
  STDMETHOD(SetTimerClientEventHandler)(IUIAnimationTimerClientEventHandler* handler) {
    _AfxAnimSet(m_pClient, handler);
    return S_OK;
  }
  STDMETHOD(ClearTimerClientEventHandler)() {
    _AfxAnimSet(m_pClient, (IUIAnimationTimerClientEventHandler*)NULL);
    return S_OK;
  }

  // The storyboard is scheduled: what it conflicts with gives way.
  UI_ANIMATION_SCHEDULING_RESULT _Schedule(_AfxAnimStoryboard* pNew, double timeNow) {
    pNew->m_dStart = timeNow;
    for (int i = 0; i < m_arScheduled.GetSize(); i++) {
      _AfxAnimStoryboard* pOld = m_arScheduled[i];
      BOOL bConflict = FALSE;
      for (int j = 0; j < pNew->m_arVars.GetSize() && !bConflict; j++) {
        int n = pOld->_VarIndex(pNew->m_arVars[j]);
        if (n >= 0 && !pOld->m_arTrimmed[n]) bConflict = TRUE;
      }
      if (!bConflict) continue;
      BOOL bCustom = m_pCancel != NULL || m_pTrim != NULL || m_pConclude != NULL || m_pCompress != NULL;
      if (m_pCancel != NULL && pOld->m_status == UI_ANIMATION_STORYBOARD_SCHEDULED &&
          m_pCancel->HasPriority(pOld, pNew, UI_ANIMATION_PRIORITY_EFFECT_FAILURE) == S_OK) {
        pOld->AddRef();
        _Remove(pOld);
        pOld->_SetStatus(UI_ANIMATION_STORYBOARD_CANCELLED);
        pOld->Release();
        i--;
      } else if (!bCustom || (m_pTrim != NULL &&
                              m_pTrim->HasPriority(pOld, pNew, UI_ANIMATION_PRIORITY_EFFECT_FAILURE) == S_OK)) {
        // The new storyboard takes the variables it shares.
        for (int j = 0; j < pNew->m_arVars.GetSize(); j++) {
          int n = pOld->_VarIndex(pNew->m_arVars[j]);
          if (n >= 0) {
            pOld->m_arTrimmed[n] = TRUE;
            if (pOld->m_arVars[n]->m_pCurrent == pOld) pOld->m_arVars[n]->m_pCurrent = NULL;
          }
        }
      } else {
        // It waits for the other to end.
        if (m_pConclude != NULL && m_pConclude->HasPriority(pOld, pNew, UI_ANIMATION_PRIORITY_EFFECT_DELAY) == S_OK)
          pOld->Conclude();
        pNew->m_dStart = -1;  // after the others
      }
    }
    pNew->AddRef();
    m_arScheduled.Add(pNew);
    pNew->_SetStatus(UI_ANIMATION_STORYBOARD_SCHEDULED);
    _SetStatus(UI_ANIMATION_MANAGER_BUSY);
    return pNew->m_dStart >= 0 ? UI_ANIMATION_SCHEDULING_SUCCEEDED : UI_ANIMATION_SCHEDULING_DEFERRED;
  }
  void _Remove(_AfxAnimStoryboard* p) {
    for (int i = 0; i < m_arScheduled.GetSize(); i++) {
      if (m_arScheduled[i] == p) {
        m_arScheduled.RemoveAt(i);
        p->_Release();
        p->Release();
        break;
      }
    }
    if (m_arScheduled.GetSize() == 0) _SetStatus(UI_ANIMATION_MANAGER_IDLE);
  }
  void _SetStatus(UI_ANIMATION_MANAGER_STATUS status) {
    UI_ANIMATION_MANAGER_STATUS prev = m_status;
    if (prev == status) return;
    m_status = status;
    AddRef();
    if (m_pHandler != NULL) m_pHandler->OnManagerStatusChanged(status, prev);
    if (m_pClient != NULL)
      m_pClient->OnTimerClientStatusChanged(
          status == UI_ANIMATION_MANAGER_BUSY ? UI_ANIMATION_TIMER_CLIENT_BUSY : UI_ANIMATION_TIMER_CLIENT_IDLE,
          prev == UI_ANIMATION_MANAGER_BUSY ? UI_ANIMATION_TIMER_CLIENT_BUSY : UI_ANIMATION_TIMER_CLIENT_IDLE);
    Release();
  }

  UI_ANIMATION_MANAGER_STATUS m_status = UI_ANIMATION_MANAGER_IDLE;
  UI_ANIMATION_MODE m_mode = UI_ANIMATION_MODE_SYSTEM_DEFAULT;
  BOOL m_bPaused = FALSE, m_bPauseStart = FALSE, m_bUpdated = FALSE;
  double m_dPausedAt = 0, m_dLastUpdate = 0, m_dLongestDelay = -1;
  CArray<_AfxAnimStoryboard*, _AfxAnimStoryboard*> m_arScheduled;   // held
  CArray<_AfxAnimStoryboard*, _AfxAnimStoryboard*> m_arStoryboards;  // all, not held
  CArray<_AfxAnimVariable*, _AfxAnimVariable*> m_arVariables;        // all, not held
  IUIAnimationManagerEventHandler* m_pHandler = NULL;
  IUIAnimationPriorityComparison *m_pCancel = NULL, *m_pTrim = NULL, *m_pCompress = NULL, *m_pConclude = NULL;
  IUIAnimationTimerClientEventHandler* m_pClient = NULL;
};

_AfxAnimVariable::_AfxAnimVariable(_AfxAnimManager* pManager, double dValue)
    : m_pManager(pManager), m_dValue(dValue), m_dPrevious(dValue), m_dFinal(dValue) {
  m_pManager->AddRef();
  m_pManager->m_arVariables.Add(this);
}

_AfxAnimVariable::~_AfxAnimVariable() {
  for (int i = 0; i < m_pManager->m_arVariables.GetSize(); i++)
    if (m_pManager->m_arVariables[i] == this) m_pManager->m_arVariables.RemoveAt(i--);
  _AfxAnimSet(m_pTagObject, (IUnknown*)NULL);
  _AfxAnimSet(m_pChange, (IUIAnimationVariableChangeHandler*)NULL);
  _AfxAnimSet(m_pIntChange, (IUIAnimationVariableIntegerChangeHandler*)NULL);
  m_pManager->Release();
}

HRESULT _AfxAnimVariable::GetCurrentStoryboard(IUIAnimationStoryboard** storyboard) {
  if (storyboard == NULL) return E_POINTER;
  *storyboard = m_pCurrent;
  if (m_pCurrent != NULL) m_pCurrent->AddRef();
  return S_OK;
}

_AfxAnimStoryboard::_AfxAnimStoryboard(_AfxAnimManager* pManager) : m_pManager(pManager) {
  m_kfStart.nKind = 0;
  m_kfStart.pBase = NULL;
  m_kfStart.dOffset = 0;
  m_kfStart.nEntry = -1;
  m_kfStart.dTime = 0;
  m_pManager->AddRef();
  m_pManager->m_arStoryboards.Add(this);
}

_AfxAnimStoryboard::~_AfxAnimStoryboard() {
  for (int i = 0; i < m_pManager->m_arStoryboards.GetSize(); i++)
    if (m_pManager->m_arStoryboards[i] == this) m_pManager->m_arStoryboards.RemoveAt(i--);
  _Release();
  for (int i = 0; i < m_arEntries.GetSize(); i++) {
    if (m_arEntries[i]->pTrans->m_pStoryboard == this) m_arEntries[i]->pTrans->m_pStoryboard = NULL;
    m_arEntries[i]->pTrans->Release();
    m_arEntries[i]->pVar->Release();
    delete m_arEntries[i];
  }
  for (int i = 0; i < m_arKeyframes.GetSize(); i++) delete m_arKeyframes[i];
  for (int i = 0; i < m_arVars.GetSize(); i++) m_arVars[i]->Release();
  _AfxAnimSet(m_pTagObject, (IUnknown*)NULL);
  _AfxAnimSet(m_pHandler, (IUIAnimationStoryboardEventHandler*)NULL);
  m_pManager->Release();
}

HRESULT _AfxAnimStoryboard::Schedule(double timeNow, UI_ANIMATION_SCHEDULING_RESULT* result) {
  if (result != NULL) *result = UI_ANIMATION_SCHEDULING_UNEXPECTED_FAILURE;
  if (m_status != UI_ANIMATION_STORYBOARD_BUILDING) {
    if (result != NULL) *result = UI_ANIMATION_SCHEDULING_ALREADY_SCHEDULED;
    return S_OK;
  }
  UI_ANIMATION_SCHEDULING_RESULT r = m_pManager->_Schedule(this, timeNow);
  if (result != NULL) *result = r;
  return S_OK;
}

HRESULT _AfxAnimStoryboard::Finish(double) {
  if (m_status != UI_ANIMATION_STORYBOARD_SCHEDULED && m_status != UI_ANIMATION_STORYBOARD_PLAYING) return S_OK;
  AddRef();
  if (m_status == UI_ANIMATION_STORYBOARD_SCHEDULED) _Start();
  if (m_nRepeat < 0) {
    m_bConclude = TRUE;
    m_nConcludeAt = 1;
  }
  for (int i = 0; i < m_arVars.GetSize(); i++)
    if (!m_arTrimmed[i]) m_arVars[i]->SetValue(m_arVars[i]->m_dFinal, 0, this);
  m_pManager->_Remove(this);
  _SetStatus(UI_ANIMATION_STORYBOARD_FINISHED);
  Release();
  return S_OK;
}

HRESULT _AfxAnimStoryboard::Abandon() {
  if (m_status != UI_ANIMATION_STORYBOARD_SCHEDULED && m_status != UI_ANIMATION_STORYBOARD_PLAYING) return S_OK;
  AddRef();
  BOOL bPlaying = m_status == UI_ANIMATION_STORYBOARD_PLAYING;
  m_pManager->_Remove(this);
  _SetStatus(bPlaying ? UI_ANIMATION_STORYBOARD_TRUNCATED : UI_ANIMATION_STORYBOARD_CANCELLED);
  Release();
  return S_OK;
}

HRESULT _AfxAnimManager::Update(double timeNow, UI_ANIMATION_UPDATE_RESULT* updateResult) {
  if (updateResult != NULL) *updateResult = UI_ANIMATION_UPDATE_NO_CHANGE;
  if (m_bPaused) {
    if (!m_bPauseStart) {
      m_bPauseStart = TRUE;
      m_dPausedAt = m_bUpdated ? m_dLastUpdate : timeNow;
    }
    return S_OK;
  }
  if (m_bPauseStart) {
    // Resumed: the storyboards' time did not run while paused.
    double dPaused = timeNow - m_dPausedAt;
    for (int i = 0; i < m_arScheduled.GetSize(); i++)
      if (m_arScheduled[i]->m_dStart >= 0) m_arScheduled[i]->m_dStart += dPaused;
    m_bPauseStart = FALSE;
  }
  m_dLastUpdate = timeNow;
  m_bUpdated = TRUE;
  BOOL bChanged = FALSE;
  AddRef();
  CArray<_AfxAnimStoryboard*, _AfxAnimStoryboard*> ar;
  ar.Copy(m_arScheduled);
  for (int i = 0; i < ar.GetSize(); i++) ar[i]->AddRef();
  for (int i = 0; i < ar.GetSize(); i++) {
    _AfxAnimStoryboard* p = ar[i];
    if (p->m_status == UI_ANIMATION_STORYBOARD_SCHEDULED) {
      if (p->m_dStart < 0) {
        // Waiting for others: it starts when none it shares a variable with is left.
        BOOL bWait = FALSE;
        for (int j = 0; j < m_arScheduled.GetSize() && m_arScheduled[j] != p && !bWait; j++)
          for (int k = 0; k < p->m_arVars.GetSize() && !bWait; k++) {
            int n = m_arScheduled[j]->_VarIndex(p->m_arVars[k]);
            if (n >= 0 && !m_arScheduled[j]->m_arTrimmed[n]) bWait = TRUE;
          }
        if (bWait) continue;
        p->m_dStart = timeNow;
      }
      if (timeNow < p->m_dStart) continue;
      p->_Start();
    }
    if (p->m_status != UI_ANIMATION_STORYBOARD_PLAYING) continue;
    BOOL bDone = FALSE;
    double t = m_mode == UI_ANIMATION_MODE_DISABLED ? 1e300 : timeNow - p->m_dStart;
    if (m_mode == UI_ANIMATION_MODE_DISABLED && p->m_nRepeat < 0) {
      p->m_bConclude = TRUE;
      p->m_nConcludeAt = 1;
    }
    if (p->_Update(t < 0 ? 0 : t, &bDone)) bChanged = TRUE;
    if (p->m_pHandler != NULL) p->m_pHandler->OnStoryboardUpdated(p);
    if (bDone) {
      _Remove(p);
      p->_SetStatus(UI_ANIMATION_STORYBOARD_FINISHED);
    }
  }
  for (int i = 0; i < ar.GetSize(); i++) ar[i]->Release();
  Release();
  if (updateResult != NULL) *updateResult = bChanged ? UI_ANIMATION_UPDATE_VARIABLES_CHANGED : UI_ANIMATION_UPDATE_NO_CHANGE;
  return S_OK;
}

// ---------------------------------------------------------------------
// The timer: a thread timer that updates the manager about 60 times a
// second while it is enabled.

class _AfxAnimTimer;
static _AfxAnimTimer* _afxAnimTimers[16];
static UINT_PTR _afxAnimTimerIDs[16];

class _AfxAnimTimer : public IUIAnimationTimer, public IUIAnimationTimerClientEventHandler {
public:
  _AfxAnimTimer() {
    LARGE_INTEGER li;
    ::QueryPerformanceFrequency(&li);
    m_dFreq = li.QuadPart > 0 ? (double)li.QuadPart : 1000.0;
  }
  virtual ~_AfxAnimTimer() {
    Disable();
    SetTimerUpdateHandler(NULL, UI_ANIMATION_IDLE_BEHAVIOR_CONTINUE);
    _AfxAnimSet(m_pEvents, (IUIAnimationTimerEventHandler*)NULL);
  }

  STDMETHOD(QueryInterface)(REFIID riid, void** ppv) {
    if (ppv == NULL) return E_POINTER;
    if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, _afxIidAnimTimer))
      *ppv = static_cast<IUIAnimationTimer*>(this);
    else if (IsEqualIID(riid, _afxIidAnimTimerClient))
      *ppv = static_cast<IUIAnimationTimerClientEventHandler*>(this);
    else {
      *ppv = NULL;
      return E_NOINTERFACE;
    }
    AddRef();
    return S_OK;
  }
  STDMETHOD_(ULONG, AddRef)() { return ++m_nRef; }
  STDMETHOD_(ULONG, Release)() {
    ULONG n = --m_nRef;
    if (n == 0) delete this;
    return n;
  }
  ULONG m_nRef = 1;

  STDMETHOD(SetTimerUpdateHandler)(IUIAnimationTimerUpdateHandler* handler, UI_ANIMATION_IDLE_BEHAVIOR idle) {
    if (m_pUpdate != NULL && m_bClient) m_pUpdate->ClearTimerClientEventHandler();
    m_bClient = FALSE;
    _AfxAnimSet(m_pUpdate, handler);
    if (m_pUpdate != NULL && idle == UI_ANIMATION_IDLE_BEHAVIOR_DISABLE) {
      // The client tells the timer when it goes busy and idle; it does not
      // hold the timer, which would keep both alive.
      m_client.m_pOuter = this;
      m_pUpdate->SetTimerClientEventHandler(&m_client);
      m_bClient = TRUE;
    }
    return S_OK;
  }
  STDMETHOD(SetTimerEventHandler)(IUIAnimationTimerEventHandler* handler) {
    _AfxAnimSet(m_pEvents, handler);
    return S_OK;
  }
  STDMETHOD(Enable)() {
    if (m_nTimer != 0) return S_OK;
    m_nTimer = ::SetTimer(NULL, 0, 15, _TimerProc);
    if (m_nTimer == 0) return _AFX_ANIM_E_FAIL;
    for (int i = 0; i < 16; i++) {
      if (_afxAnimTimers[i] == NULL) {
        _afxAnimTimers[i] = this;
        _afxAnimTimerIDs[i] = m_nTimer;
        break;
      }
    }
    m_dLastTick = 0;
    return S_OK;
  }
  STDMETHOD(Disable)() {
    if (m_nTimer == 0) return S_OK;
    ::KillTimer(NULL, m_nTimer);
    for (int i = 0; i < 16; i++)
      if (_afxAnimTimers[i] == this) _afxAnimTimers[i] = NULL;
    m_nTimer = 0;
    return S_OK;
  }
  STDMETHOD(IsEnabled)() { return m_nTimer != 0 ? S_OK : S_FALSE; }
  STDMETHOD(GetTime)(double* seconds) {
    if (seconds == NULL) return E_POINTER;
    LARGE_INTEGER li;
    ::QueryPerformanceCounter(&li);
    *seconds = (double)li.QuadPart / m_dFreq;
    return S_OK;
  }
  STDMETHOD(SetFrameRateThreshold)(unsigned int framesPerSecond) {
    m_nThreshold = framesPerSecond;
    return S_OK;
  }

  // IUIAnimationTimerClientEventHandler, for the client that holds it.
  STDMETHOD(OnTimerClientStatusChanged)(UI_ANIMATION_TIMER_CLIENT_STATUS newStatus,
                                        UI_ANIMATION_TIMER_CLIENT_STATUS) {
    if (newStatus == UI_ANIMATION_TIMER_CLIENT_BUSY)
      Enable();
    else
      Disable();
    return S_OK;
  }

  // What the client holds: passes the calls on, without holding the timer.
  class _Client : public IUIAnimationTimerClientEventHandler {
  public:
    STDMETHOD(QueryInterface)(REFIID riid, void** ppv) {
      if (ppv == NULL) return E_POINTER;
      if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, _afxIidAnimTimerClient)) {
        *ppv = this;
        return S_OK;
      }
      *ppv = NULL;
      return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() { return 2; }
    STDMETHOD_(ULONG, Release)() { return 1; }
    STDMETHOD(OnTimerClientStatusChanged)(UI_ANIMATION_TIMER_CLIENT_STATUS n, UI_ANIMATION_TIMER_CLIENT_STATUS p) {
      return m_pOuter->OnTimerClientStatusChanged(n, p);
    }
    _AfxAnimTimer* m_pOuter = NULL;
  } m_client;

  void _Tick() {
    AddRef();
    double t = 0;
    GetTime(&t);
    if (m_nThreshold != 0 && m_dLastTick > 0 && t > m_dLastTick && m_pEvents != NULL) {
      double fps = 1.0 / (t - m_dLastTick);
      if (fps < m_nThreshold) m_pEvents->OnRenderingTooSlow((UINT32)fps);
    }
    m_dLastTick = t;
    if (m_pEvents != NULL) m_pEvents->OnPreUpdate();
    UI_ANIMATION_UPDATE_RESULT r = UI_ANIMATION_UPDATE_NO_CHANGE;
    if (m_pUpdate != NULL) m_pUpdate->OnUpdate(t, &r);
    if (m_pEvents != NULL) m_pEvents->OnPostUpdate();
    Release();
  }
  static void CALLBACK _TimerProc(HWND, UINT, UINT_PTR nID, DWORD) {
    for (int i = 0; i < 16; i++) {
      if (_afxAnimTimers[i] != NULL && _afxAnimTimerIDs[i] == nID) {
        _afxAnimTimers[i]->_Tick();
        return;
      }
    }
  }

  double m_dFreq, m_dLastTick = 0;
  UINT_PTR m_nTimer = 0;
  unsigned int m_nThreshold = 0;
  BOOL m_bClient = FALSE;
  IUIAnimationTimerUpdateHandler* m_pUpdate = NULL;
  IUIAnimationTimerEventHandler* m_pEvents = NULL;
};

// The library's own manager, timer, transition library and factory.
void AFXAPI _AfxCreateUIAnimation(IUIAnimationManager** ppManager, IUIAnimationTimer** ppTimer,
                                  IUIAnimationTransitionLibrary** ppLibrary,
                                  IUIAnimationTransitionFactory** ppFactory) {
  if (ppManager != NULL) *ppManager = new _AfxAnimManager;
  if (ppTimer != NULL) *ppTimer = new _AfxAnimTimer;
  if (ppLibrary != NULL) *ppLibrary = new _AfxAnimLibrary;
  if (ppFactory != NULL) *ppFactory = new _AfxAnimFactory;
}

#endif  // !_AFX_WIN16 && !_WINPORT
