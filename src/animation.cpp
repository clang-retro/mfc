// animation.cpp - the animation classes over Windows Animation:
// CAnimationController, CAnimationGroup, the animation objects and
// variables, the transitions and keyframes, and the COM event handlers
// that pass Windows Animation's events to the controller.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <afxwin.h>

#if !defined(_AFX_WIN16) && !defined(_WINPORT)

#include <afxanimationcontroller.h>

static const CLSID _afxClsidAnimManager = {0x4c1fc63a, 0x695c, 0x47e8, {0xa3, 0x39, 0x1a, 0x19, 0x4b, 0xe3, 0xd0, 0xb8}};
static const CLSID _afxClsidAnimLibrary = {0x1d6322ad, 0xaa85, 0x4ef5, {0xa8, 0x28, 0x86, 0xd7, 0x10, 0x67, 0xd1, 0x45}};
static const CLSID _afxClsidAnimFactory = {0x8a9b1cdd, 0xfcd7, 0x419c, {0x8b, 0x44, 0x42, 0xfd, 0x17, 0xdb, 0x18, 0x87}};
static const CLSID _afxClsidAnimTimer = {0xbfcd4a0c, 0x06b6, 0x4384, {0xb7, 0x68, 0x0d, 0xaa, 0x79, 0x2c, 0x38, 0x0e}};
static const IID _afxIidAnimManager = {0x9169896c, 0xac8d, 0x4e7d, {0x94, 0xe5, 0x67, 0xfa, 0x4d, 0xc2, 0xf2, 0xe8}};
static const IID _afxIidAnimLibrary = {0xca5a14b1, 0xd24f, 0x48b8, {0x8f, 0xe4, 0xc7, 0x81, 0x69, 0xba, 0x95, 0x4e}};
static const IID _afxIidAnimFactory = {0xfcd91e03, 0x3e3b, 0x45ad, {0xbb, 0xb1, 0x6d, 0xfc, 0x81, 0x53, 0x74, 0x3d}};
static const IID _afxIidAnimTimer = {0x6b0efad1, 0xa053, 0x41d6, {0x90, 0x85, 0x33, 0xa6, 0x89, 0x14, 0x46, 0x65}};
static const IID _afxIidAnimTimerUpdate = {0x195509b7, 0x5d5e, 0x4e3e, {0xb2, 0x78, 0xee, 0x37, 0x59, 0xb3, 0x67, 0xad}};
static const IID _afxIidAnimInterpolator = {0x7815cbba, 0xddf7, 0x478c, {0xa4, 0x6c, 0x7b, 0x6c, 0x73, 0x8b, 0x79, 0x78}};
static const IID _afxIidAnimManagerEvents = {0x783321ed, 0x78a3, 0x4366, {0xb5, 0x74, 0x6a, 0xf6, 0x07, 0xa6, 0x47, 0x88}};
static const IID _afxIidAnimVariableChange = {0x6358b7ba, 0x87d2, 0x42d5, {0xbf, 0x71, 0x82, 0xe9, 0x19, 0xdd, 0x58, 0x62}};
static const IID _afxIidAnimVariableIntChange = {0xbb3e1550, 0x356e, 0x44b0, {0x99, 0xda, 0x85, 0xac, 0x60, 0x17, 0x86, 0x5e}};
static const IID _afxIidAnimStoryboardEvents = {0x3d5c9008, 0xec7c, 0x4364, {0x9f, 0x8a, 0x9a, 0xf3, 0xc5, 0x8c, 0xba, 0xe6}};
static const IID _afxIidAnimTimerEvents = {0x274a7dea, 0xd771, 0x4095, {0xab, 0xbd, 0x8d, 0xf7, 0xab, 0xd2, 0x3c, 0xe3}};
static const IID _afxIidAnimPriority = {0x83fa9b74, 0x5f86, 0x4618, {0xbc, 0x6a, 0xa2, 0xfa, 0xc1, 0x9b, 0x3f, 0x44}};

void AFXAPI _AfxCreateUIAnimation(IUIAnimationManager** ppManager, IUIAnimationTimer** ppTimer,
                                  IUIAnimationTransitionLibrary** ppLibrary, IUIAnimationTransitionFactory** ppFactory);

template <class T>
static void _AfxAnimRelease(T*& p) {
  if (p != NULL) {
    p->Release();
    p = NULL;
  }
}

// IUnknown for the handlers: one interface each.
#define _AFX_ANIM_HANDLER_IUNKNOWN(cls, iid)                                \
  HRESULT cls::QueryInterface(REFIID riid, void** ppv) {                    \
    if (ppv == NULL) return E_POINTER;                                      \
    if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, iid)) {          \
      *ppv = this;                                                          \
      AddRef();                                                             \
      return S_OK;                                                          \
    }                                                                       \
    *ppv = NULL;                                                            \
    return E_NOINTERFACE;                                                   \
  }                                                                         \
  ULONG cls::AddRef() { return ++m_nRef; }                                  \
  ULONG cls::Release() {                                                    \
    ULONG n = --m_nRef;                                                     \
    if (n == 0) delete this;                                                \
    return n;                                                               \
  }

// ---------------------------------------------------------------------
// Transitions

CBaseTransition::CBaseTransition()
    : m_transition(NULL), m_type(UNKNOWN), m_pStartKeyframe(NULL), m_pEndKeyframe(NULL), m_pRelatedVariable(NULL),
      m_bAdded(FALSE) {}

CBaseTransition::~CBaseTransition() { Clear(); }

void CBaseTransition::Clear() {
  _AfxAnimRelease(m_transition);
  m_bAdded = FALSE;
}

IUIAnimationTransition* CBaseTransition::GetTransition(IUIAnimationTransitionLibrary* pLibrary,
                                                       IUIAnimationTransitionFactory* pFactory) {
  if (m_transition == NULL && pLibrary != NULL) Create(pLibrary, pFactory);
  return m_transition;
}

void CBaseTransition::SetRelatedVariable(IUIAnimationVariable* pVariable) { m_pRelatedVariable = pVariable; }

BOOL CBaseTransition::AddToStoryboard(IUIAnimationStoryboard* pStoryboard) {
  if (pStoryboard == NULL || m_transition == NULL || m_pRelatedVariable == NULL) return FALSE;
  if (m_bAdded) return TRUE;
  m_bAdded = SUCCEEDED(pStoryboard->AddTransition(m_pRelatedVariable, m_transition));
  return m_bAdded;
}

BOOL CBaseTransition::AddToStoryboardAtKeyframes(IUIAnimationStoryboard* pStoryboard) {
  if (pStoryboard == NULL || m_transition == NULL || m_pRelatedVariable == NULL) return FALSE;
  if (m_bAdded) return TRUE;
  UI_ANIMATION_KEYFRAME start = UI_ANIMATION_KEYFRAME_STORYBOARD_START;
  if (m_pStartKeyframe != NULL) {
    if (!m_pStartKeyframe->IsAdded() && !m_pStartKeyframe->AddToStoryboard(pStoryboard, TRUE)) return FALSE;
    start = m_pStartKeyframe->GetAnimationKeyframe();
  }
  HRESULT hr;
  if (m_pEndKeyframe != NULL) {
    if (!m_pEndKeyframe->IsAdded() && !m_pEndKeyframe->AddToStoryboard(pStoryboard, TRUE)) return FALSE;
    hr = pStoryboard->AddTransitionBetweenKeyframes(m_pRelatedVariable, m_transition, start,
                                                    m_pEndKeyframe->GetAnimationKeyframe());
  } else {
    hr = pStoryboard->AddTransitionAtKeyframe(m_pRelatedVariable, m_transition, start);
  }
  m_bAdded = SUCCEEDED(hr);
  return m_bAdded;
}

CAccelerateDecelerateTransition::CAccelerateDecelerateTransition(UI_ANIMATION_SECONDS duration, DOUBLE finalValue,
                                                                 DOUBLE accelerationRatio, DOUBLE decelerationRatio)
    : m_duration(duration), m_finalValue(finalValue), m_accelerationRatio(accelerationRatio),
      m_decelerationRatio(decelerationRatio) {
  m_type = ACCELERATE_DECELERATE;
}
BOOL CAccelerateDecelerateTransition::Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory*) {
  Clear();
  return pLibrary != NULL && SUCCEEDED(pLibrary->CreateAccelerateDecelerateTransition(
                                 m_duration, m_finalValue, m_accelerationRatio, m_decelerationRatio, &m_transition));
}

CConstantTransition::CConstantTransition(UI_ANIMATION_SECONDS duration) : m_duration(duration) { m_type = CONSTANT; }
BOOL CConstantTransition::Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory*) {
  Clear();
  return pLibrary != NULL && SUCCEEDED(pLibrary->CreateConstantTransition(m_duration, &m_transition));
}

CCubicTransition::CCubicTransition(UI_ANIMATION_SECONDS duration, DOUBLE finalValue, DOUBLE finalVelocity)
    : m_duration(duration), m_dblFinalValue(finalValue), m_dblFinalVelocity(finalVelocity) {
  m_type = CUBIC;
}
BOOL CCubicTransition::Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory*) {
  Clear();
  return pLibrary != NULL &&
         SUCCEEDED(pLibrary->CreateCubicTransition(m_duration, m_dblFinalValue, m_dblFinalVelocity, &m_transition));
}

CDiscreteTransition::CDiscreteTransition(UI_ANIMATION_SECONDS delay, DOUBLE dblFinalValue, UI_ANIMATION_SECONDS hold)
    : m_delay(delay), m_dblFinalValue(dblFinalValue), m_hold(hold) {
  m_type = DISCRETE;
}
BOOL CDiscreteTransition::Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory*) {
  Clear();
  return pLibrary != NULL &&
         SUCCEEDED(pLibrary->CreateDiscreteTransition(m_delay, m_dblFinalValue, m_hold, &m_transition));
}

