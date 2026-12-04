// animtest.cpp - the animation classes: CAnimationController with
// CAnimationValue, CAnimationPoint, CAnimationColor and CAnimationRect;
// each transition of the library at times given to the manager; keyframes
// and a transition between them; a custom transition; the events of the
// manager, the storyboards and the variables; a storyboard repeating
// between keyframes; a newer animation taking a variable over; and an
// animation driven by the timer, painting its window.
#include <afxwin.h>
#include <afxanimationcontroller.h>
#include <math.h>
#include "testutil.h"

static BOOL Near(double a, double b, double eps = 0.01) { return fabs(a - b) <= eps; }

// The value at time t of the manager's clock.
static double At(CAnimationController& ctl, CAnimationValue& value, double t) {
  ctl.GetUIAnimationManager()->Update(t, NULL);
  DOUBLE d = 0;
  value.GetValue(d);
  return d;
}

// Animates the value from its current one with the transition, scheduled
// at time t0 of the manager's clock.
static void Start(CAnimationController& ctl, CAnimationValue& value, CBaseTransition* pTransition, double t0) {
  value.AddTransition(pTransition);
  CHECK(ctl.AnimateGroup(value.GetGroupID(), FALSE));
  CAnimationGroup* pGroup = ctl.FindAnimationGroup(value.GetGroupID());
  CHECK(pGroup != NULL && pGroup->Schedule(ctl.GetUITimer(), t0));
}

class CEventController : public CAnimationController {
public:
  int m_nBusy = 0, m_nIdle = 0, m_nValue = 0, m_nInteger = 0, m_nPlaying = 0, m_nFinished = 0, m_nUpdated = 0;
  int m_nBefore = 0, m_nAfter = 0, m_nPost = 0, m_nPre = 0;
  CAnimationBaseObject* m_pLastObject = NULL;
  CAnimationGroup* m_pLastGroup = NULL;
  INT32 m_nLastInt = -1;
  virtual void OnAnimationManagerStatusChanged(UI_ANIMATION_MANAGER_STATUS newStatus, UI_ANIMATION_MANAGER_STATUS) {
    if (newStatus == UI_ANIMATION_MANAGER_BUSY)
      m_nBusy++;
    else
      m_nIdle++;
  }
  virtual void OnAnimationValueChanged(CAnimationGroup* pGroup, CAnimationBaseObject* pObject, IUIAnimationVariable*,
                                       DOUBLE, DOUBLE) {
    m_nValue++;
    m_pLastObject = pObject;
    m_pLastGroup = pGroup;
  }
  virtual void OnAnimationIntegerValueChanged(CAnimationGroup*, CAnimationBaseObject*, IUIAnimationVariable*,
                                              INT32 newValue, INT32) {
    m_nInteger++;
    m_nLastInt = newValue;
  }
  virtual void OnStoryboardStatusChanged(CAnimationGroup* pGroup, UI_ANIMATION_STORYBOARD_STATUS newStatus,
                                         UI_ANIMATION_STORYBOARD_STATUS) {
    if (pGroup == NULL) return;
    if (newStatus == UI_ANIMATION_STORYBOARD_PLAYING) m_nPlaying++;
    if (newStatus == UI_ANIMATION_STORYBOARD_FINISHED) m_nFinished++;
  }
  virtual void OnStoryboardUpdated(CAnimationGroup*) { m_nUpdated++; }
  virtual void OnBeforeAnimationStart(CAnimationGroup*) { m_nBefore++; }
  virtual void OnAfterSchedule(CAnimationGroup*) { m_nAfter++; }
  virtual void OnAnimationTimerPreUpdate() { m_nPre++; }
  virtual void OnAnimationTimerPostUpdate() {
    m_nPost++;
    CAnimationController::OnAnimationTimerPostUpdate();
  }
};

