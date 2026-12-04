// afxanimationcontroller.h - the animation classes (MFC 10) over Windows
// Animation: CAnimationController keeps groups of animation objects
// (CAnimationValue, CAnimationPoint, CAnimationSize, CAnimationColor,
// CAnimationRect), each of animation variables; transitions given to the
// variables (CLinearTransition, CAccelerateDecelerateTransition, ...) and
// keyframes (CKeyFrame) make a storyboard for the group, which the
// animation manager plays.
//
// Where Windows has no Windows Animation (before Windows 7), or what it has
// does not animate, the library's own manager, timer and transitions take
// its place, behind the same interfaces.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXANIMATIONCONTROLLER_H__
#define __AFXANIMATIONCONTROLLER_H__

#ifndef __AFXWIN_H__
#include <afxwin.h>
#endif
#ifdef _WINPORT
#error afxanimationcontroller.h is not there on the portable layer yet
#endif
#include <uianimation.h>

class CAnimationController;
class CAnimationGroup;
class CAnimationBaseObject;
class CAnimationVariable;
class CBaseTransition;
class CBaseKeyFrame;
class CKeyFrame;

// Which priority comparisons EnablePriorityComparisonHandler sets.
#define UI_ANIMATION_PH_NONE 0x0
#define UI_ANIMATION_PH_CANCEL 0x1
#define UI_ANIMATION_PH_CONCLUDE 0x2
#define UI_ANIMATION_PH_COMPRESS 0x4
#define UI_ANIMATION_PH_TRIM 0x8
#define UI_ANIMATION_PH_ALL (UI_ANIMATION_PH_CANCEL | UI_ANIMATION_PH_CONCLUDE | UI_ANIMATION_PH_COMPRESS | UI_ANIMATION_PH_TRIM)

// ---------------------------------------------------------------------
// Transitions

class CBaseTransition : public CObject {
public:
  enum TRANSITION_TYPE {
    UNKNOWN,
    ACCELERATE_DECELERATE,
    CONSTANT,
    CUBIC,
    CUSTOM,
    DISCRETE,
    INSTANTANEOUS,
    LINEAR,
    LINEAR_FROM_SPEED,
    PARABOLIC_FROM_ACCELERATION,
    REVERSAL,
    SINUSOIDAL_FROM_RANGE,
    SINUSOIDAL_FROM_VELOCITY,
    SMOOTH_STOP
  };

  CBaseTransition();
  virtual ~CBaseTransition();

  // The Windows Animation transition, made the first time.
  virtual BOOL Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory) = 0;
  IUIAnimationTransition* GetTransition(IUIAnimationTransitionLibrary* pLibrary,
                                        IUIAnimationTransitionFactory* pFactory);
  IUIAnimationTransition* GetTransition() { return m_transition; }
  void Clear();

  TRANSITION_TYPE GetType() const { return m_type; }
  BOOL IsAdded() { return m_bAdded; }
  void SetKeyframes(CBaseKeyFrame* pStart = NULL, CBaseKeyFrame* pEnd = NULL) {
    m_pStartKeyframe = pStart;
    m_pEndKeyframe = pEnd;
  }
  CBaseKeyFrame* GetStartKeyframe() { return m_pStartKeyframe; }
  CBaseKeyFrame* GetEndKeyframe() { return m_pEndKeyframe; }
  void SetRelatedVariable(IUIAnimationVariable* pVariable);
  IUIAnimationVariable* GetRelatedVariable() { return m_pRelatedVariable; }

  BOOL AddToStoryboard(IUIAnimationStoryboard* pStoryboard);
  BOOL AddToStoryboardAtKeyframes(IUIAnimationStoryboard* pStoryboard);

protected:
  IUIAnimationTransition* m_transition;
  TRANSITION_TYPE m_type;
  CBaseKeyFrame* m_pStartKeyframe;
  CBaseKeyFrame* m_pEndKeyframe;
  IUIAnimationVariable* m_pRelatedVariable;
  BOOL m_bAdded;
};

class CAccelerateDecelerateTransition : public CBaseTransition {
public:
  CAccelerateDecelerateTransition(UI_ANIMATION_SECONDS duration, DOUBLE finalValue, DOUBLE accelerationRatio = 0.3,
                                  DOUBLE decelerationRatio = 0.3);
  virtual BOOL Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory);
  UI_ANIMATION_SECONDS m_duration;
  DOUBLE m_finalValue, m_accelerationRatio, m_decelerationRatio;
};