CInstantaneousTransition::CInstantaneousTransition(DOUBLE dblFinalValue) : m_dblFinalValue(dblFinalValue) {
  m_type = INSTANTANEOUS;
}
BOOL CInstantaneousTransition::Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory*) {
  Clear();
  return pLibrary != NULL && SUCCEEDED(pLibrary->CreateInstantaneousTransition(m_dblFinalValue, &m_transition));
}

CLinearTransition::CLinearTransition(UI_ANIMATION_SECONDS duration, DOUBLE dblFinalValue)
    : m_duration(duration), m_dblFinalValue(dblFinalValue) {
  m_type = LINEAR;
}
BOOL CLinearTransition::Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory*) {
  Clear();
  return pLibrary != NULL && SUCCEEDED(pLibrary->CreateLinearTransition(m_duration, m_dblFinalValue, &m_transition));
}

CLinearTransitionFromSpeed::CLinearTransitionFromSpeed(DOUBLE dblSpeed, DOUBLE dblFinalValue)
    : m_dblSpeed(dblSpeed), m_dblFinalValue(dblFinalValue) {
  m_type = LINEAR_FROM_SPEED;
}
BOOL CLinearTransitionFromSpeed::Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory*) {
  Clear();
  return pLibrary != NULL &&
         SUCCEEDED(pLibrary->CreateLinearTransitionFromSpeed(m_dblSpeed, m_dblFinalValue, &m_transition));
}

CParabolicTransitionFromAcceleration::CParabolicTransitionFromAcceleration(DOUBLE dblFinalValue,
                                                                           DOUBLE dblFinalVelocity,
                                                                           DOUBLE dblAcceleration)
    : m_dblFinalValue(dblFinalValue), m_dblFinalVelocity(dblFinalVelocity), m_dblAcceleration(dblAcceleration) {
  m_type = PARABOLIC_FROM_ACCELERATION;
}
BOOL CParabolicTransitionFromAcceleration::Create(IUIAnimationTransitionLibrary* pLibrary,
                                                  IUIAnimationTransitionFactory*) {
  Clear();
  return pLibrary != NULL && SUCCEEDED(pLibrary->CreateParabolicTransitionFromAcceleration(
                                 m_dblFinalValue, m_dblFinalVelocity, m_dblAcceleration, &m_transition));
}

CReversalTransition::CReversalTransition(UI_ANIMATION_SECONDS duration) : m_duration(duration) { m_type = REVERSAL; }
BOOL CReversalTransition::Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory*) {
  Clear();
  return pLibrary != NULL && SUCCEEDED(pLibrary->CreateReversalTransition(m_duration, &m_transition));
}

CSinusoidalTransitionFromRange::CSinusoidalTransitionFromRange(UI_ANIMATION_SECONDS duration, DOUBLE dblMinimumValue,
                                                               DOUBLE dblMaximumValue, UI_ANIMATION_SECONDS period,
                                                               UI_ANIMATION_SLOPE slope)
    : m_duration(duration), m_dblMinimumValue(dblMinimumValue), m_dblMaximumValue(dblMaximumValue), m_period(period),
      m_slope(slope) {
  m_type = SINUSOIDAL_FROM_RANGE;
}
BOOL CSinusoidalTransitionFromRange::Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory*) {
  Clear();
  return pLibrary != NULL && SUCCEEDED(pLibrary->CreateSinusoidalTransitionFromRange(
                                 m_duration, m_dblMinimumValue, m_dblMaximumValue, m_period, m_slope, &m_transition));
}

CSinusoidalTransitionFromVelocity::CSinusoidalTransitionFromVelocity(UI_ANIMATION_SECONDS duration,
                                                                     UI_ANIMATION_SECONDS period)
    : m_duration(duration), m_period(period) {
  m_type = SINUSOIDAL_FROM_VELOCITY;
}
BOOL CSinusoidalTransitionFromVelocity::Create(IUIAnimationTransitionLibrary* pLibrary,
                                               IUIAnimationTransitionFactory*) {
  Clear();
  return pLibrary != NULL &&
         SUCCEEDED(pLibrary->CreateSinusoidalTransitionFromVelocity(m_duration, m_period, &m_transition));
}

CSmoothStopTransition::CSmoothStopTransition(UI_ANIMATION_SECONDS maximumDuration, DOUBLE dblFinalValue)
    : m_maximumDuration(maximumDuration), m_dblFinalValue(dblFinalValue) {
  m_type = SMOOTH_STOP;
}
BOOL CSmoothStopTransition::Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory*) {
  Clear();
  return pLibrary != NULL &&
         SUCCEEDED(pLibrary->CreateSmoothStopTransition(m_maximumDuration, m_dblFinalValue, &m_transition));
}

// ---------------------------------------------------------------------
// Custom transitions

CCustomInterpolator::CCustomInterpolator()
    : m_duration(0), m_finalValue(0), m_initialValue(0), m_initialVelocity(0), m_currentValue(0),
      m_currentVelocity(0) {}

CCustomInterpolator::CCustomInterpolator(UI_ANIMATION_SECONDS duration, DOUBLE finalValue)
    : m_duration(duration), m_finalValue(finalValue), m_initialValue(0), m_initialVelocity(0), m_currentValue(0),
      m_currentVelocity(0) {}

void CCustomInterpolator::Init(UI_ANIMATION_SECONDS duration, DOUBLE finalValue) {
  m_duration = duration;
  m_finalValue = finalValue;
}

BOOL CCustomInterpolator::SetInitialValueAndVelocity(DOUBLE initialValue, DOUBLE initialVelocity) {
  m_initialValue = m_currentValue = initialValue;
  m_initialVelocity = m_currentVelocity = initialVelocity;
  return TRUE;
}

BOOL CCustomInterpolator::SetDuration(UI_ANIMATION_SECONDS duration) {
  m_duration = duration;
  return TRUE;
}

BOOL CCustomInterpolator::GetDuration(UI_ANIMATION_SECONDS* duration) {
  if (duration == NULL) return FALSE;
  *duration = m_duration;
  return TRUE;
}

BOOL CCustomInterpolator::GetFinalValue(DOUBLE* value) {
  if (value == NULL) return FALSE;
  *value = m_finalValue;
  return TRUE;
}

// By default a straight line from the initial value to the final one.
BOOL CCustomInterpolator::InterpolateValue(UI_ANIMATION_SECONDS offset, DOUBLE* value) {
  if (value == NULL) return FALSE;
  m_currentValue = m_duration > 0 ? m_initialValue + (m_finalValue - m_initialValue) * offset / m_duration
                                  : m_finalValue;
  *value = m_currentValue;
  return TRUE;
}

BOOL CCustomInterpolator::InterpolateVelocity(UI_ANIMATION_SECONDS, DOUBLE* velocity) {
  if (velocity == NULL) return FALSE;
  m_currentVelocity = m_duration > 0 ? (m_finalValue - m_initialValue) / m_duration : 0;
  *velocity = m_currentVelocity;
  return TRUE;
}

BOOL CCustomInterpolator::GetDependencies(UI_ANIMATION_DEPENDENCIES* initialValueDependencies,
                                          UI_ANIMATION_DEPENDENCIES* initialVelocityDependencies,
                                          UI_ANIMATION_DEPENDENCIES* durationDependencies) {
  if (initialValueDependencies != NULL) *initialValueDependencies = UI_ANIMATION_DEPENDENCY_INTERMEDIATE_VALUES;
  if (initialVelocityDependencies != NULL) *initialVelocityDependencies = UI_ANIMATION_DEPENDENCY_NONE;
  if (durationDependencies != NULL) *durationDependencies = UI_ANIMATION_DEPENDENCY_NONE;
  return TRUE;
}

CInterpolatorBase::CInterpolatorBase() : m_pInterpolator(NULL), m_nRef(1) {}

HRESULT CInterpolatorBase::CreateInstance(CCustomInterpolator* pInterpolator, IUIAnimationInterpolator** ppHandler) {
  if (ppHandler == NULL) return E_POINTER;
  CInterpolatorBase* p = new CInterpolatorBase;
  p->SetCustomInterpolator(pInterpolator);
  *ppHandler = p;
  return S_OK;
}

_AFX_ANIM_HANDLER_IUNKNOWN(CInterpolatorBase, _afxIidAnimInterpolator)

#define _AFX_ANIM_CALL(expr) (m_pInterpolator != NULL && m_pInterpolator->expr ? S_OK : E_FAIL)
HRESULT CInterpolatorBase::SetInitialValueAndVelocity(DOUBLE v, DOUBLE vel) {
  return _AFX_ANIM_CALL(SetInitialValueAndVelocity(v, vel));
}
HRESULT CInterpolatorBase::SetDuration(UI_ANIMATION_SECONDS d) { return _AFX_ANIM_CALL(SetDuration(d)); }
HRESULT CInterpolatorBase::GetDuration(UI_ANIMATION_SECONDS* d) { return _AFX_ANIM_CALL(GetDuration(d)); }
HRESULT CInterpolatorBase::GetFinalValue(DOUBLE* v) { return _AFX_ANIM_CALL(GetFinalValue(v)); }
HRESULT CInterpolatorBase::InterpolateValue(UI_ANIMATION_SECONDS t, DOUBLE* v) {
  return _AFX_ANIM_CALL(InterpolateValue(t, v));
}
HRESULT CInterpolatorBase::InterpolateVelocity(UI_ANIMATION_SECONDS t, DOUBLE* v) {
  return _AFX_ANIM_CALL(InterpolateVelocity(t, v));
}
HRESULT CInterpolatorBase::GetDependencies(UI_ANIMATION_DEPENDENCIES* a, UI_ANIMATION_DEPENDENCIES* b,
                                           UI_ANIMATION_DEPENDENCIES* c) {
  return _AFX_ANIM_CALL(GetDependencies(a, b, c));
}
#undef _AFX_ANIM_CALL