static void TestLinear() {
  TestLog("linear...");
  CAnimationController ctl;
  CHECK(ctl.IsValid());
  TestLog("%s Windows Animation", ctl._IsBuiltIn() ? "the library's own" : "Windows'");
  CAnimationValue value(0.0, 1);
  CHECK((DOUBLE)value == 0.0);
  CAnimationGroup* pGroup = ctl.AddAnimationObject(&value);
  CHECK(pGroup != NULL && pGroup->GetGroupID() == 1);
  CHECK(ctl.FindAnimationGroup(1) == pGroup);
  CHECK(ctl.AddAnimationObject(&value) == pGroup);  // once only
  CHECK(pGroup->m_lstAnimationObjects.GetCount() == 1);
  CHECK(value.GetVariable().GetVariable() != NULL);

  Start(ctl, value, new CLinearTransition(1.0, 10.0), 100.0);
  CHECK(value.GetVariable().m_lstTransitions.IsEmpty());  // cleared once scheduled
  CHECK(ctl.IsAnimationInProgress());
  CHECK(Near(At(ctl, value, 100.0), 0.0));
  CHECK(Near(At(ctl, value, 100.5), 5.0));
  INT32 n = 0;
  value.GetValue(n);
  CHECK(n == 5);
  CHECK(Near(At(ctl, value, 101.0), 10.0));
  CHECK(!ctl.IsAnimationInProgress());
  CHECK((INT32)value == 10);

  // From where it is now.
  Start(ctl, value, new CLinearTransition(2.0, 0.0), 200.0);
  CHECK(Near(At(ctl, value, 201.0), 5.0));
  CHECK(Near(At(ctl, value, 205.0), 0.0));

  // The object found from its variable.
  CAnimationBaseObject* pObject = NULL;
  CAnimationGroup* pFound = NULL;
  CHECK(ctl.FindAnimationObject(value.GetVariable().GetVariable(), &pObject, &pFound));
  CHECK(pObject == &value && pFound == pGroup);

  // Taken out of the controller.
  ctl.RemoveAnimationObject(&value);
  CHECK(pGroup->m_lstAnimationObjects.IsEmpty());
  CHECK(!ctl.FindAnimationObject(value.GetVariable().GetVariable(), &pObject, &pFound));
}

