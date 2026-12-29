// v0.9.0: CJ's poses for Freecam (CarlNXPose.h)

#include "CarlNXPose.h"

#if defined(__SWITCH__) || defined(CARLNX_FEATURE_COMMON)

#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/AnimBlendHierarchy.h"
#include "../Animation/AnimManager.h"
#include "../Animation/RpAnimBlend.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Renderer/Streaming.h"
#include "../Task/Task.h"
#include "../Task/TaskAnims.h"
#include "../Task/TaskTypes.h"

namespace {

struct Pose
{
    const char *name;
    const char *anim;
    const char *block;
    int32       flags;  // ABA_FLAG_ISPARTIAL where the game's own table has it for the animation
    bool        once;   // played once, then its last frame stays. The others repeat
    float       still;  // the part of it shown when it starts in a frozen world: a gesture's first frame is only standing
};

#define POSE_FULL    0
#define POSE_PARTIAL ABA_FLAG_ISPARTIAL

const Pose kPoses[] = {
    { "NORMAL",        "",                "",            POSE_FULL,    false, 0.0f  },
    // ped: always in memory
    { "RELAXED",       "idle_tired",      "ped",         POSE_PARTIAL, false, 0.5f  },
    { "HAIL A TAXI",   "idle_taxi",       "ped",         POSE_PARTIAL, false, 0.5f  },
    { "HANDS UP",      "handsup",         "ped",         POSE_PARTIAL, true,  1.0f  },
    { "MIDDLE FINGER", "FUCKU",           "ped",         POSE_PARTIAL, false, 0.5f  },
    { "ON THE PHONE",  "PHONE_talk",      "ped",         POSE_PARTIAL, false, 0.5f  },
    { "SEATED",        "SEAT_idle",       "ped",         POSE_PARTIAL, false, 0.5f  },
    { "CROUCH AIM",    "WEAPON_crouch",   "ped",         POSE_FULL,    false, 0.5f  },
    { "ARMED STANCE",  "gang_gunstand",   "ped",         POSE_FULL,    false, 0.5f  },
    { "CHECK WATCH",   "time",            "playidles",   POSE_PARTIAL, false, 0.5f  },
    { "LEAN",          "leanIDLE",        "gangs",       POSE_PARTIAL, false, 0.5f  },
    { "SMOKE",         "smkcig_prtl",     "gangs",       POSE_PARTIAL, false, 0.5f  },
    { "GANG SIGN 1",   "gsign1",          "ghands",      POSE_PARTIAL, false, 0.5f  },
    { "GANG SIGN 2",   "gsign2",          "ghands",      POSE_PARTIAL, false, 0.5f  },
    { "TAUNT",         "riot_challenge",  "riot",        POSE_PARTIAL, false, 0.5f  },
    { "CELEBRATE",     "riot_chant",      "riot",        POSE_PARTIAL, false, 0.5f  },
    { "SIT ON GROUND", "ParkSit_M_Loop",  "beach",       POSE_PARTIAL, false, 0.5f  },
    { "LIE DOWN",      "Lay_Bac_Loop",    "beach",       POSE_PARTIAL, false, 0.5f  },
    { "SIT ON STEPS",  "Stepsit_loop",    "attractors",  POSE_PARTIAL, false, 0.5f  },
    { "SPRAY",         "spraycan_fire",   "graffiti",    POSE_FULL,    false, 0.5f  },
    // the scripts' animations: the engine has no table with their names, so they are only known once the file is in
    { "CROSS ARMS",    "Coplook_loop",    "cop_ambient", POSE_FULL,    false, 0.5f  },
    { "DANCE",         "dance_loop",      "dancing",     POSE_FULL,    false, 0.5f  },
    { "HOLD CAMERA",   "camstnd_idleloop", "camera",     POSE_FULL,    false, 0.5f  },
    { "POINT",         "point_loop",      "on_lookers",  POSE_FULL,    false, 0.5f  },
    { "WAVE",          "wave_loop",       "on_lookers",  POSE_FULL,    false, 0.5f  },
};
const int kPoseCount = (int)(sizeof(kPoses) / sizeof(kPoses[0]));

const unsigned int kLoadTimeoutMs  = 5000;
const int          kMaxStartFrames = 60;   // for the ped to take the task up
const int          kMaxAirFrames   = 15;   // off the ground: a kerb is no fall
const float        kBlendDelta     = 6.0f;
const float        kPi             = 3.14159265f;

bool s_missing[kPoseCount];

int   s_current  = CARLNX_POSE_NONE;  // on CJ now
int   s_wanted   = CARLNX_POSE_NONE;  // chosen last: differs from s_current while its file loads
int   s_stepDir  = 1;
bool  s_loading  = false;
unsigned int s_loadStartMs = 0;

CPlayerPed          *s_pPed   = NULL;  // whose pose it is
CTask               *s_pTask  = NULL;  // in his primary slot, which owns it. Only compared until it's known to be there
CAnimBlendHierarchy *s_pHier  = NULL;
int32 s_blockRef    = -1;  // the animation file this holds in memory
bool  s_hold        = false;
bool  s_seen        = false;  // the animation has started
bool  s_frozen      = false;
int   s_startFrames = 0;
int   s_airFrames   = 0;

RpClump *GetClump(CPlayerPed *pPed)
{
    return pPed ? (RpClump *)pPed->m_pRwObject : NULL;
}

bool IsOnFootAndStanding(CPlayerPed *pPed)
{
    return pPed && pPed->m_pRwObject && pPed->IsAlive() && !pPed->m_nPedFlags.bInVehicle &&
           pPed->GetIsStanding() && !pPed->m_nPhysicalFlags.bIsInWater;
}

bool IsTaskOurs(CPlayerPed *pPed)
{
    if (!s_pTask || !pPed || pPed != s_pPed)
        return false;
    CTask *pTask = pPed->GetPedIntelligence()->GetTaskPrimary();
    return pTask && pTask == s_pTask && pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_NAMED_ANIM;
}

CAnimBlendAssociation *GetPoseAnim(CPlayerPed *pPed)
{
    if (!s_pHier || !GetClump(pPed))
        return NULL;
    return RpAnimBlendClumpGetAssociation(GetClump(pPed), true, s_pHier);
}

const char *GetPoseError(CPlayerPed *pPed)
{
    if (!pPed || !pPed->m_pRwObject || !pPed->IsAlive())
        return "No player!";
    if (pPed->m_nPedFlags.bInVehicle)
        return "Poses: exit the vehicle first";
    if (!IsOnFootAndStanding(pPed))
        return "Poses: CJ must stand on the ground";
    if (IsTaskOurs(pPed))
        return NULL;

    CPedIntelligence *pIntelligence = pPed->GetPedIntelligence();
    CTask *pActive = pIntelligence->GetTaskActive();
    if (pIntelligence->GetTaskPrimary() || !pActive ||
        pActive->GetTaskType() != CTaskTypes::TASK_SIMPLE_PLAYER_ON_FOOT || pIntelligence->GetTaskSecondaryAttack() ||
        pIntelligence->GetTaskSecondaryDuck())
        return "Poses: CJ is busy, let him stand still";
    return NULL;
}

// With the world frozen no fade gets on: each one to its end now. The ones at 0 go at the ped's next update
void FinishFades(CPlayerPed *pPed)
{
    if (!GetClump(pPed))
        return;
    CAnimBlendAssociation *pAnim = RpAnimBlendClumpGetFirstAssociation(GetClump(pPed));
    for (; pAnim; pAnim = RpAnimBlendGetNextAssociation(pAnim))
    {
        if (pAnim->IsFlagSet(ABA_FLAG_FACIAL))
            continue;
        if (pAnim->GetBlendDelta() < 0.0f)
            pAnim->SetBlendAmount(0.0f);
        else if (pAnim->GetBlendDelta() > 0.0f)
        {
            pAnim->SetBlendAmount(1.0f);
            pAnim->SetBlendDelta(0.0f);
        }
    }
}

// the pose off CJ and its file let go. s_wanted stays
void EndCurrent(CPlayerPed *pPed)
{
    if (IsTaskOurs(pPed))
    {
        // IMMEDIATE fades the pose out and the idle in, and leaves the animation without a pointer to the task
        s_pTask->MakeAbortable(pPed, CTask::ABORT_PRIORITY_IMMEDIATE, NULL);
        pPed->GetPedIntelligence()->AddTaskPrimary(NULL, false);
        if (s_frozen)
            FinishFades(pPed);
    }
    if (s_blockRef >= 0)
        CAnimManager::RemoveAnimBlockRef(s_blockRef);

    s_current     = CARLNX_POSE_NONE;
    s_pPed        = NULL;
    s_pTask       = NULL;
    s_pHier       = NULL;
    s_blockRef    = -1;
    s_hold        = false;
    s_seen        = false;
    s_startFrames = 0;
    s_airFrames   = 0;
}

void StartPose(CPlayerPed *pPed, int pose, int32 blockIndex, CAnimBlendHierarchy *pHier)
{
    const Pose &p = kPoses[pose];
    CPedIntelligence *pIntelligence = pPed->GetPedIntelligence();

    // before the old pose's reference goes: they may share the file
    CAnimManager::AddAnimBlockRef(blockIndex);
    EndCurrent(pPed);

    CTask *pActive = pIntelligence->GetTaskActive();
    if (pActive)
        pActive->MakeAbortable(pPed, CTask::ABORT_PRIORITY_IMMEDIATE, NULL);
    pPed->SetMoveState(PEDMOVE_STILL);
    pPed->m_eMoveStateAnim = PEDMOVE_STILL;
    pPed->m_vecMoveSpeed.x = 0.0f;
    pPed->m_vecMoveSpeed.y = 0.0f;

    // as the scripts' TASK_PLAY_ANIM does it. No time limit; a hit or a fall may interrupt it
    const int32 flags = p.flags | (p.once ? 0 : ABA_FLAG_ISLOOPED);
    CTask *pTask = new CTaskSimpleRunNamedAnim(p.anim, p.block, flags, kBlendDelta, -1, false, false, false, false);
    pIntelligence->AddTaskPrimary(pTask, false);

    s_current     = pose;
    s_pPed        = pPed;
    s_pTask       = pTask;
    s_pHier       = pHier;
    s_blockRef    = blockIndex;
}

}  // namespace

