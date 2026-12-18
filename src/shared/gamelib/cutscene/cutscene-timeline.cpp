// shared/src/gamelib/cutscene/cutscene-timeline.cpp (TU 753, 0x75c650..0x75cd31, 10 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// CutsceneTimeline (vt_14db058, address point +0x10): a timeline widget (base class in
// TU ~1300, constructor 0xbb6870, draw 0xbb6e00) bound to the process playing the active
// cutscene.  Each accessor resolves the process handle (+0x28 record, +0x30 id) with the
// usual access hooks, asks the cutscene controller for the playback state
// (sub_0755d30(process)->+0x128) and reads frame / time / frame rate from it.
//
// Names with image evidence: CutsceneTimeline (assert function name), g_pCutsceneTimeline
// (assert text '!g_pCutsceneTimeline').
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"    // Process, Unk_ProcessHandleRec, Unk_ProcessFromHandle

#define CUTSCENE_TIMELINE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/cutscene/cutscene-timeline.cpp"

// Playback state of a cutscene (pointer at controller +0x128). [V]
struct Unk_CutscenePlayback
{
    uint32_t m_frame;       // +0x00
    uint32_t pad_04;
    float    m_frameRate;   // +0x08 frames per second [I]
    uint32_t pad_0c;
    float    m_time;        // +0x10 seconds [I]
};
struct Unk_CutsceneController
{
    uint8_t               pad_000[0x128];
    Unk_CutscenePlayback* m_pPlayback;   // +0x128
};
Unk_CutsceneController* sub_0755d30(Process* pProcess);         // nd-cutscene-controller.cpp
void sub_07552b0(Unk_CutscenePlayback* pPlayback, float frame);   // cutscene-util.cpp: seek [I]

// Screen rectangle returned by the widget's slot 0. [V offsets +0x10/+0x14]
struct Unk_WidgetRect
{
    uint8_t pad_00[0x10];
    int32_t m_left;     // +0x10
    int32_t m_right;    // +0x14
};
void sub_0aefa80(const Unk_WidgetRect* pRect, void* pCtx, uint32_t color,
                 float x0, float y0, float x1, float y1);           // filled rectangle [I]
extern const int32_t g_118788c;   // 4    bar top [I]
extern const int32_t g_1187858;   // 0x18 bar bottom [I]

extern uint8_t g_1520560;         // timeline enabled [I]

// Base widget (other TU). [V slots used here]
class Unk_TimelineWidget
{
public:
    Unk_TimelineWidget();                                  // 0xbb6870
    virtual Unk_WidgetRect GetRect() const;                // slot 0 (sret)
    virtual void  vf_08();
    virtual bool  vf_10();
    virtual void  vf_18(); virtual void vf_20(); virtual void vf_28(); virtual void vf_30();
    virtual void  vf_38();
    virtual void  vf_40();
    virtual void  Draw(void* pCtx);                        // slot 9 (base 0xbb6e00)
    virtual void  vf_50(); virtual void vf_58();
    virtual float GetTime();                               // slot 12
    virtual float GetTimeFraction();                       // slot 13 INFERRED
    virtual void  SetTime(float t);                        // slot 14

    uint8_t pad_08[0x14];
    float   m_rangeStart;   // +0x1c
    float   m_rangeEnd;     // +0x20
    uint8_t pad_24[4];
};

class CutsceneTimeline : public Unk_TimelineWidget
{
public:
    CutsceneTimeline();
    void  SetProcess(Process* pProcess);
    Unk_CutscenePlayback* GetPlayback();
    virtual bool  vf_10();
    virtual void  vf_38();
    virtual void  Draw(void* pCtx);
    virtual float GetTime();
    virtual float GetTimeFraction();
    virtual void  SetTime(float t);
    void  SetFrame(float frame);

    Unk_ProcessHandleRec* m_pProcessRec;   // +0x28
    uint32_t              m_processId;     // +0x30
};

extern CutsceneTimeline* g_163abf0;   // g_pCutsceneTimeline

static inline Unk_CutsceneController* Unk_Controller(CutsceneTimeline* self)
{
    Process* p = Unk_ProcessFromHandle(self->m_pProcessRec, self->m_processId);
    return p ? sub_0755d30(p) : NULL;
}

// @func 0x0075c650
// Name: CutsceneTimeline [string-evidence: assert function name, expression
// '!g_pCutsceneTimeline', message 'More than one CutsceneTimeline allocated! ...'].
CutsceneTimeline::CutsceneTimeline()
{
    m_pProcessRec = NULL;
    m_processId = 0;
    RECON_ASSERTF(!g_163abf0, "!g_pCutsceneTimeline", CUTSCENE_TIMELINE_FILE, "CutsceneTimeline", 0x12,
                  "More than one CutsceneTimeline allocated! The previous one will be lost forever!");
    g_163abf0 = this;
}