// Each transition of the library, from 0.
static void TestTransitions() {
  TestLog("transitions...");
  CAnimationController ctl;
  CAnimationValue v(0.0, 2);
  ctl.AddAnimationObject(&v);
  double t = 0;

  // Accelerates, then decelerates: half way at half time.
  Start(ctl, v, new CAccelerateDecelerateTransition(2.0, 100.0, 0.5, 0.5), t);
  double q = At(ctl, v, t + 0.5);
  CHECK(Near(At(ctl, v, t + 1.0), 50.0));
  CHECK(q < 25.0);  // slow at first
  CHECK(Near(At(ctl, v, t + 2.0), 100.0));
  t += 10;

  // Instantaneous, then discrete after a delay.
  Start(ctl, v, new CInstantaneousTransition(7.0), t);
  CHECK(Near(At(ctl, v, t), 7.0));
  t += 10;
  Start(ctl, v, new CDiscreteTransition(1.0, 20.0, 1.0), t);
  CHECK(Near(At(ctl, v, t + 0.5), 7.0));
  CHECK(Near(At(ctl, v, t + 1.5), 20.0));
  CHECK(ctl.IsAnimationInProgress());  // held
  CHECK(Near(At(ctl, v, t + 2.0), 20.0));
  CHECK(!ctl.IsAnimationInProgress());
  t += 10;

  // Constant: holds the value for its duration.
  Start(ctl, v, new CConstantTransition(1.0), t);
  CHECK(Near(At(ctl, v, t + 0.5), 20.0));
  CHECK(ctl.IsAnimationInProgress());
  At(ctl, v, t + 1.0);
  CHECK(!ctl.IsAnimationInProgress());
  t += 10;

  // From a speed: 10 a second over 30 takes 3 seconds.
  Start(ctl, v, new CLinearTransitionFromSpeed(10.0, 50.0), t);
  CHECK(Near(At(ctl, v, t + 1.0), 30.0));
  CHECK(Near(At(ctl, v, t + 2.9), 49.0));
  CHECK(Near(At(ctl, v, t + 3.0), 50.0));
  CHECK(!ctl.IsAnimationInProgress());
  t += 10;

  // Cubic: ends at the value, from the far side when the final velocity
  // says so.
  Start(ctl, v, new CCubicTransition(1.0, 0.0, 0.0), t);
  double c = At(ctl, v, t + 0.5);
  CHECK(Near(c, 25.0));
  CHECK(Near(At(ctl, v, t + 1.0), 0.0));
  t += 10;

  // Sinusoidal in a range: stays in it.
  Start(ctl, v, new CSinusoidalTransitionFromRange(2.0, -10.0, 10.0, 1.0, UI_ANIMATION_SLOPE_INCREASING), t);
  BOOL bInRange = TRUE, bHigh = FALSE, bLow = FALSE;
  for (int i = 0; i <= 20; i++) {
    double d = At(ctl, v, t + i * 0.1);
    if (d < -10.01 || d > 10.01) bInRange = FALSE;
    if (d > 9) bHigh = TRUE;
    if (d < -9) bLow = TRUE;
  }
  CHECK(bInRange && bHigh && bLow);
  t += 10;

  // Smooth stop: at the value within the time.
  Start(ctl, v, new CSmoothStopTransition(1.0, 40.0), t);
  double s = At(ctl, v, t + 0.5);
  CHECK(s > 0.0 && s < 40.0);
  CHECK(Near(At(ctl, v, t + 1.0), 40.0));
  t += 10;

  // Parabolic: decelerating at 20 a second a second to 50 at rest takes 1 second from 40.
  Start(ctl, v, new CParabolicTransitionFromAcceleration(50.0, 0.0, -20.0), t);
  CHECK(Near(At(ctl, v, t + 0.5), 47.5));
  CHECK(Near(At(ctl, v, t + 1.0), 50.0));
  CHECK(!ctl.IsAnimationInProgress());
  t += 10;

  // Linear, then a reversal: back where the reversal started.
  v.AddTransition(new CLinearTransition(1.0, 60.0));
  v.AddTransition(new CReversalTransition(1.0));
  CHECK(ctl.AnimateGroup(2, FALSE));
  CHECK(ctl.FindAnimationGroup(2)->Schedule(ctl.GetUITimer(), t));
  CHECK(Near(At(ctl, v, t + 1.0), 60.0));
  double r = At(ctl, v, t + 1.5);
  CHECK(r > 60.0);  // still going up, slowing
  CHECK(Near(At(ctl, v, t + 2.0), 60.0));
  t += 10;

  // A sinusoid from the velocity a linear transition leaves it with.
  v.AddTransition(new CLinearTransition(1.0, 70.0));  // 10 a second
  v.AddTransition(new CSinusoidalTransitionFromVelocity(2.0, 2.0));
  CHECK(ctl.AnimateGroup(2, FALSE));
  CHECK(ctl.FindAnimationGroup(2)->Schedule(ctl.GetUITimer(), t));
  CHECK(Near(At(ctl, v, t + 1.5), 70.0 + 10.0 * 2.0 / (2 * 3.14159265) , 0.05));
  CHECK(Near(At(ctl, v, t + 3.0), 70.0, 0.05));
}