class CConstantTransition : public CBaseTransition {
public:
  explicit CConstantTransition(UI_ANIMATION_SECONDS duration);
  virtual BOOL Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory);
  UI_ANIMATION_SECONDS m_duration;
};

class CCubicTransition : public CBaseTransition {
public:
  CCubicTransition(UI_ANIMATION_SECONDS duration, DOUBLE finalValue, DOUBLE finalVelocity);
  virtual BOOL Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory);
  UI_ANIMATION_SECONDS m_duration;
  DOUBLE m_dblFinalValue, m_dblFinalVelocity;
};

class CDiscreteTransition : public CBaseTransition {
public:
  CDiscreteTransition(UI_ANIMATION_SECONDS delay, DOUBLE dblFinalValue, UI_ANIMATION_SECONDS hold);
  virtual BOOL Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory);
  UI_ANIMATION_SECONDS m_delay;
  DOUBLE m_dblFinalValue;
  UI_ANIMATION_SECONDS m_hold;
};

class CInstantaneousTransition : public CBaseTransition {
public:
  explicit CInstantaneousTransition(DOUBLE dblFinalValue);
  virtual BOOL Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory);
  DOUBLE m_dblFinalValue;
};

class CLinearTransition : public CBaseTransition {
public:
  CLinearTransition(UI_ANIMATION_SECONDS duration, DOUBLE dblFinalValue);
  virtual BOOL Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory);
  UI_ANIMATION_SECONDS m_duration;
  DOUBLE m_dblFinalValue;
};

class CLinearTransitionFromSpeed : public CBaseTransition {
public:
  CLinearTransitionFromSpeed(DOUBLE dblSpeed, DOUBLE dblFinalValue);
  virtual BOOL Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory);
  DOUBLE m_dblSpeed, m_dblFinalValue;
};

class CParabolicTransitionFromAcceleration : public CBaseTransition {
public:
  CParabolicTransitionFromAcceleration(DOUBLE dblFinalValue, DOUBLE dblFinalVelocity, DOUBLE dblAcceleration);
  virtual BOOL Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory);
  DOUBLE m_dblFinalValue, m_dblFinalVelocity, m_dblAcceleration;
};

class CReversalTransition : public CBaseTransition {
public:
  explicit CReversalTransition(UI_ANIMATION_SECONDS duration);
  virtual BOOL Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory);
  UI_ANIMATION_SECONDS m_duration;
};

class CSinusoidalTransitionFromRange : public CBaseTransition {
public:
  CSinusoidalTransitionFromRange(UI_ANIMATION_SECONDS duration, DOUBLE dblMinimumValue, DOUBLE dblMaximumValue,
                                 UI_ANIMATION_SECONDS period, UI_ANIMATION_SLOPE slope);
  virtual BOOL Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory);
  UI_ANIMATION_SECONDS m_duration;
  DOUBLE m_dblMinimumValue, m_dblMaximumValue;
  UI_ANIMATION_SECONDS m_period;
  UI_ANIMATION_SLOPE m_slope;
};

class CSinusoidalTransitionFromVelocity : public CBaseTransition {
public:
  CSinusoidalTransitionFromVelocity(UI_ANIMATION_SECONDS duration, UI_ANIMATION_SECONDS period);
  virtual BOOL Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory);
  UI_ANIMATION_SECONDS m_duration, m_period;
};

class CSmoothStopTransition : public CBaseTransition {
public:
  CSmoothStopTransition(UI_ANIMATION_SECONDS maximumDuration, DOUBLE dblFinalValue);
  virtual BOOL Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory);
  UI_ANIMATION_SECONDS m_maximumDuration;
  DOUBLE m_dblFinalValue;
};

// A transition the program computes itself.
class CCustomInterpolator : public CObject {
public:
  CCustomInterpolator();
  CCustomInterpolator(UI_ANIMATION_SECONDS duration, DOUBLE finalValue);
  virtual ~CCustomInterpolator() {}

  void Init(UI_ANIMATION_SECONDS duration, DOUBLE finalValue);
  virtual BOOL SetInitialValueAndVelocity(DOUBLE initialValue, DOUBLE initialVelocity);
  virtual BOOL SetDuration(UI_ANIMATION_SECONDS duration);
  virtual BOOL GetDuration(UI_ANIMATION_SECONDS* duration);
  virtual BOOL GetFinalValue(DOUBLE* value);
  virtual BOOL InterpolateValue(UI_ANIMATION_SECONDS offset, DOUBLE* value);
  virtual BOOL InterpolateVelocity(UI_ANIMATION_SECONDS offset, DOUBLE* velocity);
  virtual BOOL GetDependencies(UI_ANIMATION_DEPENDENCIES* initialValueDependencies,
                               UI_ANIMATION_DEPENDENCIES* initialVelocityDependencies,
                               UI_ANIMATION_DEPENDENCIES* durationDependencies);

protected:
  UI_ANIMATION_SECONDS m_duration;
  DOUBLE m_finalValue, m_initialValue, m_initialVelocity, m_currentValue, m_currentVelocity;
};