// @func 0x0075c700
// Binds the timeline to a process (caller BeginPlayingActiveCutscene).
void CutsceneTimeline::SetProcess(Process* pProcess)
{
    Unk_ProcessHandleRec* pRec = NULL;
    uint32_t id = 0;
    if (pProcess) {
        pRec = pProcess->m_pHandle;
        id = pProcess->field_8c;
    }
    m_pProcessRec = pRec;
    m_processId = id;
}

// @func 0x0075c720
Unk_CutscenePlayback* CutsceneTimeline::GetPlayback()
{
    // The {record, id} pair at +0x28 is a process handle: the id is loaded after the record test.
    Process* p = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&m_pProcessRec);
    if (!p)
        return NULL;
    Unk_CutsceneController* pCtrl = sub_0755d30(p);
    return pCtrl ? pCtrl->m_pPlayback : NULL;
}

// @func 0x0075c7c0
// Slot 12: current frame / frame rate (seconds), 0 without playback.
float CutsceneTimeline::GetTime()
{
    Unk_CutsceneController* pCtrl = Unk_Controller(this);
    if (!pCtrl)
        return 0.0f;
    Unk_CutscenePlayback* pPlayback = pCtrl->m_pPlayback;
    if (!pPlayback)
        return 0.0f;
    return (float)pPlayback->m_frame / pPlayback->m_frameRate;
}

// @func 0x0075c880
// Slot 13: time / frame rate.  INFERRED role.
float CutsceneTimeline::GetTimeFraction()
{
    Unk_CutsceneController* pCtrl = Unk_Controller(this);
    if (!pCtrl)
        return 0.0f;
    Unk_CutscenePlayback* pPlayback = pCtrl->m_pPlayback;
    if (!pPlayback)
        return 0.0f;
    return pPlayback->m_time / pPlayback->m_frameRate;
}

// @func 0x0075c930
// Slot 14: seek to a time (seconds).
void CutsceneTimeline::SetTime(float t)
{
    Unk_CutsceneController* pCtrl = Unk_Controller(this);
    if (!pCtrl)
        return;
    Unk_CutscenePlayback* pPlayback = pCtrl->m_pPlayback;
    if (!pPlayback)
        return;
    SetFrame(t * pPlayback->m_frameRate);
}

// @func 0x0075ca00
void CutsceneTimeline::SetFrame(float frame)
{
    Unk_CutsceneController* pCtrl = Unk_Controller(this);
    if (!pCtrl)
        return;
    Unk_CutscenePlayback* pPlayback = pCtrl->m_pPlayback;
    if (!pPlayback)
        return;
    sub_07552b0(pPlayback, frame);
}

// @func 0x0075cab0
// Slot 2: visible while enabled and a cutscene controller exists.  INFERRED role.
bool CutsceneTimeline::vf_10()
{
    if (g_1520560) {
        // The {record, id} pair at +0x28 is a process handle: the id is loaded after the record test.
        Process* p = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&m_pProcessRec);
        if (p && sub_0755d30(p) != NULL)
            return true;
    }
    return false;
}

// @func 0x0075cb50
// Slot 9: draws the base widget, then markers for the range start / end and the range.
void CutsceneTimeline::Draw(void* pCtx)
{
    Unk_TimelineWidget::Draw(pCtx);
    Unk_WidgetRect rect = GetRect();
    int32_t left = rect.m_left;
    int32_t right = rect.m_right;
    float start = GetTime() * m_rangeStart;
    float range = GetTime() * m_rangeEnd - start;
    float now = GetTime();
    if (!(range > 0.0f))
        return;
    float s = (0.0f - start) / range;
    float e = (now - start) / range;
    // Q14: width after s/e, as in the image (the int-to-float conversion follows the divisions).
    float width = (float)(right - left);
    int32_t xs = (int32_t)(width * s);
    float we = width * e;
    if (s > 0.0f)
        sub_0aefa80(&rect, pCtx, 0xff0000ff, (float)xs + -1.0f, (float)g_118788c,
                    (float)xs + 1.0f, (float)g_1187858);
    int32_t xe = (int32_t)we;
    if (e < 1.0f)
        sub_0aefa80(&rect, pCtx, 0xff0000ff, (float)xe + -1.0f, (float)g_118788c,
                    (float)xe + 1.0f, (float)g_1187858);
    else if (!(s > 0.0f))
        return;
    int32_t top = g_118788c;
    int32_t bottom = g_1187858;
    float inset = (float)(top - bottom) * 0.25f;
    sub_0aefa80(&rect, pCtx, 0x800000ff, (float)xs, (float)top - inset, (float)xe, (float)bottom + inset);
}

// @func 0x0075cd30
// Slot 7 (also in two other vtables): empty.
void CutsceneTimeline::vf_38()
{
}