// A keyframe after one transition starts another: the point goes right,
// then down.
static void TestKeyframes() {
  TestLog("keyframes...");
  CAnimationController ctl;
  CAnimationPoint pt(CPoint(0, 0), 3);
  ctl.AddAnimationObject(&pt);
  CHECK((CPoint)pt == CPoint(0, 0));
  CLinearTransition* pX = new CLinearTransition(1.0, 100.0);
  CLinearTransition* pY = new CLinearTransition(1.0, 50.0);
  CKeyFrame* pKey = ctl.CreateKeyframe(3, pX);
  CHECK(pKey != NULL);
  pY->SetKeyframes(pKey);
  pt.AddTransition(pX, pY);
  CHECK(ctl.AnimateGroup(3, FALSE));
  CHECK(ctl.FindAnimationGroup(3)->Schedule(ctl.GetUITimer(), 0.0));
  ctl.GetUIAnimationManager()->Update(0.5, NULL);
  CHECK((CPoint)pt == CPoint(50, 0));
  ctl.GetUIAnimationManager()->Update(1.5, NULL);
  CHECK((CPoint)pt == CPoint(100, 25));
  ctl.GetUIAnimationManager()->Update(2.0, NULL);
  CHECK((CPoint)pt == CPoint(100, 50));

  // A keyframe at an offset, and a transition between two keyframes:
  // the left edge moves from 0.5 to 1.5 seconds, wherever its duration.
  CAnimationRect rect(CRect(0, 0, 10, 10), 4);
  rect.m_bFixedSize = TRUE;
  ctl.AddAnimationObject(&rect);
  CKeyFrame* pStart = ctl.CreateKeyframe(4, new CBaseKeyFrame, 0.5);
  CKeyFrame* pEnd = ctl.CreateKeyframe(4, pStart, 1.0);
  CHECK(pStart != NULL && pEnd != NULL);
  // The base keyframe above is the group's to delete with the others.
  ctl.AddKeyframeToGroup(4, pStart->GetExistingKeyframe());
  CLinearTransition* pLeft = new CLinearTransition(5.0, 40.0);
  pLeft->SetKeyframes(pStart, pEnd);
  rect.AddTransition(pLeft, NULL, NULL, NULL);
  CHECK(ctl.AnimateGroup(4, FALSE));
  CHECK(ctl.FindAnimationGroup(4)->Schedule(ctl.GetUITimer(), 10.0));
  ctl.GetUIAnimationManager()->Update(10.25, NULL);
  CHECK((CRect)rect == CRect(0, 0, 10, 10));
  ctl.GetUIAnimationManager()->Update(11.0, NULL);
  CHECK((CRect)rect == CRect(20, 0, 30, 10));
  ctl.GetUIAnimationManager()->Update(11.5, NULL);
  CHECK((CRect)rect == CRect(40, 0, 50, 10));
  CHECK(!ctl.IsAnimationInProgress());

  // The color: each component on its own.
  CAnimationColor color(RGB(0, 0, 0), 5);
  ctl.AddAnimationObject(&color);
  color.AddTransition(new CLinearTransition(1.0, 255.0), new CLinearTransition(1.0, 100.0), NULL);
  CHECK(ctl.AnimateGroup(5, FALSE));
  CHECK(ctl.FindAnimationGroup(5)->Schedule(ctl.GetUITimer(), 20.0));
  ctl.GetUIAnimationManager()->Update(21.0, NULL);
  CHECK((COLORREF)color == RGB(255, 100, 0));
}

// A custom interpolator: the square of the time.
class CSquare : public CCustomInterpolator {
public:
  CSquare() : CCustomInterpolator(2.0, 0.0) {}
  virtual BOOL InterpolateValue(UI_ANIMATION_SECONDS offset, DOUBLE* value) {
    *value = m_initialValue + offset * offset;
    return TRUE;
  }
  virtual BOOL InterpolateVelocity(UI_ANIMATION_SECONDS offset, DOUBLE* velocity) {
    *velocity = 2 * offset;
    return TRUE;
  }
};

static void TestCustom() {
  TestLog("custom transition...");
  CAnimationController ctl;
  CAnimationValue v(1.0, 6);
  ctl.AddAnimationObject(&v);
  CSquare square;
  Start(ctl, v, new CCustomTransition(&square), 0.0);
  CHECK(Near(At(ctl, v, 1.0), 2.0));
  CHECK(Near(At(ctl, v, 2.0), 5.0));
  CHECK(!ctl.IsAnimationInProgress());
}

static void TestEvents() {
  TestLog("events...");
  CEventController ctl;
  CHECK(ctl.EnableAnimationManagerEvent());
  CAnimationValue v(0.0, 7);
  ctl.AddAnimationObject(&v);
  v.EnableValueChangedEvent(&ctl, TRUE);
  v.EnableIntegerValueChangedEvent(&ctl, TRUE);
  CHECK(ctl.EnableStoryboardEventHandler(7));
  CHECK(!ctl.EnableStoryboardEventHandler(99));
  Start(ctl, v, new CLinearTransition(1.0, 4.0), 0.0);
  CHECK(ctl.m_nBefore == 1 && ctl.m_nAfter == 1);
  CHECK(ctl.m_nBusy == 1);
  for (int i = 0; i <= 10; i++) ctl.GetUIAnimationManager()->Update(i * 0.1, NULL);
  CHECK(ctl.m_nPlaying == 1 && ctl.m_nFinished == 1);
  CHECK(ctl.m_nUpdated >= 10);
  CHECK(ctl.m_nValue >= 10);
  CHECK(ctl.m_pLastObject == &v && ctl.m_pLastGroup == ctl.FindAnimationGroup(7));
  CHECK(ctl.m_nInteger == 4 && ctl.m_nLastInt == 4);
  CHECK(ctl.m_nIdle == 1);
  v.EnableValueChangedEvent(&ctl, FALSE);
  int nValue = ctl.m_nValue;
  Start(ctl, v, new CLinearTransition(1.0, 0.0), 10.0);
  ctl.GetUIAnimationManager()->Update(10.5, NULL);
  CHECK(ctl.m_nValue == nValue);
  ctl.GetUIAnimationManager()->FinishAllStoryboards(0);
  CHECK(Near((DOUBLE)v, 0.0));
  CHECK(!ctl.IsAnimationInProgress());
}