// The IUIAnimationInterpolator that passes the calls to a CCustomInterpolator.
class CInterpolatorBase : public IUIAnimationInterpolator {
public:
  CInterpolatorBase();
  virtual ~CInterpolatorBase() {}
  static HRESULT CreateInstance(CCustomInterpolator* pInterpolator, IUIAnimationInterpolator** ppHandler);
  void SetCustomInterpolator(CCustomInterpolator* pInterpolator) { m_pInterpolator = pInterpolator; }

  STDMETHOD(QueryInterface)(REFIID riid, void** ppv);
  STDMETHOD_(ULONG, AddRef)();
  STDMETHOD_(ULONG, Release)();
  STDMETHOD(SetInitialValueAndVelocity)(DOUBLE initialValue, DOUBLE initialVelocity);
  STDMETHOD(SetDuration)(UI_ANIMATION_SECONDS duration);
  STDMETHOD(GetDuration)(UI_ANIMATION_SECONDS* duration);
  STDMETHOD(GetFinalValue)(DOUBLE* value);
  STDMETHOD(InterpolateValue)(UI_ANIMATION_SECONDS offset, DOUBLE* value);
  STDMETHOD(InterpolateVelocity)(UI_ANIMATION_SECONDS offset, DOUBLE* velocity);
  STDMETHOD(GetDependencies)(UI_ANIMATION_DEPENDENCIES* initialValueDependencies,
                             UI_ANIMATION_DEPENDENCIES* initialVelocityDependencies,
                             UI_ANIMATION_DEPENDENCIES* durationDependencies);

protected:
  CCustomInterpolator* m_pInterpolator;
  ULONG m_nRef;
};

class CCustomTransition : public CBaseTransition {
public:
  explicit CCustomTransition(CCustomInterpolator* pInterpolator);
  virtual BOOL Create(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory);
  void SetInitialValue(DOUBLE initialValue);
  void SetInitialVelocity(DOUBLE initialVelocity);

protected:
  CCustomInterpolator* m_pInterpolator;
  BOOL m_bInitialValueSpecified, m_bInitialVelocitySpecified;
  DOUBLE m_initialValue, m_initialVelocity;
};

// ---------------------------------------------------------------------
// Keyframes

class CBaseKeyFrame : public CObject {
public:
  CBaseKeyFrame();
  virtual ~CBaseKeyFrame() {}
  // Puts the keyframe in the storyboard; with bDeepAdd, what it depends on
  // first.
  virtual BOOL AddToStoryboard(IUIAnimationStoryboard* pStoryboard, BOOL bDeepAdd);
  UI_ANIMATION_KEYFRAME GetAnimationKeyframe() const { return m_keyframe; }
  BOOL IsAdded() const { return m_bAdded; }
  BOOL IsKeyframeAtOffset() const { return m_bIsKeyframeAtOffset; }

protected:
  UI_ANIMATION_KEYFRAME m_keyframe;
  BOOL m_bAdded;
  BOOL m_bIsKeyframeAtOffset;
  friend class CAnimationGroup;
};

class CKeyFrame : public CBaseKeyFrame {
public:
  // At the end of a transition.
  explicit CKeyFrame(CBaseTransition* pTransition);
  // At an offset from another keyframe.
  CKeyFrame(CBaseKeyFrame* pKeyframe, UI_ANIMATION_SECONDS offset = 0.0);

  virtual BOOL AddToStoryboard(IUIAnimationStoryboard* pStoryboard, BOOL bDeepAdd);
  BOOL AddToStoryboardAfterTransition(IUIAnimationStoryboard* pStoryboard, BOOL bDeepAdd);
  BOOL AddToStoryboardAtOffset(IUIAnimationStoryboard* pStoryboard, BOOL bDeepAdd);
  CBaseKeyFrame* GetExistingKeyframe() { return m_pExistingKeyFrame; }
  UI_ANIMATION_SECONDS GetOffset() { return m_offset; }
  CBaseTransition* GetTransition() { return m_pTransition; }

protected:
  CBaseKeyFrame* m_pExistingKeyFrame;
  UI_ANIMATION_SECONDS m_offset;
  CBaseTransition* m_pTransition;
};

