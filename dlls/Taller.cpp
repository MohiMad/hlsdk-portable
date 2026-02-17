#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "weapons.h"
#include "soundent.h"

// Constants for Animation Events
#define TALLER_AE_ATTACK   1
#define TALLER_AE_STEP     3

cvar_t sk_taller_health = {"sk_taller_health", "200"}; 

class CTaller : public CBaseMonster
{
public:
    void Spawn( void );
    void Precache( void );
    int  Classify( void );
    void SetYawSpeed( void );
    void HandleAnimEvent( MonsterEvent_t *pEvent );
    void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType );
};

LINK_ENTITY_TO_CLASS( monster_taller, CTaller );

void CTaller::Spawn()
{
    Precache();

    SET_MODEL(ENT(pev), "models/taller.mdl");

    
    // FIXED: Exact Hull Size from analysis (168 units tall!)
    UTIL_SetSize(pev, Vector(-12, -12, 0), Vector(12, 12, 168));

    pev->solid      = SOLID_SLIDEBOX;
    pev->movetype   = MOVETYPE_STEP;
    pev->origin.z += 1;
    pev->flags      |= FL_MONSTER;

    m_bloodColor    = BLOOD_COLOR_RED;
    
    if (sk_taller_health.value <= 0) sk_taller_health.value = 200;
    pev->health     = sk_taller_health.value;
    pev->takedamage = DAMAGE_AIM; 

    pev->view_ofs   = Vector(0, 0, 160); // Adjust view offset to match height
    m_MonsterState  = MONSTERSTATE_NONE;
    

    MonsterInit();
}

void CTaller::Precache()
{
    PRECACHE_MODEL("models/taller.mdl");
    
    // Updated to match your file list exactly
    PRECACHE_SOUND("taller/taller_alert.wav");
    PRECACHE_SOUND("taller/taller_die.wav");
    PRECACHE_SOUND("taller/taller_pain.wav");
    PRECACHE_SOUND("taller/taller_step.wav");
    PRECACHE_SOUND("taller/taller_stamp.wav");
    PRECACHE_SOUND("taller/taller_player_punch.wav");
    PRECACHE_SOUND("taller/taller_swing.wav");
}

int CTaller::Classify( void ) { return CLASS_ALIEN_MONSTER; }

void CTaller::SetYawSpeed( void ) { pev->yaw_speed = 100; }

void CTaller::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
    if ( pev->health <= 0 ) return;
    CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}

void CTaller::HandleAnimEvent( MonsterEvent_t *pEvent )
{
    switch( pEvent->event )
    {
        case TALLER_AE_ATTACK:
        {
            // Long reach attack
            CBaseEntity *pHurt = CheckTraceHullAttack( 85, 30, DMG_CLUB );
            if ( pHurt )
            {
                if ( pHurt->pev->flags & (FL_MONSTER|FL_CLIENT) )
                {
                    pHurt->pev->velocity = pHurt->pev->velocity - gpGlobals->v_forward * 100;
                    pHurt->pev->velocity.z += 100;
                }
                // Play punch sound on hit
                EMIT_SOUND( ENT(pev), CHAN_WEAPON, "taller/taller_player_punch.wav", 1, ATTN_NORM );
            }
            else
            {
                // Play swing sound on miss
                EMIT_SOUND( ENT(pev), CHAN_WEAPON, "taller/taller_swing.wav", 1, ATTN_NORM );
            }
        }
        break;
        
        case TALLER_AE_STEP:
            // Randomize step sounds
            if (RANDOM_LONG(0,1))
                EMIT_SOUND( ENT(pev), CHAN_BODY, "taller/taller_step.wav", 1, ATTN_NORM );
            else
                EMIT_SOUND( ENT(pev), CHAN_BODY, "taller/taller_stamp.wav", 1, ATTN_NORM );
        break;

        default:
            CBaseMonster::HandleAnimEvent( pEvent );
            break;
    }
}