int CarlNXPoseGetSelected()
{
    return s_wanted;
}

const char *CarlNXPoseGetName(int pose)
{
    return pose >= 0 && pose < kPoseCount ? kPoses[pose].name : "";
}

const char *CarlNXPoseGetAnimName(int pose)
{
    return pose >= 0 && pose < kPoseCount ? kPoses[pose].anim : "";
}

const char *CarlNXPoseGetBlockName(int pose)
{
    return pose >= 0 && pose < kPoseCount ? kPoses[pose].block : "";
}

bool CarlNXPoseIsHeld()
{
    return s_current != CARLNX_POSE_NONE && s_hold;
}

const char *CarlNXPoseStep(CPlayerPed *pPed, int dir)
{
    const char *err = GetPoseError(pPed);
    if (err)
        return err;

    s_stepDir = dir < 0 ? -1 : 1;
    int pose = s_wanted;
    do
        pose = (pose + s_stepDir + kPoseCount) % kPoseCount;
    while (pose != CARLNX_POSE_NONE && s_missing[pose]);

    s_wanted  = pose;
    s_loading = false;
    if (pose == CARLNX_POSE_NONE)
        EndCurrent(pPed);
    return NULL;
}

const char *CarlNXPoseToggleHold(CPlayerPed *pPed)
{
    CAnimBlendAssociation *pAnim = s_seen && IsTaskOurs(pPed) ? GetPoseAnim(pPed) : NULL;
    if (!pAnim)
        return "Choose a pose first";

    if (!s_hold && pAnim->IsFlagSet(ABA_FLAG_ISLOOPED) && pAnim->IsFlagSet(ABA_FLAG_ISPLAYING))
    {
        s_hold = true;
        pAnim->ClearFlag(ABA_FLAG_ISPLAYING);
        return NULL;
    }
    s_hold = false;
    pAnim->SetFlag(ABA_FLAG_ISLOOPED);
    pAnim->SetCurrentTime(pAnim->GetCurrentTime());  // one that stands at its end goes to its start
    pAnim->SetFlag(ABA_FLAG_ISPLAYING);
    return NULL;
}