CCustomTransition::CCustomTransition(CCustomInterpolator* pInterpolator)
    : m_pInterpolator(pInterpolator), m_bInitialValueSpecified(FALSE), m_bInitialVelocitySpecified(FALSE),
      m_initialValue(0), m_initialVelocity(0) {
  m_type = CUSTOM;
}

void CCustomTransition::SetInitialValue(DOUBLE initialValue) {
  m_initialValue = initialValue;
  m_bInitialValueSpecified = TRUE;
}

void CCustomTransition::SetInitialVelocity(DOUBLE initialVelocity) {
  m_initialVelocity = initialVelocity;
  m_bInitialVelocitySpecified = TRUE;
}

BOOL CCustomTransition::Create(IUIAnimationTransitionLibrary*, IUIAnimationTransitionFactory* pFactory) {
  Clear();
  if (pFactory == NULL || m_pInterpolator == NULL) return FALSE;
  IUIAnimationInterpolator* pInterp = NULL;
  CInterpolatorBase::CreateInstance(m_pInterpolator, &pInterp);
  HRESULT hr = pFactory->CreateTransition(pInterp, &m_transition);
  pInterp->Release();
  if (FAILED(hr)) return FALSE;
  if (m_bInitialValueSpecified) m_transition->SetInitialValue(m_initialValue);
  if (m_bInitialVelocitySpecified) m_transition->SetInitialVelocity(m_initialVelocity);
  return TRUE;
}

// ---------------------------------------------------------------------
// Keyframes

CBaseKeyFrame::CBaseKeyFrame()
    : m_keyframe(UI_ANIMATION_KEYFRAME_STORYBOARD_START), m_bAdded(FALSE), m_bIsKeyframeAtOffset(FALSE) {}

// The base keyframe is the storyboard's start: always there.
BOOL CBaseKeyFrame::AddToStoryboard(IUIAnimationStoryboard*, BOOL) {
  m_bAdded = TRUE;
  return TRUE;
}

CKeyFrame::CKeyFrame(CBaseTransition* pTransition)
    : m_pExistingKeyFrame(NULL), m_offset(0.0), m_pTransition(pTransition) {}

CKeyFrame::CKeyFrame(CBaseKeyFrame* pKeyframe, UI_ANIMATION_SECONDS offset)
    : m_pExistingKeyFrame(pKeyframe), m_offset(offset), m_pTransition(NULL) {
  m_bIsKeyframeAtOffset = TRUE;
}

BOOL CKeyFrame::AddToStoryboard(IUIAnimationStoryboard* pStoryboard, BOOL bDeepAdd) {
  if (m_bAdded) return TRUE;
  return m_bIsKeyframeAtOffset ? AddToStoryboardAtOffset(pStoryboard, bDeepAdd)
                               : AddToStoryboardAfterTransition(pStoryboard, bDeepAdd);
}

BOOL CKeyFrame::AddToStoryboardAfterTransition(IUIAnimationStoryboard* pStoryboard, BOOL bDeepAdd) {
  if (pStoryboard == NULL || m_pTransition == NULL) return FALSE;
  if (!m_pTransition->IsAdded()) {
    if (!bDeepAdd) return FALSE;
    BOOL bOK = m_pTransition->GetStartKeyframe() != NULL || m_pTransition->GetEndKeyframe() != NULL
                   ? m_pTransition->AddToStoryboardAtKeyframes(pStoryboard)
                   : m_pTransition->AddToStoryboard(pStoryboard);
    if (!bOK) return FALSE;
  }
  m_bAdded = SUCCEEDED(pStoryboard->AddKeyframeAfterTransition(m_pTransition->GetTransition(), &m_keyframe));
  return m_bAdded;
}

BOOL CKeyFrame::AddToStoryboardAtOffset(IUIAnimationStoryboard* pStoryboard, BOOL bDeepAdd) {
  if (pStoryboard == NULL) return FALSE;
  UI_ANIMATION_KEYFRAME existing = UI_ANIMATION_KEYFRAME_STORYBOARD_START;
  if (m_pExistingKeyFrame != NULL) {
    if (!m_pExistingKeyFrame->IsAdded()) {
      if (!bDeepAdd || !m_pExistingKeyFrame->AddToStoryboard(pStoryboard, TRUE)) return FALSE;
    }
    existing = m_pExistingKeyFrame->GetAnimationKeyframe();
  }
  m_bAdded = SUCCEEDED(pStoryboard->AddKeyframeAtOffset(existing, m_offset, &m_keyframe));
  return m_bAdded;
}

// ---------------------------------------------------------------------
// CAnimationVariable

CAnimationVariable::CAnimationVariable(DOUBLE dblDefaultValue)
    : m_dblDefaultValue(dblDefaultValue), m_variable(NULL), m_pParentObject(NULL) {}

CAnimationVariable::~CAnimationVariable() {
  // The parent's own part is still there while its members go.
  ClearTransitions(m_pParentObject != NULL ? m_pParentObject->m_bAutodestroyTransitions : TRUE);
  _AfxAnimRelease(m_variable);
}

BOOL CAnimationVariable::Create(IUIAnimationManager* pManager) {
  if (m_variable != NULL) return TRUE;
  if (pManager == NULL) return FALSE;
  return SUCCEEDED(pManager->CreateAnimationVariable(m_dblDefaultValue, &m_variable));
}

void CAnimationVariable::SetDefaultValue(DOUBLE dblDefaultValue) {
  m_dblDefaultValue = dblDefaultValue;
  // A variable made already starts again from the new value.
  if (m_variable != NULL) {
    IUIAnimationVariable* pOld = m_variable;
    IUIAnimationManager* pManager = NULL;
    CAnimationController* pController =
        m_pParentObject != NULL ? m_pParentObject->m_pParentController : NULL;
    if (pController != NULL) pManager = pController->GetUIAnimationManager();
    if (pManager != NULL && SUCCEEDED(pManager->CreateAnimationVariable(dblDefaultValue, &m_variable)))
      pOld->Release();
    else
      m_variable = pOld;
  }
}

HRESULT CAnimationVariable::GetValue(DOUBLE& dblValue) {
  if (m_variable == NULL) {
    dblValue = m_dblDefaultValue;
    return S_FALSE;
  }
  return m_variable->GetValue(&dblValue);
}

HRESULT CAnimationVariable::GetValue(INT32& nValue) {
  if (m_variable == NULL) {
    nValue = (INT32)(m_dblDefaultValue < 0 ? m_dblDefaultValue - 0.5 : m_dblDefaultValue + 0.5);
    return S_FALSE;
  }
  int n = 0;
  HRESULT hr = m_variable->GetIntegerValue(&n);
  nValue = n;
  return hr;
}

void CAnimationVariable::AddTransition(CBaseTransition* pTransition) {
  if (pTransition != NULL) m_lstTransitions.AddTail(pTransition);
}

void CAnimationVariable::ClearTransitions(BOOL bAutodestroy) {
  if (bAutodestroy) {
    POSITION pos = m_lstTransitions.GetHeadPosition();
    while (pos != NULL) delete (CBaseTransition*)m_lstTransitions.GetNext(pos);
  }
  m_lstTransitions.RemoveAll();
}

BOOL CAnimationVariable::CreateTransitions(IUIAnimationTransitionLibrary* pLibrary,
                                           IUIAnimationTransitionFactory* pFactory) {
  BOOL bOK = TRUE;
  POSITION pos = m_lstTransitions.GetHeadPosition();
  while (pos != NULL) {
    CBaseTransition* pTransition = (CBaseTransition*)m_lstTransitions.GetNext(pos);
    // One storyboard each: a transition used before is made again.
    if (pTransition->IsAdded()) pTransition->Clear();
    if (pTransition->GetTransition(pLibrary, pFactory) == NULL) bOK = FALSE;
  }
  return bOK;
}

void CAnimationVariable::ApplyTransitions(CAnimationController*, IUIAnimationStoryboard* pStoryboard,
                                          BOOL bDependOnKeyframes) {
  POSITION pos = m_lstTransitions.GetHeadPosition();
  while (pos != NULL) {
    CBaseTransition* pTransition = (CBaseTransition*)m_lstTransitions.GetNext(pos);
    BOOL bKeyframes = pTransition->GetStartKeyframe() != NULL || pTransition->GetEndKeyframe() != NULL;
    if (bKeyframes != bDependOnKeyframes || pTransition->IsAdded()) continue;
    pTransition->SetRelatedVariable(m_variable);
    if (bKeyframes)
      pTransition->AddToStoryboardAtKeyframes(pStoryboard);
    else
      pTransition->AddToStoryboard(pStoryboard);
  }
}

void CAnimationVariable::EnableValueChangedEvent(CAnimationController* pController, BOOL bEnable) {
  if (m_variable == NULL) return;
  IUIAnimationVariableChangeHandler* pHandler = NULL;
  if (bEnable) CAnimationVariableChangeHandler::CreateInstance(pController, &pHandler);
  m_variable->SetVariableChangeHandler(pHandler);
  if (pHandler != NULL) pHandler->Release();
}

void CAnimationVariable::EnableIntegerValueChangedEvent(CAnimationController* pController, BOOL bEnable) {
  if (m_variable == NULL) return;
  IUIAnimationVariableIntegerChangeHandler* pHandler = NULL;
  if (bEnable) CAnimationVariableIntegerChangeHandler::CreateInstance(pController, &pHandler);
  m_variable->SetVariableIntegerChangeHandler(pHandler);
  if (pHandler != NULL) pHandler->Release();
}

