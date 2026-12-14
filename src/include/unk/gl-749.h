// gamelib TU 749. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include "unk/level.h"
#include "unk/gl-nd-cutscene.h"

struct Unk_CutsceneCapture;
extern Unk_CutsceneCapture g_163a6e0;
void BeginCapturing(Unk_CutsceneCapture*, Unk_ProcessHandle);
void CaptureComplete(Unk_CutsceneCapture*, Unk_ProcessHandle);
void* sub_07dea90(Process*);
void* sub_0a5c8c0(const void*, U32);
float sub_07229d0(Unk_1622210*, U32);
const char* sub_0c86840(const I32*);

struct Unk_WidgetRect;
struct Unk_CutscenePlayback;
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