// ---------------------------------------------------------------------
// Animation variables and objects

class CAnimationVariable {
public:
  CAnimationVariable(DOUBLE dblDefaultValue = 0.0);
  virtual ~CAnimationVariable();

  virtual BOOL Create(IUIAnimationManager* pManager);
  IUIAnimationVariable* GetVariable() { return m_variable; }
  void SetDefaultValue(DOUBLE dblDefaultValue);
  DOUBLE GetDefaultValue() const { return m_dblDefaultValue; }
  // The current value; the default before the variable is made.
  HRESULT GetValue(DOUBLE& dblValue);
  HRESULT GetValue(INT32& nValue);

  void AddTransition(CBaseTransition* pTransition);
  void ClearTransitions(BOOL bAutodestroy);
  BOOL CreateTransitions(IUIAnimationTransitionLibrary* pLibrary, IUIAnimationTransitionFactory* pFactory);
  void ApplyTransitions(CAnimationController* pController, IUIAnimationStoryboard* pStoryboard,
                        BOOL bDependOnKeyframes);

  void EnableValueChangedEvent(CAnimationController* pController, BOOL bEnable);
  void EnableIntegerValueChangedEvent(CAnimationController* pController, BOOL bEnable);

  void SetParentAnimationObject(CAnimationBaseObject* pParentObject) { m_pParentObject = pParentObject; }
  CAnimationBaseObject* GetParentAnimationObject() { return m_pParentObject; }

  // The transitions given, for the next animation.
  CObList m_lstTransitions;

protected:
  DOUBLE m_dblDefaultValue;
  IUIAnimationVariable* m_variable;
  CAnimationBaseObject* m_pParentObject;
};

class CAnimationBaseObject : public CObject {
  DECLARE_DYNAMIC(CAnimationBaseObject)
public:
  CAnimationBaseObject();
  CAnimationBaseObject(UINT32 nGroupID, UINT32 nObjectID = (UINT32)-1, DWORD_PTR dwUserData = 0);
  virtual ~CAnimationBaseObject();

  UINT32 GetGroupID() const { return m_nGroupID; }
  UINT32 GetObjectID() const { return m_nObjectID; }
  void SetID(UINT32 nObjectID, UINT32 nGroupID = 0);
  DWORD_PTR GetUserData() const { return m_dwUserData; }
  void SetUserData(DWORD_PTR dwUserData) { m_dwUserData = dwUserData; }
  BOOL GetAutodestroyTransitions() const { return m_bAutodestroyTransitions; }
  void SetAutodestroyTransitions(BOOL bValue) { m_bAutodestroyTransitions = bValue; }

  virtual BOOL CreateAnimationVariables(IUIAnimationManager* pManager);
  virtual BOOL ApplyTransitions(IUIAnimationStoryboard* pStoryboard, BOOL bDependOnKeyframes);
  virtual void ClearTransitions(BOOL bAutodestroy);
  virtual BOOL CreateTransitions();
  virtual BOOL ContainsVariable(IUIAnimationVariable* pVariable);
  void DetachFromController();
  virtual void EnableValueChangedEvent(CAnimationController* pController, BOOL bEnable);
  virtual void EnableIntegerValueChangedEvent(CAnimationController* pController, BOOL bEnable);

protected:
  virtual void GetAnimationVariableList(CList<CAnimationVariable*, CAnimationVariable*>& lst) = 0;
  virtual void SetParentAnimationObjects();

  BOOL m_bAutodestroyTransitions;
  DWORD_PTR m_dwUserData;
  UINT32 m_nGroupID;
  UINT32 m_nObjectID;
  CAnimationController* m_pParentController;
  friend class CAnimationController;
  friend class CAnimationGroup;
  friend class CAnimationVariable;
};

class CAnimationValue : public CAnimationBaseObject {
  DECLARE_DYNAMIC(CAnimationValue)
public:
  CAnimationValue();
  CAnimationValue(DOUBLE dblDefaultValue, UINT32 nGroupID, UINT32 nObjectID = (UINT32)-1, DWORD_PTR dwUserData = 0);

  void AddTransition(CBaseTransition* pTransition);
  BOOL GetValue(DOUBLE& dblValue);
  BOOL GetValue(INT32& nValue);
  CAnimationVariable& GetVariable() { return m_value; }
  void SetDefaultValue(DOUBLE dblDefaultValue);
  operator DOUBLE();
  operator INT32();
  void operator=(DOUBLE dblVal);
  void operator=(INT32 nVal);

protected:
  virtual void GetAnimationVariableList(CList<CAnimationVariable*, CAnimationVariable*>& lst);
  CAnimationVariable m_value;
};