// ---------------------------------------------------------------------
// CAnimationBaseObject and the objects

IMPLEMENT_DYNAMIC(CAnimationBaseObject, CObject)

CAnimationBaseObject::CAnimationBaseObject()
    : m_bAutodestroyTransitions(TRUE), m_dwUserData(0), m_nGroupID(0), m_nObjectID((UINT32)-1),
      m_pParentController(NULL) {}

CAnimationBaseObject::CAnimationBaseObject(UINT32 nGroupID, UINT32 nObjectID, DWORD_PTR dwUserData)
    : m_bAutodestroyTransitions(TRUE), m_dwUserData(dwUserData), m_nGroupID(nGroupID), m_nObjectID(nObjectID),
      m_pParentController(NULL) {}

CAnimationBaseObject::~CAnimationBaseObject() { DetachFromController(); }

void CAnimationBaseObject::DetachFromController() {
  if (m_pParentController != NULL) m_pParentController->RemoveAnimationObject(this, TRUE);
  m_pParentController = NULL;
}

void CAnimationBaseObject::SetID(UINT32 nObjectID, UINT32 nGroupID) {
  m_nObjectID = nObjectID;
  if (nGroupID == m_nGroupID) return;
  CAnimationController* pController = m_pParentController;
  if (pController != NULL) pController->RemoveAnimationObject(this, TRUE);
  m_nGroupID = nGroupID;
  if (pController != NULL) pController->AddAnimationObject(this);
}

void CAnimationBaseObject::SetParentAnimationObjects() {
  CList<CAnimationVariable*, CAnimationVariable*> lst;
  GetAnimationVariableList(lst);
  POSITION pos = lst.GetHeadPosition();
  while (pos != NULL) lst.GetNext(pos)->SetParentAnimationObject(this);
}

BOOL CAnimationBaseObject::CreateAnimationVariables(IUIAnimationManager* pManager) {
  SetParentAnimationObjects();
  CList<CAnimationVariable*, CAnimationVariable*> lst;
  GetAnimationVariableList(lst);
  BOOL bOK = TRUE;
  POSITION pos = lst.GetHeadPosition();
  while (pos != NULL)
    if (!lst.GetNext(pos)->Create(pManager)) bOK = FALSE;
  return bOK;
}

BOOL CAnimationBaseObject::ApplyTransitions(IUIAnimationStoryboard* pStoryboard, BOOL bDependOnKeyframes) {
  CList<CAnimationVariable*, CAnimationVariable*> lst;
  GetAnimationVariableList(lst);
  POSITION pos = lst.GetHeadPosition();
  while (pos != NULL) lst.GetNext(pos)->ApplyTransitions(m_pParentController, pStoryboard, bDependOnKeyframes);
  return TRUE;
}

void CAnimationBaseObject::ClearTransitions(BOOL bAutodestroy) {
  CList<CAnimationVariable*, CAnimationVariable*> lst;
  GetAnimationVariableList(lst);
  POSITION pos = lst.GetHeadPosition();
  while (pos != NULL) lst.GetNext(pos)->ClearTransitions(bAutodestroy);
}

BOOL CAnimationBaseObject::CreateTransitions() {
  if (m_pParentController == NULL) return FALSE;
  CList<CAnimationVariable*, CAnimationVariable*> lst;
  GetAnimationVariableList(lst);
  BOOL bOK = TRUE;
  POSITION pos = lst.GetHeadPosition();
  while (pos != NULL)
    if (!lst.GetNext(pos)->CreateTransitions(m_pParentController->GetUITransitionLibrary(),
                                             m_pParentController->GetUITransitionFactory()))
      bOK = FALSE;
  return bOK;
}

BOOL CAnimationBaseObject::ContainsVariable(IUIAnimationVariable* pVariable) {
  if (pVariable == NULL) return FALSE;
  CList<CAnimationVariable*, CAnimationVariable*> lst;
  GetAnimationVariableList(lst);
  POSITION pos = lst.GetHeadPosition();
  while (pos != NULL)
    if (lst.GetNext(pos)->GetVariable() == pVariable) return TRUE;
  return FALSE;
}

void CAnimationBaseObject::EnableValueChangedEvent(CAnimationController* pController, BOOL bEnable) {
  CList<CAnimationVariable*, CAnimationVariable*> lst;
  GetAnimationVariableList(lst);
  POSITION pos = lst.GetHeadPosition();
  while (pos != NULL) lst.GetNext(pos)->EnableValueChangedEvent(pController, bEnable);
}

void CAnimationBaseObject::EnableIntegerValueChangedEvent(CAnimationController* pController, BOOL bEnable) {
  CList<CAnimationVariable*, CAnimationVariable*> lst;
  GetAnimationVariableList(lst);
  POSITION pos = lst.GetHeadPosition();
  while (pos != NULL) lst.GetNext(pos)->EnableIntegerValueChangedEvent(pController, bEnable);
}

static int _AfxAnimClampByte(INT32 n) { return n < 0 ? 0 : n > 255 ? 255 : n; }

// CAnimationValue

IMPLEMENT_DYNAMIC(CAnimationValue, CAnimationBaseObject)

CAnimationValue::CAnimationValue() : m_value(0.0) {}

CAnimationValue::CAnimationValue(DOUBLE dblDefaultValue, UINT32 nGroupID, UINT32 nObjectID, DWORD_PTR dwUserData)
    : CAnimationBaseObject(nGroupID, nObjectID, dwUserData), m_value(dblDefaultValue) {}

void CAnimationValue::AddTransition(CBaseTransition* pTransition) { m_value.AddTransition(pTransition); }
BOOL CAnimationValue::GetValue(DOUBLE& dblValue) { return SUCCEEDED(m_value.GetValue(dblValue)); }
BOOL CAnimationValue::GetValue(INT32& nValue) { return SUCCEEDED(m_value.GetValue(nValue)); }
void CAnimationValue::SetDefaultValue(DOUBLE dblDefaultValue) { m_value.SetDefaultValue(dblDefaultValue); }
CAnimationValue::operator DOUBLE() {
  DOUBLE d = 0;
  m_value.GetValue(d);
  return d;
}
CAnimationValue::operator INT32() {
  INT32 n = 0;
  m_value.GetValue(n);
  return n;
}
void CAnimationValue::operator=(DOUBLE dblVal) { SetDefaultValue(dblVal); }
void CAnimationValue::operator=(INT32 nVal) { SetDefaultValue((DOUBLE)nVal); }
void CAnimationValue::GetAnimationVariableList(CList<CAnimationVariable*, CAnimationVariable*>& lst) {
  lst.AddTail(&m_value);
}

// CAnimationPoint

IMPLEMENT_DYNAMIC(CAnimationPoint, CAnimationBaseObject)

CAnimationPoint::CAnimationPoint() {}

CAnimationPoint::CAnimationPoint(const CPoint& ptDefault, UINT32 nGroupID, UINT32 nObjectID, DWORD_PTR dwUserData)
    : CAnimationBaseObject(nGroupID, nObjectID, dwUserData), m_xValue(ptDefault.x), m_yValue(ptDefault.y) {}

void CAnimationPoint::AddTransition(CBaseTransition* pXTransition, CBaseTransition* pYTransition) {
  m_xValue.AddTransition(pXTransition);
  m_yValue.AddTransition(pYTransition);
}
CPoint CAnimationPoint::GetDefaultValue() {
  return CPoint((int)m_xValue.GetDefaultValue(), (int)m_yValue.GetDefaultValue());
}
BOOL CAnimationPoint::GetValue(CPoint& ptValue) {
  INT32 x = 0, y = 0;
  HRESULT hr1 = m_xValue.GetValue(x), hr2 = m_yValue.GetValue(y);
  ptValue = CPoint(x, y);
  return SUCCEEDED(hr1) && SUCCEEDED(hr2);
}
void CAnimationPoint::SetDefaultValue(const POINT& ptDefault) {
  m_xValue.SetDefaultValue(ptDefault.x);
  m_yValue.SetDefaultValue(ptDefault.y);
}
CAnimationPoint::operator CPoint() {
  CPoint pt;
  GetValue(pt);
  return pt;
}
void CAnimationPoint::operator=(const POINT& pt) { SetDefaultValue(pt); }
void CAnimationPoint::GetAnimationVariableList(CList<CAnimationVariable*, CAnimationVariable*>& lst) {
  lst.AddTail(&m_xValue);
  lst.AddTail(&m_yValue);
}

// CAnimationSize

IMPLEMENT_DYNAMIC(CAnimationSize, CAnimationBaseObject)

CAnimationSize::CAnimationSize() {}

CAnimationSize::CAnimationSize(const CSize& szDefault, UINT32 nGroupID, UINT32 nObjectID, DWORD_PTR dwUserData)
    : CAnimationBaseObject(nGroupID, nObjectID, dwUserData), m_cxValue(szDefault.cx), m_cyValue(szDefault.cy) {}

void CAnimationSize::AddTransition(CBaseTransition* pCXTransition, CBaseTransition* pCYTransition) {
  m_cxValue.AddTransition(pCXTransition);
  m_cyValue.AddTransition(pCYTransition);
}
CSize CAnimationSize::GetDefaultValue() {
  return CSize((int)m_cxValue.GetDefaultValue(), (int)m_cyValue.GetDefaultValue());
}
BOOL CAnimationSize::GetValue(CSize& szValue) {
  INT32 cx = 0, cy = 0;
  HRESULT hr1 = m_cxValue.GetValue(cx), hr2 = m_cyValue.GetValue(cy);
  szValue = CSize(cx, cy);
  return SUCCEEDED(hr1) && SUCCEEDED(hr2);
}
void CAnimationSize::SetDefaultValue(const CSize& szDefault) {
  m_cxValue.SetDefaultValue(szDefault.cx);
  m_cyValue.SetDefaultValue(szDefault.cy);
}
CAnimationSize::operator CSize() {
  CSize sz;
  GetValue(sz);
  return sz;
}
void CAnimationSize::operator=(const CSize& sz) { SetDefaultValue(sz); }
void CAnimationSize::GetAnimationVariableList(CList<CAnimationVariable*, CAnimationVariable*>& lst) {
  lst.AddTail(&m_cxValue);
  lst.AddTail(&m_cyValue);
}