// Windows Animation underneath: a storyboard repeating between two
// keyframes, concluded; a newer storyboard taking a variable over.
static void TestStoryboards() {
  TestLog("storyboards...");
  CAnimationController ctl;
  IUIAnimationManager* pManager = ctl.GetUIAnimationManager();
  IUIAnimationTransitionLibrary* pLibrary = ctl.GetUITransitionLibrary();
  IUIAnimationVariable* pVar = NULL;
  CHECK(SUCCEEDED(pManager->CreateAnimationVariable(0.0, &pVar)));
  IUIAnimationStoryboard* pStoryboard = NULL;
  pManager->CreateStoryboard(&pStoryboard);
  IUIAnimationTransition *pUp = NULL, *pDown = NULL;
  pLibrary->CreateLinearTransition(1.0, 10.0, &pUp);
  pLibrary->CreateLinearTransition(1.0, 0.0, &pDown);
  pStoryboard->AddTransition(pVar, pUp);
  pStoryboard->AddTransition(pVar, pDown);
  UI_ANIMATION_KEYFRAME key = NULL;
  CHECK(SUCCEEDED(pStoryboard->AddKeyframeAfterTransition(pDown, &key)));
  CHECK(SUCCEEDED(pStoryboard->RepeatBetweenKeyframes(UI_ANIMATION_KEYFRAME_STORYBOARD_START, key,
                                                      UI_ANIMATION_REPEAT_INDEFINITELY)));
  UI_ANIMATION_SCHEDULING_RESULT result;
  CHECK(SUCCEEDED(pStoryboard->Schedule(0.0, &result)) && result == UI_ANIMATION_SCHEDULING_SUCCEEDED);
  double d = 0;
  pManager->Update(0.5, NULL);
  pVar->GetValue(&d);
  CHECK(Near(d, 5.0));
  pManager->Update(4.5, NULL);  // third time round, going up
  pVar->GetValue(&d);
  CHECK(Near(d, 5.0));
  pManager->Update(5.5, NULL);
  pVar->GetValue(&d);
  CHECK(Near(d, 5.0));
  UI_ANIMATION_STORYBOARD_STATUS status;
  pStoryboard->GetStatus(&status);
  CHECK(status == UI_ANIMATION_STORYBOARD_PLAYING);
  // Concluded: it ends at the end of this time round.
  pStoryboard->Conclude();
  pManager->Update(5.9, NULL);
  pStoryboard->GetStatus(&status);
  CHECK(status == UI_ANIMATION_STORYBOARD_PLAYING);
  pManager->Update(6.1, NULL);
  pStoryboard->GetStatus(&status);
  CHECK(status == UI_ANIMATION_STORYBOARD_FINISHED);
  pVar->GetValue(&d);
  CHECK(Near(d, 0.0));
  pStoryboard->Release();
  pUp->Release();
  pDown->Release();

  // A second storyboard on the variable while the first plays: it takes
  // the variable from where it is.
  pLibrary->CreateLinearTransition(2.0, 20.0, &pUp);
  pManager->ScheduleTransition(pVar, pUp, 10.0);
  pManager->Update(11.0, NULL);
  pVar->GetValue(&d);
  CHECK(Near(d, 10.0));
  IUIAnimationStoryboard* pFirst = NULL;
  pVar->GetCurrentStoryboard(&pFirst);
  CHECK(pFirst != NULL);
  pLibrary->CreateLinearTransition(1.0, 0.0, &pDown);
  pManager->ScheduleTransition(pVar, pDown, 11.0);
  pManager->Update(11.5, NULL);
  pVar->GetValue(&d);
  CHECK(Near(d, 5.0));
  IUIAnimationStoryboard* pNow = NULL;
  pVar->GetCurrentStoryboard(&pNow);
  CHECK(pNow != NULL && pNow != pFirst);
  pManager->Update(12.0, NULL);
  pVar->GetValue(&d);
  CHECK(Near(d, 0.0));
  pManager->Update(13.0, NULL);
  UI_ANIMATION_MANAGER_STATUS ms;
  pManager->GetStatus(&ms);
  CHECK(ms == UI_ANIMATION_MANAGER_IDLE);
  pVar->GetValue(&d);
  CHECK(Near(d, 0.0));
  if (pNow != NULL) pNow->Release();
  if (pFirst != NULL) pFirst->Release();
  pUp->Release();
  pDown->Release();

  // Bounds and rounding.
  pVar->SetUpperBound(3.0);
  pVar->SetRoundingMode(UI_ANIMATION_ROUNDING_FLOOR);
  pLibrary->CreateLinearTransition(1.0, 10.0, &pUp);
  pManager->ScheduleTransition(pVar, pUp, 20.0);
  pManager->Update(20.25, NULL);
  int n = 0;
  pVar->GetIntegerValue(&n);
  CHECK(n == 2);  // 2.5 down
  pManager->Update(21.0, NULL);
  pVar->GetValue(&d);
  CHECK(Near(d, 3.0));
  pUp->Release();
  pVar->Release();
}

