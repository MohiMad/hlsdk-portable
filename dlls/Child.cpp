#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "weapons.h"
#include "soundent.h"

#define CHILD_AE_ATTACK 1
#define CHILD_AE_STEP 3

cvar_t sk_child_health = {"sk_child_health", "30"};

class CChild : public CBaseMonster
{
public:
    void Spawn(void);
    void Precache(void);
    int Classify(void);
    void SetYawSpeed(void);
    void HandleAnimEvent(MonsterEvent_t *pEvent);
    void TraceAttack(entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType);
    int TakeDamage(entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType);

    void Killed(entvars_t *pevAttacker, int iGib);
    void BecomeDead(void);
    void EXPORT DeadThink(void);

    bool m_isDead;
    bool m_bSuicide;
};

LINK_ENTITY_TO_CLASS(monster_child, CChild);

void CChild::Spawn()
{
    Precache();
    SET_MODEL(ENT(pev), "models/baby.mdl");
    UTIL_SetSize(pev, Vector(-12, -12, 0), Vector(12, 12, 65));

    pev->solid = SOLID_SLIDEBOX;
    pev->movetype = MOVETYPE_STEP;
    pev->flags |= FL_MONSTER;
    m_bloodColor = BLOOD_COLOR_RED;

    if (sk_child_health.value <= 0)
        sk_child_health.value = 30;
    pev->health = sk_child_health.value;
    pev->takedamage = DAMAGE_AIM;
    pev->view_ofs = Vector(0, 0, 30);
    m_MonsterState = MONSTERSTATE_NONE;
    m_isDead = false;
    m_bSuicide = false;

    MonsterInit();

    if (pev->origin.z > 0)
        DROP_TO_FLOOR(ENT(pev));
}

void CChild::Precache()
{
    PRECACHE_MODEL("models/baby.mdl");
    PRECACHE_SOUND("children/child_attack1.wav");
    PRECACHE_SOUND("children/child_alert10.wav");
    PRECACHE_SOUND("children/child_pain1.wav");
    PRECACHE_SOUND("children/child_pain2.wav");
}

int CChild::Classify(void) { return CLASS_ALIEN_MONSTER; }
void CChild::SetYawSpeed(void) { pev->yaw_speed = 150; }

void CChild::TraceAttack(entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType)
{
    if (pev->health <= 0)
        return;
    CBaseMonster::TraceAttack(pevAttacker, flDamage, vecDir, ptr, bitsDamageType);
}

int CChild::TakeDamage(entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType)
{
    if (m_isDead || pev->health <= 0)
        return 0;

    if (pev->health - flDamage <= 0)
    {
        pev->health = -1;
        Killed(pevInflictor, 0);
        return 0;
    }

    return CBaseMonster::TakeDamage(pevInflictor, pevAttacker, flDamage, bitsDamageType);
}

void CChild::Killed(entvars_t *pevAttacker, int iGib)
{
    if (m_isDead)
        return;
    m_isDead = true;
    BecomeDead();
}

void CChild::BecomeDead(void)
{
    EMIT_SOUND(ENT(pev), CHAN_VOICE, "children/child_pain2.wav", 1, ATTN_NORM);
    pev->takedamage = DAMAGE_NO;
    pev->movetype = MOVETYPE_NONE;
    pev->solid = SOLID_NOT;
    pev->deadflag = DEAD_DEAD;
    m_MonsterState = MONSTERSTATE_DEAD;

    if (!m_bSuicide)
    {
        int iSeq = LookupActivity(ACT_DIESIMPLE);
        if (iSeq == -1)
            iSeq = LookupSequence("die");
        if (iSeq == -1)
            iSeq = 0;

        pev->sequence = iSeq;
        pev->frame = 0;
        pev->framerate = 1.0;
    }

    SetThink(&CChild::DeadThink);
    pev->nextthink = gpGlobals->time + 0.1;
}

void CChild::DeadThink(void)
{
    StudioFrameAdvance();
    if (m_fSequenceFinished)
    {
        pev->framerate = 0;
        pev->frame = 255;
        SetThink(NULL);
    }
    else
    {
        pev->nextthink = gpGlobals->time + 0.1;
    }
}

void CChild::HandleAnimEvent(MonsterEvent_t *pEvent)
{
    if (m_isDead && !m_bSuicide)
        return;

    switch (pEvent->event)
    {
    case CHILD_AE_ATTACK:
    {
        EMIT_SOUND(ENT(pev), CHAN_WEAPON, "children/child_attack1.wav", 1, ATTN_NORM);

        // [FIX] Removed check against NULL to fix compiler warning.
        if (m_hEnemy)
        {
            float flDist = (pev->origin - m_hEnemy->pev->origin).Length();
            if (flDist <= 100)
            {
                m_hEnemy->TakeDamage(pev, pev, 20, DMG_SLASH);
            }
        }

        m_bSuicide = true;

        // Force death logic
        pev->health = -1;
        Killed(pev, 0);
    }
    break;

    default:
        CBaseMonster::HandleAnimEvent(pEvent);
        break;
    }
}