// CAnimationColor

IMPLEMENT_DYNAMIC(CAnimationColor, CAnimationBaseObject)

CAnimationColor::CAnimationColor() {}

CAnimationColor::CAnimationColor(COLORREF color, UINT32 nGroupID, UINT32 nObjectID, DWORD_PTR dwUserData)
    : CAnimationBaseObject(nGroupID, nObjectID, dwUserData), m_rValue(GetRValue(color)), m_gValue(GetGValue(color)),
      m_bValue(GetBValue(color)) {}

void CAnimationColor::AddTransition(CBaseTransition* pRTransition, CBaseTransition* pGTransition,
                                    CBaseTransition* pBTransition) {
  m_rValue.AddTransition(pRTransition);
  m_gValue.AddTransition(pGTransition);
  m_bValue.AddTransition(pBTransition);
}
COLORREF CAnimationColor::GetDefaultValue() {
  return RGB((BYTE)m_rValue.GetDefaultValue(), (BYTE)m_gValue.GetDefaultValue(), (BYTE)m_bValue.GetDefaultValue());
}
BOOL CAnimationColor::GetValue(COLORREF& color) {
  INT32 r = 0, g = 0, b = 0;
  HRESULT hr1 = m_rValue.GetValue(r), hr2 = m_gValue.GetValue(g), hr3 = m_bValue.GetValue(b);
  color = RGB(_AfxAnimClampByte(r), _AfxAnimClampByte(g), _AfxAnimClampByte(b));
  return SUCCEEDED(hr1) && SUCCEEDED(hr2) && SUCCEEDED(hr3);
}
void CAnimationColor::SetDefaultValue(COLORREF color) {
  m_rValue.SetDefaultValue(GetRValue(color));
  m_gValue.SetDefaultValue(GetGValue(color));
  m_bValue.SetDefaultValue(GetBValue(color));
}
CAnimationColor::operator COLORREF() {
  COLORREF color = 0;
  GetValue(color);
  return color;
}
void CAnimationColor::operator=(COLORREF color) { SetDefaultValue(color); }
void CAnimationColor::GetAnimationVariableList(CList<CAnimationVariable*, CAnimationVariable*>& lst) {
  lst.AddTail(&m_rValue);
  lst.AddTail(&m_gValue);
  lst.AddTail(&m_bValue);
}

// CAnimationRect

IMPLEMENT_DYNAMIC(CAnimationRect, CAnimationBaseObject)

CAnimationRect::CAnimationRect() : m_bFixedSize(FALSE), m_szInitial(0, 0) {}

CAnimationRect::CAnimationRect(const CRect& rect, UINT32 nGroupID, UINT32 nObjectID, DWORD_PTR dwUserData)
    : CAnimationBaseObject(nGroupID, nObjectID, dwUserData), m_bFixedSize(FALSE), m_leftValue(rect.left),
      m_topValue(rect.top), m_rightValue(rect.right), m_bottomValue(rect.bottom), m_szInitial(rect.Size()) {}

CAnimationRect::CAnimationRect(const CPoint& pt, const CSize& sz, UINT32 nGroupID, UINT32 nObjectID,
                               DWORD_PTR dwUserData)
    : CAnimationBaseObject(nGroupID, nObjectID, dwUserData), m_bFixedSize(FALSE), m_leftValue(pt.x),
      m_topValue(pt.y), m_rightValue(pt.x + sz.cx), m_bottomValue(pt.y + sz.cy), m_szInitial(sz) {}

CAnimationRect::CAnimationRect(int nLeft, int nTop, int nRight, int nBottom, UINT32 nGroupID, UINT32 nObjectID,
                               DWORD_PTR dwUserData)
    : CAnimationBaseObject(nGroupID, nObjectID, dwUserData), m_bFixedSize(FALSE), m_leftValue(nLeft),
      m_topValue(nTop), m_rightValue(nRight), m_bottomValue(nBottom), m_szInitial(nRight - nLeft, nBottom - nTop) {}

void CAnimationRect::AddTransition(CBaseTransition* pLeftTransition, CBaseTransition* pTopTransition,
                                   CBaseTransition* pRightTransition, CBaseTransition* pBottomTransition) {
  m_leftValue.AddTransition(pLeftTransition);
  m_topValue.AddTransition(pTopTransition);
  m_rightValue.AddTransition(pRightTransition);
  m_bottomValue.AddTransition(pBottomTransition);
}
CRect CAnimationRect::GetDefaultValue() {
  return CRect((int)m_leftValue.GetDefaultValue(), (int)m_topValue.GetDefaultValue(),
               (int)m_rightValue.GetDefaultValue(), (int)m_bottomValue.GetDefaultValue());
}
BOOL CAnimationRect::GetValue(CRect& rect) {
  INT32 l = 0, t = 0, r = 0, b = 0;
  HRESULT hr1 = m_leftValue.GetValue(l), hr2 = m_topValue.GetValue(t);
  HRESULT hr3 = S_OK, hr4 = S_OK;
  if (m_bFixedSize) {
    r = l + m_szInitial.cx;
    b = t + m_szInitial.cy;
  } else {
    hr3 = m_rightValue.GetValue(r);
    hr4 = m_bottomValue.GetValue(b);
  }
  rect.SetRect(l, t, r, b);
  return SUCCEEDED(hr1) && SUCCEEDED(hr2) && SUCCEEDED(hr3) && SUCCEEDED(hr4);
}
void CAnimationRect::SetDefaultValue(const CRect& rect) {
  m_leftValue.SetDefaultValue(rect.left);
  m_topValue.SetDefaultValue(rect.top);
  m_rightValue.SetDefaultValue(rect.right);
  m_bottomValue.SetDefaultValue(rect.bottom);
  m_szInitial = rect.Size();
}
CAnimationRect::operator RECT() {
  CRect rect;
  GetValue(rect);
  return rect;
}
void CAnimationRect::operator=(const RECT& rect) { SetDefaultValue(CRect(rect)); }
void CAnimationRect::GetAnimationVariableList(CList<CAnimationVariable*, CAnimationVariable*>& lst) {
  lst.AddTail(&m_leftValue);
  lst.AddTail(&m_topValue);
  lst.AddTail(&m_rightValue);
  lst.AddTail(&m_bottomValue);
}

// ---------------------------------------------------------------------
// CAnimationGroup

CAnimationGroup::CAnimationGroup(CAnimationController* pParentController, UINT32 nGroupID)
    : m_bAutoclearTransitions(TRUE), m_bAutodestroyAnimationObjects(FALSE), m_bAutodestroyKeyframes(TRUE),
      m_nGroupID(nGroupID), m_pParentController(pParentController), m_pStoryboard(NULL),
      m_bStoryboardEvents(FALSE) {}

CAnimationGroup::~CAnimationGroup() {
  RemoveKeyframes();
  POSITION pos = m_lstAnimationObjects.GetHeadPosition();
  while (pos != NULL) {
    CAnimationBaseObject* pObject = (CAnimationBaseObject*)m_lstAnimationObjects.GetNext(pos);
    pObject->m_pParentController = NULL;
    if (m_bAutodestroyAnimationObjects) delete pObject;
  }
  m_lstAnimationObjects.RemoveAll();
  if (m_pStoryboard != NULL) m_pStoryboard->SetStoryboardEventHandler(NULL);
  _AfxAnimRelease(m_pStoryboard);
}

CAnimationBaseObject* CAnimationGroup::FindAnimationObject(IUIAnimationVariable* pVariable) {
  POSITION pos = m_lstAnimationObjects.GetHeadPosition();
  while (pos != NULL) {
    CAnimationBaseObject* pObject = (CAnimationBaseObject*)m_lstAnimationObjects.GetNext(pos);
    if (pObject->ContainsVariable(pVariable)) return pObject;
  }
  return NULL;
}

BOOL CAnimationGroup::CreateTransitions() {
  BOOL bOK = TRUE;
  POSITION pos = m_lstAnimationObjects.GetHeadPosition();
  while (pos != NULL)
    if (!((CAnimationBaseObject*)m_lstAnimationObjects.GetNext(pos))->CreateTransitions()) bOK = FALSE;
  return bOK;
}

void CAnimationGroup::AddTransitions(IUIAnimationStoryboard* pStoryboard, BOOL bDependOnKeyframes) {
  POSITION pos = m_lstAnimationObjects.GetHeadPosition();
  while (pos != NULL)
    ((CAnimationBaseObject*)m_lstAnimationObjects.GetNext(pos))->ApplyTransitions(pStoryboard, bDependOnKeyframes);
}

void CAnimationGroup::AddKeyframes(IUIAnimationStoryboard* pStoryboard, BOOL bAddDeep) {
  POSITION pos = m_lstKeyFrames.GetHeadPosition();
  while (pos != NULL) {
    CBaseKeyFrame* pKey = (CBaseKeyFrame*)m_lstKeyFrames.GetNext(pos);
    if (!pKey->IsAdded()) pKey->AddToStoryboard(pStoryboard, bAddDeep);
  }
}

