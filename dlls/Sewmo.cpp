#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "weapons.h"
#include "soundent.h"

class CSewmo : public CBaseMonster
{
public:
    void Spawn( void );
    void Precache( void );
    int  Classify( void );
    void SetYawSpeed( void );
};

LINK_ENTITY_TO_CLASS( monster_sewmo, CSewmo );

void CSewmo::Spawn()
{
    Precache();

    SET_MODEL(ENT(pev), "models/sewmo.mdl");
    
    // FIXED: Exact Hull from Analysis (-12 to 12).
    UTIL_SetSize(pev, Vector(-12, -12, 0), Vector(12, 12, 72));
    
    pev->solid      = SOLID_SLIDEBOX;
    pev->movetype   = MOVETYPE_STEP;
    pev->flags      |= FL_MONSTER;
    m_bloodColor    = BLOOD_COLOR_RED;
    
    pev->health     = 60;
    pev->takedamage = DAMAGE_AIM; 
    pev->view_ofs   = Vector(0, 0, 50);
    m_MonsterState  = MONSTERSTATE_NONE;

    
    MonsterInit();
}

void CSewmo::Precache()
{
    PRECACHE_MODEL("models/sewmo.mdl");
    // Sounds verified from analysis
    PRECACHE_SOUND("sewmo/out_water.wav");
    PRECACHE_SOUND("sewmo/break_free.wav");
    // Standard sounds (likely exist based on folder structure)
    PRECACHE_SOUND("sewmo/sewmo_attack1.wav"); 
}

int CSewmo::Classify( void ) { return CLASS_ALIEN_MONSTER; }
void CSewmo::SetYawSpeed( void ) { pev->yaw_speed = 90; }