const char *CarlNXPoseScrub(CPlayerPed *pPed, float part)
{
    CAnimBlendAssociation *pAnim = s_seen && IsTaskOurs(pPed) ? GetPoseAnim(pPed) : NULL;
    if (!pAnim)
        return "Choose a pose first";

    const float total = pAnim->GetTotalTime();
    if (total <= 0.0f)
        return NULL;
    float time = pAnim->GetCurrentTime() + part * total;
    while (time < 0.0f)
        time += total;
    while (time >= total)
        time -= total;
    s_hold = true;
    pAnim->ClearFlag(ABA_FLAG_ISPLAYING);
    pAnim->SetCurrentTime(time);
    return NULL;
}

const char *CarlNXPoseTurn(CPlayerPed *pPed, float radians)
{
    if (!pPed || !pPed->m_pRwObject || !pPed->IsAlive())
        return "No player!";
    if (pPed->m_nPedFlags.bInVehicle)
        return "Turn CJ: exit the vehicle first";

    float heading = pPed->m_fCurrentHeading + radians;
    if (heading > kPi)
        heading -= 2.0f * kPi;
    if (heading < -kPi)
        heading += 2.0f * kPi;
    pPed->m_fCurrentHeading = heading;
    pPed->m_fDesiredHeading = heading;
    pPed->SetHeading(heading);
    // a frozen world doesn't bring the model after the ped: do it here
    pPed->UpdateRwMatrix();
    pPed->UpdateRwFrame();
    return NULL;
}