void CAnimationGroup::ApplyTransitions() {
  if (m_pStoryboard == NULL) return;
  // A new storyboard: nothing is in it yet.
  POSITION pos = m_lstKeyFrames.GetHeadPosition();
  while (pos != NULL) ((CBaseKeyFrame*)m_lstKeyFrames.GetNext(pos))->m_bAdded = FALSE;
  // The transitions that follow one another first, so that keyframes
  // after them can be added; then those at keyframes, then the rest of
  // the keyframes.
  AddTransitions(m_pStoryboard, FALSE);
  AddTransitions(m_pStoryboard, TRUE);
  AddKeyframes(m_pStoryboard, TRUE);
}

BOOL CAnimationGroup::Animate(IUIAnimationManager* pManager, IUIAnimationTimer* pTimer, BOOL bScheduleNow) {
  if (pManager == NULL) return FALSE;
  if (m_pStoryboard != NULL) m_pStoryboard->SetStoryboardEventHandler(NULL);
  _AfxAnimRelease(m_pStoryboard);
  if (FAILED(pManager->CreateStoryboard(&m_pStoryboard))) return FALSE;
  if (!CreateTransitions()) return FALSE;
  ApplyTransitions();
  if (m_bStoryboardEvents && m_pParentController != NULL) {
    IUIAnimationStoryboardEventHandler* pHandler = NULL;
    CAnimationStoryboardEventHandler::CreateInstance(m_pParentController, &pHandler);
    m_pStoryboard->SetStoryboardEventHandler(pHandler);
    pHandler->Release();
  }
  if (bScheduleNow && pTimer != NULL) {
    UI_ANIMATION_SECONDS t = 0;
    if (FAILED(pTimer->GetTime(&t))) return FALSE;
    return Schedule(pTimer, t);
  }
  return TRUE;
}

BOOL CAnimationGroup::Schedule(IUIAnimationTimer*, UI_ANIMATION_SECONDS time) {
  if (m_pStoryboard == NULL) return FALSE;
  UI_ANIMATION_SCHEDULING_RESULT result = UI_ANIMATION_SCHEDULING_UNEXPECTED_FAILURE;
  if (FAILED(m_pStoryboard->Schedule(time, &result))) return FALSE;
  if (m_pParentController != NULL) m_pParentController->OnAfterSchedule(this);
  return result == UI_ANIMATION_SCHEDULING_SUCCEEDED || result == UI_ANIMATION_SCHEDULING_DEFERRED;
}

void CAnimationGroup::RemoveKeyframes() {
  if (m_bAutodestroyKeyframes) {
    POSITION pos = m_lstKeyFrames.GetHeadPosition();
    while (pos != NULL) delete (CBaseKeyFrame*)m_lstKeyFrames.GetNext(pos);
  }
  m_lstKeyFrames.RemoveAll();
}

void CAnimationGroup::RemoveTransitions() {
  POSITION pos = m_lstAnimationObjects.GetHeadPosition();
  while (pos != NULL) {
    CAnimationBaseObject* pObject = (CAnimationBaseObject*)m_lstAnimationObjects.GetNext(pos);
    pObject->ClearTransitions(pObject->GetAutodestroyTransitions());
  }
}

// ---------------------------------------------------------------------
// The event handlers

CAnimationManagerEventHandler::CAnimationManagerEventHandler() : m_pAnimationController(NULL), m_nRef(1) {}
HRESULT CAnimationManagerEventHandler::CreateInstance(CAnimationController* pController,
                                                      IUIAnimationManagerEventHandler** pp) {
  if (pp == NULL) return E_POINTER;
  CAnimationManagerEventHandler* p = new CAnimationManagerEventHandler;
  p->SetAnimationController(pController);
  *pp = p;
  return S_OK;
}
_AFX_ANIM_HANDLER_IUNKNOWN(CAnimationManagerEventHandler, _afxIidAnimManagerEvents)
HRESULT CAnimationManagerEventHandler::OnManagerStatusChanged(UI_ANIMATION_MANAGER_STATUS newStatus,
                                                              UI_ANIMATION_MANAGER_STATUS previousStatus) {
  if (m_pAnimationController != NULL) m_pAnimationController->OnAnimationManagerStatusChanged(newStatus, previousStatus);
  return S_OK;
}

CAnimationVariableChangeHandler::CAnimationVariableChangeHandler() : m_pAnimationController(NULL), m_nRef(1) {}
HRESULT CAnimationVariableChangeHandler::CreateInstance(CAnimationController* pController,
                                                        IUIAnimationVariableChangeHandler** pp) {
  if (pp == NULL) return E_POINTER;
  CAnimationVariableChangeHandler* p = new CAnimationVariableChangeHandler;
  p->SetAnimationController(pController);
  *pp = p;
  return S_OK;
}
_AFX_ANIM_HANDLER_IUNKNOWN(CAnimationVariableChangeHandler, _afxIidAnimVariableChange)
HRESULT CAnimationVariableChangeHandler::OnValueChanged(IUIAnimationStoryboard*, IUIAnimationVariable* variable,
                                                        DOUBLE newValue, DOUBLE previousValue) {
  if (m_pAnimationController == NULL) return S_OK;
  CAnimationBaseObject* pObject = NULL;
  CAnimationGroup* pGroup = NULL;
  m_pAnimationController->FindAnimationObject(variable, &pObject, &pGroup);
  m_pAnimationController->OnAnimationValueChanged(pGroup, pObject, variable, newValue, previousValue);
  return S_OK;
}

CAnimationVariableIntegerChangeHandler::CAnimationVariableIntegerChangeHandler()
    : m_pAnimationController(NULL), m_nRef(1) {}
HRESULT CAnimationVariableIntegerChangeHandler::CreateInstance(CAnimationController* pController,
                                                               IUIAnimationVariableIntegerChangeHandler** pp) {
  if (pp == NULL) return E_POINTER;
  CAnimationVariableIntegerChangeHandler* p = new CAnimationVariableIntegerChangeHandler;
  p->SetAnimationController(pController);
  *pp = p;
  return S_OK;
}
_AFX_ANIM_HANDLER_IUNKNOWN(CAnimationVariableIntegerChangeHandler, _afxIidAnimVariableIntChange)
HRESULT CAnimationVariableIntegerChangeHandler::OnIntegerValueChanged(IUIAnimationStoryboard*,
                                                                      IUIAnimationVariable* variable, INT32 newValue,
                                                                      INT32 previousValue) {
  if (m_pAnimationController == NULL) return S_OK;
  CAnimationBaseObject* pObject = NULL;
  CAnimationGroup* pGroup = NULL;
  m_pAnimationController->FindAnimationObject(variable, &pObject, &pGroup);
  m_pAnimationController->OnAnimationIntegerValueChanged(pGroup, pObject, variable, newValue, previousValue);
  return S_OK;
}

CAnimationStoryboardEventHandler::CAnimationStoryboardEventHandler() : m_pAnimationController(NULL), m_nRef(1) {}
HRESULT CAnimationStoryboardEventHandler::CreateInstance(CAnimationController* pController,
                                                         IUIAnimationStoryboardEventHandler** pp) {
  if (pp == NULL) return E_POINTER;
  CAnimationStoryboardEventHandler* p = new CAnimationStoryboardEventHandler;
  p->SetAnimationController(pController);
  *pp = p;
  return S_OK;
}
_AFX_ANIM_HANDLER_IUNKNOWN(CAnimationStoryboardEventHandler, _afxIidAnimStoryboardEvents)
HRESULT CAnimationStoryboardEventHandler::OnStoryboardStatusChanged(IUIAnimationStoryboard* storyboard,
                                                                    UI_ANIMATION_STORYBOARD_STATUS newStatus,
                                                                    UI_ANIMATION_STORYBOARD_STATUS previousStatus) {
  if (m_pAnimationController != NULL)
    m_pAnimationController->OnStoryboardStatusChanged(m_pAnimationController->FindAnimationGroup(storyboard),
                                                      newStatus, previousStatus);
  return S_OK;
}
HRESULT CAnimationStoryboardEventHandler::OnStoryboardUpdated(IUIAnimationStoryboard* storyboard) {
  if (m_pAnimationController != NULL)
    m_pAnimationController->OnStoryboardUpdated(m_pAnimationController->FindAnimationGroup(storyboard));
  return S_OK;
}

CAnimationTimerEventHandler::CAnimationTimerEventHandler() : m_pAnimationController(NULL), m_nRef(1) {}
HRESULT CAnimationTimerEventHandler::CreateInstance(CAnimationController* pController,
                                                    IUIAnimationTimerEventHandler** pp) {
  if (pp == NULL) return E_POINTER;
  CAnimationTimerEventHandler* p = new CAnimationTimerEventHandler;
  p->SetAnimationController(pController);
  *pp = p;
  return S_OK;
}
_AFX_ANIM_HANDLER_IUNKNOWN(CAnimationTimerEventHandler, _afxIidAnimTimerEvents)
HRESULT CAnimationTimerEventHandler::OnPreUpdate() {
  if (m_pAnimationController != NULL) m_pAnimationController->OnAnimationTimerPreUpdate();
  return S_OK;
}
HRESULT CAnimationTimerEventHandler::OnPostUpdate() {
  if (m_pAnimationController != NULL) m_pAnimationController->OnAnimationTimerPostUpdate();
  return S_OK;
}
HRESULT CAnimationTimerEventHandler::OnRenderingTooSlow(UINT32 fps) {
  if (m_pAnimationController != NULL) m_pAnimationController->OnAnimationTimerRenderingTooSlow(fps);
  return S_OK;
}

CAnimationPriorityComparisonHandler::CAnimationPriorityComparisonHandler(CAnimationController* pController,
                                                                         DWORD dwType)
    : m_pAnimationController(pController), m_dwType(dwType), m_nRef(1) {}