class CAnimationPoint : public CAnimationBaseObject {
  DECLARE_DYNAMIC(CAnimationPoint)
public:
  CAnimationPoint();
  CAnimationPoint(const CPoint& ptDefault, UINT32 nGroupID, UINT32 nObjectID = (UINT32)-1, DWORD_PTR dwUserData = 0);

  void AddTransition(CBaseTransition* pXTransition, CBaseTransition* pYTransition);
  CPoint GetDefaultValue();
  BOOL GetValue(CPoint& ptValue);
  CAnimationVariable& GetX() { return m_xValue; }
  CAnimationVariable& GetY() { return m_yValue; }
  void SetDefaultValue(const POINT& ptDefault);
  operator CPoint();
  void operator=(const POINT& pt);

protected:
  virtual void GetAnimationVariableList(CList<CAnimationVariable*, CAnimationVariable*>& lst);
  CAnimationVariable m_xValue, m_yValue;
};

class CAnimationSize : public CAnimationBaseObject {
  DECLARE_DYNAMIC(CAnimationSize)
public:
  CAnimationSize();
  CAnimationSize(const CSize& szDefault, UINT32 nGroupID, UINT32 nObjectID = (UINT32)-1, DWORD_PTR dwUserData = 0);

  void AddTransition(CBaseTransition* pCXTransition, CBaseTransition* pCYTransition);
  CSize GetDefaultValue();
  BOOL GetValue(CSize& szValue);
  CAnimationVariable& GetCX() { return m_cxValue; }
  CAnimationVariable& GetCY() { return m_cyValue; }
  void SetDefaultValue(const CSize& szDefault);
  operator CSize();
  void operator=(const CSize& sz);

protected:
  virtual void GetAnimationVariableList(CList<CAnimationVariable*, CAnimationVariable*>& lst);
  CAnimationVariable m_cxValue, m_cyValue;
};

class CAnimationColor : public CAnimationBaseObject {
  DECLARE_DYNAMIC(CAnimationColor)
public:
  CAnimationColor();
  CAnimationColor(COLORREF color, UINT32 nGroupID, UINT32 nObjectID = (UINT32)-1, DWORD_PTR dwUserData = 0);

  void AddTransition(CBaseTransition* pRTransition, CBaseTransition* pGTransition, CBaseTransition* pBTransition);
  COLORREF GetDefaultValue();
  BOOL GetValue(COLORREF& color);
  CAnimationVariable& GetR() { return m_rValue; }
  CAnimationVariable& GetG() { return m_gValue; }
  CAnimationVariable& GetB() { return m_bValue; }
  void SetDefaultValue(COLORREF color);
  operator COLORREF();
  void operator=(COLORREF color);

protected:
  virtual void GetAnimationVariableList(CList<CAnimationVariable*, CAnimationVariable*>& lst);
  CAnimationVariable m_rValue, m_gValue, m_bValue;
};

class CAnimationRect : public CAnimationBaseObject {
  DECLARE_DYNAMIC(CAnimationRect)
public:
  CAnimationRect();
  CAnimationRect(const CRect& rect, UINT32 nGroupID, UINT32 nObjectID = (UINT32)-1, DWORD_PTR dwUserData = 0);
  CAnimationRect(const CPoint& pt, const CSize& sz, UINT32 nGroupID, UINT32 nObjectID = (UINT32)-1,
                 DWORD_PTR dwUserData = 0);
  CAnimationRect(int nLeft, int nTop, int nRight, int nBottom, UINT32 nGroupID, UINT32 nObjectID = (UINT32)-1,
                 DWORD_PTR dwUserData = 0);

  void AddTransition(CBaseTransition* pLeftTransition, CBaseTransition* pTopTransition,
                     CBaseTransition* pRightTransition, CBaseTransition* pBottomTransition);
  CRect GetDefaultValue();
  BOOL GetValue(CRect& rect);
  CAnimationVariable& GetLeft() { return m_leftValue; }
  CAnimationVariable& GetTop() { return m_topValue; }
  CAnimationVariable& GetRight() { return m_rightValue; }
  CAnimationVariable& GetBottom() { return m_bottomValue; }
  void SetDefaultValue(const CRect& rect);
  operator RECT();
  void operator=(const RECT& rect);

