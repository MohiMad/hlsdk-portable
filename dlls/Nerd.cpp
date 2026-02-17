#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"

class CFlygare : public CBaseMonster
{
public:
    void Spawn(void);
    void Precache(void);
    int Classify(void);
    void SetYawSpeed(void);

    // Sound overrides
    void DeathSound(void);
    void AlertSound(void);
    void IdleSound(void);
    void PainSound(int damageTaken);
};

// Map the entity 'monster_nerd' to this class
LINK_ENTITY_TO_CLASS(monster_nerd, CFlygare);

void CFlygare::Spawn()
{
    Precache();

    SET_MODEL(ENT(pev), "models/flygare.mdl");

    // Standard hull size. Adjust z-height (72) if the model is flying/short.
    UTIL_SetSize(pev, Vector(-16, -16, 0), Vector(16, 16, 72));

    pev->solid = SOLID_SLIDEBOX;
    pev->movetype = MOVETYPE_STEP; // Use MOVETYPE_FLY if it should ignore gravity
    pev->flags |= FL_MONSTER;
    m_bloodColor = BLOOD_COLOR_RED;

    pev->health = 100;
    pev->takedamage = DAMAGE_AIM;
    pev->view_ofs = Vector(0, 0, 50);

    m_MonsterState = MONSTERSTATE_NONE;

    MonsterInit();
}

void CFlygare::Precache()
{
    PRECACHE_MODEL("models/flygare.mdl");

    // Precache all found sounds
    PRECACHE_SOUND("flygare/flygare_death.wav");
    PRECACHE_SOUND("flygare/flygare_pain.wav");
    PRECACHE_SOUND("flygare/flygare_idle1.wav");
    PRECACHE_SOUND("flygare/flygare_idle2.wav");
    PRECACHE_SOUND("flygare/flygare_idle3.wav");
    PRECACHE_SOUND("flygare/flygare_alert1.wav");
    PRECACHE_SOUND("flygare/flygare_alert2.wav");

    // Attack sounds (Usually called by model animation events, but we precache them to avoid crashes)
    PRECACHE_SOUND("flygare/flygare_attack1.wav");
    PRECACHE_SOUND("flygare/flygare_attack2.wav");
    PRECACHE_SOUND("flygare/flygare_slice.wav");
    PRECACHE_SOUND("flygare/flygare_slash.wav");
    PRECACHE_SOUND("flygare/flygare_acid_hit.wav");
    PRECACHE_SOUND("flygare/flygare_fallhit.wav");
}

int CFlygare::Classify(void)
{
    return CLASS_ALIEN_MONSTER;
}

void CFlygare::SetYawSpeed(void)
{
    pev->yaw_speed = 90;
}

// --- Audio Implementation ---

void CFlygare::IdleSound(void)
{
    // Randomly pick one of the 3 idle sounds
    switch (RANDOM_LONG(0, 2))
    {
    case 0:
        EMIT_SOUND(ENT(pev), CHAN_VOICE, "flygare/flygare_idle1.wav", 1.0, ATTN_NORM);
        break;
    case 1:
        EMIT_SOUND(ENT(pev), CHAN_VOICE, "flygare/flygare_idle2.wav", 1.0, ATTN_NORM);
        break;
    case 2:
        EMIT_SOUND(ENT(pev), CHAN_VOICE, "flygare/flygare_idle3.wav", 1.0, ATTN_NORM);
        break;
    }
}

void CFlygare::AlertSound(void)
{
    if (RANDOM_LONG(0, 1))
        EMIT_SOUND(ENT(pev), CHAN_VOICE, "flygare/flygare_alert1.wav", 1.0, ATTN_NORM);
    else
        EMIT_SOUND(ENT(pev), CHAN_VOICE, "flygare/flygare_alert2.wav", 1.0, ATTN_NORM);
}

void CFlygare::PainSound(int damageTaken)
{
    EMIT_SOUND(ENT(pev), CHAN_VOICE, "flygare/flygare_pain.wav", 1.0, ATTN_NORM);
}

void CFlygare::DeathSound(void)
{
    EMIT_SOUND(ENT(pev), CHAN_VOICE, "flygare/flygare_death.wav", 1.0, ATTN_NORM);
}