_AFX_ANIM_HANDLER_IUNKNOWN(CAnimationPriorityComparisonHandler, _afxIidAnimPriority)
HRESULT CAnimationPriorityComparisonHandler::HasPriority(IUIAnimationStoryboard* scheduledStoryboard,
                                                         IUIAnimationStoryboard* newStoryboard,
                                                         UI_ANIMATION_PRIORITY_EFFECT priorityEffect) {
  if (m_pAnimationController == NULL) return S_FALSE;
  CAnimationGroup* pScheduled = m_pAnimationController->FindAnimationGroup(scheduledStoryboard);
  CAnimationGroup* pNew = m_pAnimationController->FindAnimationGroup(newStoryboard);
  BOOL b = FALSE;
  switch (m_dwType) {
    case UI_ANIMATION_PH_CANCEL: b = m_pAnimationController->OnHasPriorityCancel(pScheduled, pNew, priorityEffect); break;
    case UI_ANIMATION_PH_CONCLUDE:
      b = m_pAnimationController->OnHasPriorityConclude(pScheduled, pNew, priorityEffect);
      break;
    case UI_ANIMATION_PH_COMPRESS:
      b = m_pAnimationController->OnHasPriorityCompress(pScheduled, pNew, priorityEffect);
      break;
    case UI_ANIMATION_PH_TRIM: b = m_pAnimationController->OnHasPriorityTrim(pScheduled, pNew, priorityEffect); break;
  }
  return b ? S_OK : S_FALSE;
}

// ---------------------------------------------------------------------
// CAnimationController

IMPLEMENT_DYNAMIC(CAnimationController, CObject)

// Windows' own Windows Animation, if it animates: a variable given an
// instantaneous transition has the new value after an update.
static BOOL _AfxAnimSystemWorks(IUIAnimationManager* pManager, IUIAnimationTransitionLibrary* pLibrary) {
  IUIAnimationVariable* pVar = NULL;
  IUIAnimationTransition* pTrans = NULL;
  IUIAnimationStoryboard* pStoryboard = NULL;
  double d = 0;
  BOOL bOK = SUCCEEDED(pManager->CreateAnimationVariable(0.0, &pVar)) &&
             SUCCEEDED(pLibrary->CreateInstantaneousTransition(1.0, &pTrans)) &&
             SUCCEEDED(pManager->CreateStoryboard(&pStoryboard)) &&
             SUCCEEDED(pStoryboard->AddTransition(pVar, pTrans)) && SUCCEEDED(pStoryboard->Schedule(0.0, NULL)) &&
             SUCCEEDED(pManager->Update(0.0, NULL)) && SUCCEEDED(pVar->GetValue(&d)) && d == 1.0;
  if (pStoryboard != NULL) pStoryboard->Release();
  if (pTrans != NULL) pTrans->Release();
  if (pVar != NULL) pVar->Release();
  return bOK;
}

CAnimationController::CAnimationController()
    : m_bIsValid(FALSE), m_bBuiltIn(FALSE), m_pRelatedWnd(NULL), m_pAnimationManager(NULL),
      m_pAnimationTimer(NULL), m_pTransitionLibrary(NULL), m_pTransitionFactory(NULL),
      m_pManagerEventHandler(NULL), m_pTimerEventHandler(NULL) {
  BOOL bSystem =
      SUCCEEDED(::CoCreateInstance(_afxClsidAnimManager, NULL, CLSCTX_INPROC_SERVER, _afxIidAnimManager,
                                   (void**)&m_pAnimationManager)) &&
      SUCCEEDED(::CoCreateInstance(_afxClsidAnimTimer, NULL, CLSCTX_INPROC_SERVER, _afxIidAnimTimer,
                                   (void**)&m_pAnimationTimer)) &&
      SUCCEEDED(::CoCreateInstance(_afxClsidAnimLibrary, NULL, CLSCTX_INPROC_SERVER, _afxIidAnimLibrary,
                                   (void**)&m_pTransitionLibrary)) &&
      SUCCEEDED(::CoCreateInstance(_afxClsidAnimFactory, NULL, CLSCTX_INPROC_SERVER, _afxIidAnimFactory,
                                   (void**)&m_pTransitionFactory)) &&
      _AfxAnimSystemWorks(m_pAnimationManager, m_pTransitionLibrary);
  if (!bSystem) {
    if (m_pAnimationManager != NULL) m_pAnimationManager->Shutdown();
    _AfxAnimRelease(m_pAnimationManager);
    _AfxAnimRelease(m_pAnimationTimer);
    _AfxAnimRelease(m_pTransitionLibrary);
    _AfxAnimRelease(m_pTransitionFactory);
    _AfxCreateUIAnimation(&m_pAnimationManager, &m_pAnimationTimer, &m_pTransitionLibrary, &m_pTransitionFactory);
    m_bBuiltIn = TRUE;
  }
  m_bIsValid = m_pAnimationManager != NULL && m_pAnimationTimer != NULL && m_pTransitionLibrary != NULL &&
               m_pTransitionFactory != NULL;
}

CAnimationController::~CAnimationController() {
  RemoveAllAnimationGroups();
  if (m_pAnimationTimer != NULL) {
    m_pAnimationTimer->SetTimerEventHandler(NULL);
    m_pAnimationTimer->SetTimerUpdateHandler(NULL, UI_ANIMATION_IDLE_BEHAVIOR_CONTINUE);
    m_pAnimationTimer->Disable();
  }
  if (m_pAnimationManager != NULL) {
    m_pAnimationManager->SetManagerEventHandler(NULL);
    m_pAnimationManager->SetCancelPriorityComparison(NULL);
    m_pAnimationManager->SetConcludePriorityComparison(NULL);
    m_pAnimationManager->SetCompressPriorityComparison(NULL);
    m_pAnimationManager->SetTrimPriorityComparison(NULL);
    m_pAnimationManager->Shutdown();
  }
  if (m_pManagerEventHandler != NULL)
    static_cast<CAnimationManagerEventHandler*>(m_pManagerEventHandler)->SetAnimationController(NULL);
  if (m_pTimerEventHandler != NULL)
    static_cast<CAnimationTimerEventHandler*>(m_pTimerEventHandler)->SetAnimationController(NULL);
  _AfxAnimRelease(m_pManagerEventHandler);
  _AfxAnimRelease(m_pTimerEventHandler);
  _AfxAnimRelease(m_pTransitionFactory);
  _AfxAnimRelease(m_pTransitionLibrary);
  _AfxAnimRelease(m_pAnimationTimer);
  _AfxAnimRelease(m_pAnimationManager);
}

BOOL CAnimationController::EnableAnimationManagerEvent(BOOL bEnable) {
  if (!m_bIsValid) return FALSE;
  if (bEnable) {
    if (m_pManagerEventHandler == NULL) CAnimationManagerEventHandler::CreateInstance(this, &m_pManagerEventHandler);
    return SUCCEEDED(m_pAnimationManager->SetManagerEventHandler(m_pManagerEventHandler));
  }
  return SUCCEEDED(m_pAnimationManager->SetManagerEventHandler(NULL));
}

BOOL CAnimationController::EnableAnimationTimerEventHandler(BOOL bEnable, UI_ANIMATION_IDLE_BEHAVIOR idleBehavior) {
  if (!m_bIsValid) return FALSE;
  if (!bEnable) {
    m_pAnimationTimer->SetTimerEventHandler(NULL);
    m_pAnimationTimer->SetTimerUpdateHandler(NULL, idleBehavior);
    m_pAnimationTimer->Disable();
    return TRUE;
  }
  if (m_pTimerEventHandler == NULL) CAnimationTimerEventHandler::CreateInstance(this, &m_pTimerEventHandler);
  IUIAnimationTimerUpdateHandler* pUpdate = NULL;
  if (FAILED(m_pAnimationManager->QueryInterface(_afxIidAnimTimerUpdate, (void**)&pUpdate))) return FALSE;
  HRESULT hr = m_pAnimationTimer->SetTimerUpdateHandler(pUpdate, idleBehavior);
  pUpdate->Release();
  if (FAILED(hr)) return FALSE;
  return SUCCEEDED(m_pAnimationTimer->SetTimerEventHandler(m_pTimerEventHandler));
}

BOOL CAnimationController::EnablePriorityComparisonHandler(DWORD dwHandlerType) {
  if (!m_bIsValid) return FALSE;
  static const DWORD types[4] = {UI_ANIMATION_PH_CANCEL, UI_ANIMATION_PH_CONCLUDE, UI_ANIMATION_PH_COMPRESS,
                                 UI_ANIMATION_PH_TRIM};
  for (int i = 0; i < 4; i++) {
    IUIAnimationPriorityComparison* p = NULL;
    if (dwHandlerType & types[i]) p = new CAnimationPriorityComparisonHandler(this, types[i]);
    switch (types[i]) {
      case UI_ANIMATION_PH_CANCEL: m_pAnimationManager->SetCancelPriorityComparison(p); break;
      case UI_ANIMATION_PH_CONCLUDE: m_pAnimationManager->SetConcludePriorityComparison(p); break;
      case UI_ANIMATION_PH_COMPRESS: m_pAnimationManager->SetCompressPriorityComparison(p); break;
      case UI_ANIMATION_PH_TRIM: m_pAnimationManager->SetTrimPriorityComparison(p); break;
    }
    if (p != NULL) p->Release();
  }
  return TRUE;
}

