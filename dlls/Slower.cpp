#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "weapons.h"
#include "soundent.h"

// Events
#define SLOWER_AE_ATTACK   1
#define SLOWER_AE_STEP     3

// --- CSlower Class ---
class CSlower : public CBaseMonster
{
public:
    void Spawn( void );
    void Precache( void );
    int  Classify( void );
    void SetYawSpeed( void );
    
    // Logic fixes
    void HandleAnimEvent( MonsterEvent_t *pEvent );
    void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType );
};

LINK_ENTITY_TO_CLASS( monster_slower, CSlower );
LINK_ENTITY_TO_CLASS( monster_slower3, CSlower );

void CSlower::Spawn()
{
    Precache();

    // Select model based on classname
    if (FClassnameIs(pev, "monster_slower3"))
        SET_MODEL(ENT(pev), "models/slower3.mdl");
    else
        SET_MODEL(ENT(pev), "models/slower.mdl");

    
    UTIL_SetSize(pev, Vector(-12, -12, 0), Vector(12, 12, 72));
    
    pev->solid      = SOLID_SLIDEBOX;
    pev->movetype   = MOVETYPE_STEP;
    pev->origin.z += 1;
    pev->flags      |= FL_MONSTER;
    m_bloodColor    = BLOOD_COLOR_RED;
    
    pev->takedamage = DAMAGE_AIM;
    pev->health     = 100;
    
    pev->view_ofs   = Vector(0, 0, 60);
    m_flFieldOfView = 0.5; 
    m_MonsterState  = MONSTERSTATE_NONE;


    MonsterInit();
}

void CSlower::Precache()
{
    PRECACHE_MODEL("models/slower.mdl");
    PRECACHE_MODEL("models/slower3.mdl");
    
    // FIXED: Exact filenames from your disk
    PRECACHE_SOUND("slower/slower_alert10.wav");
    PRECACHE_SOUND("slower/slower_attack1.wav");
    PRECACHE_SOUND("slower/slower_pain1.wav");
    // Reuse for slower3 to prevent crash
    PRECACHE_SOUND("slower3/slower_alert10.wav");
}

int CSlower::Classify( void )
{
    return CLASS_ALIEN_MONSTER; 
}

void CSlower::SetYawSpeed( void )
{
    pev->yaw_speed = 90; 
}

void CSlower::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
    if ( pev->health <= 0 ) return;
    CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}

void CSlower::HandleAnimEvent( MonsterEvent_t *pEvent )
{
    // Check if we are Slower3 to play specific sounds, or just use generic
    int isSlower3 = FClassnameIs(pev, "monster_slower3");

    switch( pEvent->event )
    {
        case SLOWER_AE_ATTACK:
        {
            // Higher damage (20)
            CBaseEntity *pHurt = CheckTraceHullAttack( 70, 20, DMG_CLUB );
            if ( pHurt )
            {
                if ( pHurt->pev->flags & (FL_MONSTER|FL_CLIENT) )
                {
                    pHurt->pev->velocity = pHurt->pev->velocity - gpGlobals->v_forward * 100;
                    pHurt->pev->velocity.z += 150;
                }
                
                if(isSlower3) EMIT_SOUND( ENT(pev), CHAN_WEAPON, "slower3/slower_attack1.wav", 1, ATTN_NORM );
                else          EMIT_SOUND( ENT(pev), CHAN_WEAPON, "slower/slower_attack1.wav", 1, ATTN_NORM );
            }
        }
        break;

        case SLOWER_AE_STEP:
            // Standard footstep
            // You can add "slower/slower_step.wav" if you find it, otherwise standard
        break;

        default:
            CBaseMonster::HandleAnimEvent( pEvent );
            break;
    }
}