  // With a fixed size, the right and bottom follow the left and top.
  BOOL m_bFixedSize;

protected:
  virtual void GetAnimationVariableList(CList<CAnimationVariable*, CAnimationVariable*>& lst);
  CAnimationVariable m_leftValue, m_topValue, m_rightValue, m_bottomValue;
  CSize m_szInitial;
};

// ---------------------------------------------------------------------
// A group of animation objects: they animate together, in one storyboard.

class CAnimationGroup {
public:
  CAnimationGroup(CAnimationController* pParentController, UINT32 nGroupID);
  virtual ~CAnimationGroup();

  UINT32 GetGroupID() const { return m_nGroupID; }
  IUIAnimationStoryboard* GetStoryboard() { return m_pStoryboard; }

  BOOL Animate(IUIAnimationManager* pManager, IUIAnimationTimer* pTimer, BOOL bScheduleNow);
  BOOL Schedule(IUIAnimationTimer* pTimer, UI_ANIMATION_SECONDS time);
  void ApplyTransitions();
  void RemoveKeyframes();
  void RemoveTransitions();
  CAnimationBaseObject* FindAnimationObject(IUIAnimationVariable* pVariable);

  CObList m_lstAnimationObjects;
  CObList m_lstKeyFrames;
  BOOL m_bAutoclearTransitions;
  BOOL m_bAutodestroyAnimationObjects;
  BOOL m_bAutodestroyKeyframes;

protected:
  BOOL CreateTransitions();
  void AddKeyframes(IUIAnimationStoryboard* pStoryboard, BOOL bAddDeep);
  void AddTransitions(IUIAnimationStoryboard* pStoryboard, BOOL bDependOnKeyframes);

  UINT32 m_nGroupID;
  CAnimationController* m_pParentController;
  IUIAnimationStoryboard* m_pStoryboard;
  BOOL m_bStoryboardEvents;
  friend class CAnimationController;
};

// ---------------------------------------------------------------------
// The event handlers: COM objects that pass the events to the controller.

class CAnimationManagerEventHandler : public IUIAnimationManagerEventHandler {
public:
  CAnimationManagerEventHandler();
  virtual ~CAnimationManagerEventHandler() {}
  static HRESULT CreateInstance(CAnimationController* pAnimationController,
                                IUIAnimationManagerEventHandler** ppManagerEventHandler);
  void SetAnimationController(CAnimationController* pAnimationController) { m_pAnimationController = pAnimationController; }
  STDMETHOD(QueryInterface)(REFIID riid, void** ppv);
  STDMETHOD_(ULONG, AddRef)();
  STDMETHOD_(ULONG, Release)();
  STDMETHOD(OnManagerStatusChanged)(UI_ANIMATION_MANAGER_STATUS newStatus, UI_ANIMATION_MANAGER_STATUS previousStatus);

protected:
  CAnimationController* m_pAnimationController;
  ULONG m_nRef;
};

class CAnimationVariableChangeHandler : public IUIAnimationVariableChangeHandler {
public:
  CAnimationVariableChangeHandler();
  virtual ~CAnimationVariableChangeHandler() {}
  static HRESULT CreateInstance(CAnimationController* pAnimationController,
                                IUIAnimationVariableChangeHandler** ppHandler);
  void SetAnimationController(CAnimationController* pAnimationController) { m_pAnimationController = pAnimationController; }
  STDMETHOD(QueryInterface)(REFIID riid, void** ppv);
  STDMETHOD_(ULONG, AddRef)();
  STDMETHOD_(ULONG, Release)();
  STDMETHOD(OnValueChanged)(IUIAnimationStoryboard* storyboard, IUIAnimationVariable* variable, DOUBLE newValue,
                            DOUBLE previousValue);

protected:
  CAnimationController* m_pAnimationController;
  ULONG m_nRef;
};

class CAnimationVariableIntegerChangeHandler : public IUIAnimationVariableIntegerChangeHandler {
public:
  CAnimationVariableIntegerChangeHandler();
  virtual ~CAnimationVariableIntegerChangeHandler() {}
  static HRESULT CreateInstance(CAnimationController* pAnimationController,
                                IUIAnimationVariableIntegerChangeHandler** ppHandler);
  void SetAnimationController(CAnimationController* pAnimationController) { m_pAnimationController = pAnimationController; }
  STDMETHOD(QueryInterface)(REFIID riid, void** ppv);
  STDMETHOD_(ULONG, AddRef)();
  STDMETHOD_(ULONG, Release)();
  STDMETHOD(OnIntegerValueChanged)(IUIAnimationStoryboard* storyboard, IUIAnimationVariable* variable, INT32 newValue,
                                   INT32 previousValue);

protected:
  CAnimationController* m_pAnimationController;
  ULONG m_nRef;
};