int CarlNXPoseTick(CPlayerPed *pPed, bool frozen, unsigned int nowMs, int *pEventPose)
{
    s_frozen    = frozen;
    *pEventPose = s_wanted;

    // ---- the pose that is on ----
    if (s_current != CARLNX_POSE_NONE)
    {
        CAnimBlendAssociation *pAnim = IsTaskOurs(pPed) ? GetPoseAnim(pPed) : NULL;
        s_airFrames = IsOnFootAndStanding(pPed) ? 0 : s_airFrames + 1;

        bool lost = !IsTaskOurs(pPed) || s_airFrames > kMaxAirFrames;
        if (!pAnim)
            lost = lost || s_seen || ++s_startFrames > kMaxStartFrames;
        else if (s_seen && pAnim->GetBlendDelta() < 0.0f)
            lost = true;  // something else fades it out
        if (lost)
        {
            *pEventPose = s_current;
            EndCurrent(pPed);
            s_wanted  = CARLNX_POSE_NONE;
            s_loading = false;
            return CARLNX_POSE_EVENT_ENDED;
        }

        if (pAnim)
        {
            if (!s_seen)
            {
                s_seen = true;
                if (frozen)
                    pAnim->SetCurrentTime(kPoses[s_current].still * pAnim->GetTotalTime());
            }
            if (s_hold)
                pAnim->ClearFlag(ABA_FLAG_ISPLAYING);
            if (frozen)
                FinishFades(pPed);
        }
    }

    // ---- the pose that is on its way ----
    if (s_wanted == s_current || s_wanted == CARLNX_POSE_NONE)
        return CARLNX_POSE_EVENT_NONE;

    const Pose &p = kPoses[s_wanted];
    const int32 blockIndex = CAnimManager::GetAnimationBlockIndex(p.block);
    CAnimBlendHierarchy *pHier = NULL;
    if (blockIndex >= 0)
    {
        CAnimBlock *pBlock = CAnimManager::GetAnimationBlock(blockIndex);
        if (!pBlock->m_loaded)
        {
            if (!s_loading)
            {
                s_loading     = true;
                s_loadStartMs = nowMs;
            }
            if (nowMs - s_loadStartMs > kLoadTimeoutMs)
            {
                s_wanted  = s_current;
                s_loading = false;
                return CARLNX_POSE_EVENT_TIMEOUT;
            }
            CStreaming::RequestAnimations(blockIndex, STRFLAG_FORCE_LOAD);
            return CARLNX_POSE_EVENT_NONE;
        }
        pHier = CAnimManager::GetAnimation(p.anim, pBlock);
    }
    s_loading = false;

    if (!pHier)
    {
        // on to the next one the way the player went
        s_missing[s_wanted] = true;
        do
            s_wanted = (s_wanted + s_stepDir + kPoseCount) % kPoseCount;
        while (s_wanted != CARLNX_POSE_NONE && s_missing[s_wanted]);
        if (s_wanted == CARLNX_POSE_NONE)
            EndCurrent(pPed);
        return CARLNX_POSE_EVENT_MISSING;
    }

    if (GetPoseError(pPed))
    {
        s_wanted = s_current;
        return CARLNX_POSE_EVENT_ENDED;
    }
    StartPose(pPed, s_wanted, blockIndex, pHier);
    return CARLNX_POSE_EVENT_STARTED;
}

void CarlNXPoseStop(CPlayerPed *pPed)
{
    EndCurrent(pPed);
    s_wanted  = CARLNX_POSE_NONE;
    s_loading = false;
    s_frozen  = false;
}

#endif