BOOL CAnimationController::EnableStoryboardEventHandler(UINT32 nGroupID, BOOL bEnable) {
  CAnimationGroup* pGroup = FindAnimationGroup(nGroupID);
  if (pGroup == NULL) return FALSE;
  pGroup->m_bStoryboardEvents = bEnable;
  if (pGroup->m_pStoryboard != NULL) {
    IUIAnimationStoryboardEventHandler* pHandler = NULL;
    if (bEnable) CAnimationStoryboardEventHandler::CreateInstance(this, &pHandler);
    pGroup->m_pStoryboard->SetStoryboardEventHandler(pHandler);
    if (pHandler != NULL) pHandler->Release();
  }
  return TRUE;
}

CAnimationGroup* CAnimationController::AddAnimationObject(CAnimationBaseObject* pObject) {
  if (pObject == NULL || !m_bIsValid) return NULL;
  if (pObject->m_pParentController != NULL && pObject->m_pParentController != this) return NULL;
  CAnimationGroup* pGroup = FindAnimationGroup(pObject->GetGroupID());
  if (pGroup == NULL) {
    pGroup = new CAnimationGroup(this, pObject->GetGroupID());
    m_lstAnimationGroups.AddTail(pGroup);
  }
  if (pGroup->m_lstAnimationObjects.Find(pObject) == NULL) pGroup->m_lstAnimationObjects.AddTail(pObject);
  pObject->m_pParentController = this;
  pObject->CreateAnimationVariables(m_pAnimationManager);
  return pGroup;
}

BOOL CAnimationController::AddKeyframeToGroup(UINT32 nGroupID, CBaseKeyFrame* pKeyframe) {
  CAnimationGroup* pGroup = FindAnimationGroup(nGroupID);
  if (pGroup == NULL || pKeyframe == NULL) return FALSE;
  if (pGroup->m_lstKeyFrames.Find(pKeyframe) == NULL) pGroup->m_lstKeyFrames.AddTail(pKeyframe);
  return TRUE;
}

CKeyFrame* CAnimationController::CreateKeyframe(UINT32 nGroupID, CBaseTransition* pTransition) {
  if (FindAnimationGroup(nGroupID) == NULL || pTransition == NULL) return NULL;
  CKeyFrame* pKey = new CKeyFrame(pTransition);
  AddKeyframeToGroup(nGroupID, pKey);
  return pKey;
}

CKeyFrame* CAnimationController::CreateKeyframe(UINT32 nGroupID, CBaseKeyFrame* pKeyframe,
                                                UI_ANIMATION_SECONDS offset) {
  if (FindAnimationGroup(nGroupID) == NULL) return NULL;
  CKeyFrame* pKey = new CKeyFrame(pKeyframe, offset);
  AddKeyframeToGroup(nGroupID, pKey);
  return pKey;
}

BOOL CAnimationController::AnimateGroup(UINT32 nGroupID, BOOL bScheduleNow) {
  CAnimationGroup* pGroup = FindAnimationGroup(nGroupID);
  if (pGroup == NULL || !m_bIsValid) return FALSE;
  OnBeforeAnimationStart(pGroup);
  BOOL bOK = pGroup->Animate(m_pAnimationManager, m_pAnimationTimer, bScheduleNow);
  // The transitions and keyframes are in the storyboard now.
  if (bOK) CleanUpGroup(pGroup);
  return bOK;
}

void CAnimationController::UpdateAnimationManager() {
  if (!m_bIsValid) return;
  UI_ANIMATION_SECONDS t = 0;
  if (SUCCEEDED(m_pAnimationTimer->GetTime(&t))) m_pAnimationManager->Update(t, NULL);
}

BOOL CAnimationController::IsAnimationInProgress() {
  if (!m_bIsValid) return FALSE;
  UI_ANIMATION_MANAGER_STATUS status = UI_ANIMATION_MANAGER_IDLE;
  m_pAnimationManager->GetStatus(&status);
  return status == UI_ANIMATION_MANAGER_BUSY;
}

CAnimationGroup* CAnimationController::FindAnimationGroup(UINT32 nGroupID) {
  POSITION pos = m_lstAnimationGroups.GetHeadPosition();
  while (pos != NULL) {
    CAnimationGroup* pGroup = m_lstAnimationGroups.GetNext(pos);
    if (pGroup->GetGroupID() == nGroupID) return pGroup;
  }
  return NULL;
}

CAnimationGroup* CAnimationController::FindAnimationGroup(IUIAnimationStoryboard* pStoryboard) {
  if (pStoryboard == NULL) return NULL;
  POSITION pos = m_lstAnimationGroups.GetHeadPosition();
  while (pos != NULL) {
    CAnimationGroup* pGroup = m_lstAnimationGroups.GetNext(pos);
    if (pGroup->m_pStoryboard == pStoryboard) return pGroup;
  }
  return NULL;
}

BOOL CAnimationController::FindAnimationObject(IUIAnimationVariable* pVariable, CAnimationBaseObject** ppObject,
                                               CAnimationGroup** ppGroup) {
  if (ppObject != NULL) *ppObject = NULL;
  if (ppGroup != NULL) *ppGroup = NULL;
  POSITION pos = m_lstAnimationGroups.GetHeadPosition();
  while (pos != NULL) {
    CAnimationGroup* pGroup = m_lstAnimationGroups.GetNext(pos);
    CAnimationBaseObject* pObject = pGroup->FindAnimationObject(pVariable);
    if (pObject != NULL) {
      if (ppObject != NULL) *ppObject = pObject;
      if (ppGroup != NULL) *ppGroup = pGroup;
      return TRUE;
    }
  }
  return FALSE;
}

void CAnimationController::CleanUpGroup(UINT32 nGroupID) {
  CAnimationGroup* pGroup = FindAnimationGroup(nGroupID);
  if (pGroup != NULL) CleanUpGroup(pGroup);
}

void CAnimationController::CleanUpGroup(CAnimationGroup* pGroup) {
  if (pGroup == NULL) return;
  if (pGroup->m_bAutoclearTransitions) pGroup->RemoveTransitions();
  if (pGroup->m_bAutodestroyKeyframes) pGroup->RemoveKeyframes();
}

void CAnimationController::RemoveAllAnimationGroups() {
  while (!m_lstAnimationGroups.IsEmpty()) delete m_lstAnimationGroups.RemoveHead();
}

void CAnimationController::RemoveAnimationGroup(UINT32 nGroupID) {
  POSITION pos = m_lstAnimationGroups.GetHeadPosition();
  while (pos != NULL) {
    POSITION posThis = pos;
    CAnimationGroup* pGroup = m_lstAnimationGroups.GetNext(pos);
    if (pGroup->GetGroupID() == nGroupID) {
      m_lstAnimationGroups.RemoveAt(posThis);
      delete pGroup;
      return;
    }
  }
}

void CAnimationController::RemoveAnimationObject(CAnimationBaseObject* pObject, BOOL bNoDelete) {
  if (pObject == NULL) return;
  POSITION pos = m_lstAnimationGroups.GetHeadPosition();
  while (pos != NULL) {
    CAnimationGroup* pGroup = m_lstAnimationGroups.GetNext(pos);
    POSITION posObject = pGroup->m_lstAnimationObjects.Find(pObject);
    if (posObject == NULL) continue;
    pGroup->m_lstAnimationObjects.RemoveAt(posObject);
    pObject->m_pParentController = NULL;
    if (pGroup->m_bAutodestroyAnimationObjects && !bNoDelete) delete pObject;
    return;
  }
}

void CAnimationController::RemoveTransitions(UINT32 nGroupID) {
  CAnimationGroup* pGroup = FindAnimationGroup(nGroupID);
  if (pGroup != NULL) pGroup->RemoveTransitions();
}

void CAnimationController::OnAnimationManagerStatusChanged(UI_ANIMATION_MANAGER_STATUS, UI_ANIMATION_MANAGER_STATUS) {}
void CAnimationController::OnAnimationValueChanged(CAnimationGroup*, CAnimationBaseObject*, IUIAnimationVariable*,
                                                   DOUBLE, DOUBLE) {}
void CAnimationController::OnAnimationIntegerValueChanged(CAnimationGroup*, CAnimationBaseObject*,
                                                          IUIAnimationVariable*, INT32, INT32) {}
void CAnimationController::OnStoryboardStatusChanged(CAnimationGroup*, UI_ANIMATION_STORYBOARD_STATUS,
                                                     UI_ANIMATION_STORYBOARD_STATUS) {}
void CAnimationController::OnStoryboardUpdated(CAnimationGroup*) {}
BOOL CAnimationController::OnHasPriorityCancel(CAnimationGroup*, CAnimationGroup*, UI_ANIMATION_PRIORITY_EFFECT) {
  return FALSE;
}
BOOL CAnimationController::OnHasPriorityConclude(CAnimationGroup*, CAnimationGroup*, UI_ANIMATION_PRIORITY_EFFECT) {
  return FALSE;
}
BOOL CAnimationController::OnHasPriorityTrim(CAnimationGroup*, CAnimationGroup*, UI_ANIMATION_PRIORITY_EFFECT) {
  return FALSE;
}
BOOL CAnimationController::OnHasPriorityCompress(CAnimationGroup*, CAnimationGroup*, UI_ANIMATION_PRIORITY_EFFECT) {
  return FALSE;
}
void CAnimationController::OnAnimationTimerPreUpdate() {}

// After each frame the related window paints the new values.
void CAnimationController::OnAnimationTimerPostUpdate() {
  if (m_pRelatedWnd != NULL && ::IsWindow(m_pRelatedWnd->GetSafeHwnd())) {
    m_pRelatedWnd->Invalidate(FALSE);
    m_pRelatedWnd->UpdateWindow();
  }
}

void CAnimationController::OnAnimationTimerRenderingTooSlow(UINT32) {}
void CAnimationController::OnBeforeAnimationStart(CAnimationGroup*) {}
void CAnimationController::OnAfterSchedule(CAnimationGroup*) {}

#endif  // !_AFX_WIN16 && !_WINPORT