class CAnimationStoryboardEventHandler : public IUIAnimationStoryboardEventHandler {
public:
  CAnimationStoryboardEventHandler();
  virtual ~CAnimationStoryboardEventHandler() {}
  static HRESULT CreateInstance(CAnimationController* pAnimationController,
                                IUIAnimationStoryboardEventHandler** ppHandler);
  void SetAnimationController(CAnimationController* pAnimationController) { m_pAnimationController = pAnimationController; }
  STDMETHOD(QueryInterface)(REFIID riid, void** ppv);
  STDMETHOD_(ULONG, AddRef)();
  STDMETHOD_(ULONG, Release)();
  STDMETHOD(OnStoryboardStatusChanged)(IUIAnimationStoryboard* storyboard, UI_ANIMATION_STORYBOARD_STATUS newStatus,
                                       UI_ANIMATION_STORYBOARD_STATUS previousStatus);
  STDMETHOD(OnStoryboardUpdated)(IUIAnimationStoryboard* storyboard);

protected:
  CAnimationController* m_pAnimationController;
  ULONG m_nRef;
};

class CAnimationTimerEventHandler : public IUIAnimationTimerEventHandler {
public:
  CAnimationTimerEventHandler();
  virtual ~CAnimationTimerEventHandler() {}
  static HRESULT CreateInstance(CAnimationController* pAnimationController, IUIAnimationTimerEventHandler** ppHandler);
  void SetAnimationController(CAnimationController* pAnimationController) { m_pAnimationController = pAnimationController; }
  STDMETHOD(QueryInterface)(REFIID riid, void** ppv);
  STDMETHOD_(ULONG, AddRef)();
  STDMETHOD_(ULONG, Release)();
  STDMETHOD(OnPreUpdate)();
  STDMETHOD(OnPostUpdate)();
  STDMETHOD(OnRenderingTooSlow)(UINT32 fps);

protected:
  CAnimationController* m_pAnimationController;
  ULONG m_nRef;
};

// One of the four priority comparisons (UI_ANIMATION_PH_CANCEL, ...).
class CAnimationPriorityComparisonHandler : public IUIAnimationPriorityComparison {
public:
  CAnimationPriorityComparisonHandler(CAnimationController* pAnimationController, DWORD dwType);
  virtual ~CAnimationPriorityComparisonHandler() {}
  STDMETHOD(QueryInterface)(REFIID riid, void** ppv);
  STDMETHOD_(ULONG, AddRef)();
  STDMETHOD_(ULONG, Release)();
  STDMETHOD(HasPriority)(IUIAnimationStoryboard* scheduledStoryboard, IUIAnimationStoryboard* newStoryboard,
                         UI_ANIMATION_PRIORITY_EFFECT priorityEffect);

protected:
  CAnimationController* m_pAnimationController;
  DWORD m_dwType;
  ULONG m_nRef;
};

// ---------------------------------------------------------------------
// The controller

class CAnimationController : public CObject {
  DECLARE_DYNAMIC(CAnimationController)
public:
  CAnimationController();
  virtual ~CAnimationController();

  BOOL IsValid() const { return m_bIsValid; }
  IUIAnimationManager* GetUIAnimationManager() { return m_pAnimationManager; }
  IUIAnimationTimer* GetUITimer() { return m_pAnimationTimer; }
  IUIAnimationTransitionLibrary* GetUITransitionLibrary() { return m_pTransitionLibrary; }
  IUIAnimationTransitionFactory* GetUITransitionFactory() { return m_pTransitionFactory; }

  void SetRelatedWnd(CWnd* pWnd) { m_pRelatedWnd = pWnd; }
  CWnd* GetRelatedWnd() const { return m_pRelatedWnd; }

  BOOL EnableAnimationManagerEvent(BOOL bEnable = TRUE);
  BOOL EnableAnimationTimerEventHandler(BOOL bEnable = TRUE,
                                        UI_ANIMATION_IDLE_BEHAVIOR idleBehavior = UI_ANIMATION_IDLE_BEHAVIOR_DISABLE);
  BOOL EnablePriorityComparisonHandler(DWORD dwHandlerType);
  BOOL EnableStoryboardEventHandler(UINT32 nGroupID, BOOL bEnable = TRUE);