// Driven by the timer: the window paints each frame until the value is there.
class CAnimWnd : public CWnd {
public:
  CAnimationValue* m_pValue = NULL;
  int m_nPaint = 0;
  double m_dLast = 0;
  afx_msg void OnPaint() {
    CPaintDC dc(this);
    m_nPaint++;
    if (m_pValue != NULL) {
      DOUBLE d = 0;
      m_pValue->GetValue(d);
      m_dLast = d;
      CRect rc;
      GetClientRect(rc);
      dc.FillSolidRect(rc, RGB(255, 255, 255));
      dc.FillSolidRect(CRect((int)d, 10, (int)d + 20, 30), RGB(0, 0, 255));
    }
  }
  DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CAnimWnd, CWnd)
ON_WM_PAINT()
END_MESSAGE_MAP()

static void TestTimer() {
  TestLog("timer...");
  CEventController ctl;
  CAnimWnd wnd;
  CHECK(wnd.CreateEx(0, AfxRegisterWndClass(0), _T("animtest"), WS_OVERLAPPEDWINDOW | WS_VISIBLE, CRect(0, 0, 300, 100),
                     NULL, 0));
  CAnimationValue v(0.0, 8);
  wnd.m_pValue = &v;
  ctl.SetRelatedWnd(&wnd);
  CHECK(ctl.EnableAnimationTimerEventHandler());
  ctl.AddAnimationObject(&v);
  v.AddTransition(new CLinearTransition(0.3, 200.0));
  CHECK(ctl.AnimateGroup(8));
  CHECK(ctl.IsAnimationInProgress());
  CHECK(ctl.GetUITimer()->IsEnabled() == S_OK);
  DWORD dwStart = ::GetTickCount();
  while (ctl.IsAnimationInProgress() && ::GetTickCount() - dwStart < 5000) {
    MSG msg;
    while (::PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
      ::TranslateMessage(&msg);
      ::DispatchMessage(&msg);
    }
    ::Sleep(5);
  }
  CHECK(!ctl.IsAnimationInProgress());
  CHECK(Near((DOUBLE)v, 200.0));
  CHECK(ctl.m_nPre > 1 && ctl.m_nPost > 1);
  CHECK(wnd.m_nPaint > 1);
  CHECK(Near(wnd.m_dLast, 200.0));
  CHECK(ctl.GetUITimer()->IsEnabled() == S_FALSE);  // off once idle
  TestSaveWindowBitmap(wnd.m_hWnd, _T("animtest.bmp"));
  ctl.SetRelatedWnd(NULL);
  wnd.DestroyWindow();
}

class CTestApp : public CWinApp {
public:
  virtual BOOL InitInstance() {
    TestOpenLog(_T("animtest.log"));
    ::CoInitialize(NULL);
    TestLinear();
    TestTransitions();
    TestKeyframes();
    TestCustom();
    TestEvents();
    TestStoryboards();
    TestTimer();
    ::CoUninitialize();
    return FALSE;
  }
  virtual int ExitInstance() {
    CWinApp::ExitInstance();
    return TestFinish();
  }
};

CTestApp theApp;