  CAnimationGroup* AddAnimationObject(CAnimationBaseObject* pObject);
  BOOL AddKeyframeToGroup(UINT32 nGroupID, CBaseKeyFrame* pKeyframe);
  CKeyFrame* CreateKeyframe(UINT32 nGroupID, CBaseTransition* pTransition);
  CKeyFrame* CreateKeyframe(UINT32 nGroupID, CBaseKeyFrame* pKeyframe, UI_ANIMATION_SECONDS offset = 0.0);
  BOOL AnimateGroup(UINT32 nGroupID, BOOL bScheduleNow = TRUE);
  void UpdateAnimationManager();
  BOOL IsAnimationInProgress();

  CAnimationGroup* FindAnimationGroup(UINT32 nGroupID);
  CAnimationGroup* FindAnimationGroup(IUIAnimationStoryboard* pStoryboard);
  BOOL FindAnimationObject(IUIAnimationVariable* pVariable, CAnimationBaseObject** ppObject,
                           CAnimationGroup** ppGroup);

  void CleanUpGroup(UINT32 nGroupID);
  void CleanUpGroup(CAnimationGroup* pGroup);
  void RemoveAllAnimationGroups();
  void RemoveAnimationGroup(UINT32 nGroupID);
  void RemoveAnimationObject(CAnimationBaseObject* pObject, BOOL bNoDelete = FALSE);
  void RemoveTransitions(UINT32 nGroupID);

  static UI_ANIMATION_KEYFRAME GetKeyframeStoryboardStart() { return UI_ANIMATION_KEYFRAME_STORYBOARD_START; }

  // The events.
  virtual void OnAnimationManagerStatusChanged(UI_ANIMATION_MANAGER_STATUS newStatus,
                                               UI_ANIMATION_MANAGER_STATUS previousStatus);
  virtual void OnAnimationValueChanged(CAnimationGroup* pGroup, CAnimationBaseObject* pObject,
                                       IUIAnimationVariable* variable, DOUBLE newValue, DOUBLE prevValue);
  virtual void OnAnimationIntegerValueChanged(CAnimationGroup* pGroup, CAnimationBaseObject* pObject,
                                              IUIAnimationVariable* variable, INT32 newValue, INT32 prevValue);
  virtual void OnStoryboardStatusChanged(CAnimationGroup* pGroup, UI_ANIMATION_STORYBOARD_STATUS newStatus,
                                         UI_ANIMATION_STORYBOARD_STATUS previousStatus);
  virtual void OnStoryboardUpdated(CAnimationGroup* pGroup);
  virtual BOOL OnHasPriorityCancel(CAnimationGroup* pGroupScheduled, CAnimationGroup* pGroupNew,
                                   UI_ANIMATION_PRIORITY_EFFECT priorityEffect);
  virtual BOOL OnHasPriorityConclude(CAnimationGroup* pGroupScheduled, CAnimationGroup* pGroupNew,
                                     UI_ANIMATION_PRIORITY_EFFECT priorityEffect);
  virtual BOOL OnHasPriorityTrim(CAnimationGroup* pGroupScheduled, CAnimationGroup* pGroupNew,
                                 UI_ANIMATION_PRIORITY_EFFECT priorityEffect);
  virtual BOOL OnHasPriorityCompress(CAnimationGroup* pGroupScheduled, CAnimationGroup* pGroupNew,
                                     UI_ANIMATION_PRIORITY_EFFECT priorityEffect);
  virtual void OnAnimationTimerPreUpdate();
  virtual void OnAnimationTimerPostUpdate();
  virtual void OnAnimationTimerRenderingTooSlow(UINT32 fps);
  virtual void OnBeforeAnimationStart(CAnimationGroup* pGroup);
  virtual void OnAfterSchedule(CAnimationGroup* pGroup);

  // TRUE where the library's own animation manager is in use.
  BOOL _IsBuiltIn() const { return m_bBuiltIn; }

protected:
  BOOL m_bIsValid;
  BOOL m_bBuiltIn;
  CWnd* m_pRelatedWnd;
  CList<CAnimationGroup*, CAnimationGroup*> m_lstAnimationGroups;
  IUIAnimationManager* m_pAnimationManager;
  IUIAnimationTimer* m_pAnimationTimer;
  IUIAnimationTransitionLibrary* m_pTransitionLibrary;
  IUIAnimationTransitionFactory* m_pTransitionFactory;
  IUIAnimationManagerEventHandler* m_pManagerEventHandler;
  IUIAnimationTimerEventHandler* m_pTimerEventHandler;
};

#endif  // __AFXANIMATIONCONTROLLER_H__
