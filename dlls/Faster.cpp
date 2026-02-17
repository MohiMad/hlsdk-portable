#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "weapons.h"
#include "soundent.h"

// Events found in logs or standard CoF
#define FASTER_AE_ATTACK   1
#define FASTER_AE_STEP     3
#define FASTER_AE_TWITCH   1018 // The specific event from your log

// --- CFaster Class ---
class CFaster : public CBaseMonster
{
public:
    void Spawn( void );
    void Precache( void );
    int  Classify( void );
    void SetYawSpeed( void );
    
    // AI & Logic
    Schedule_t *GetSchedule( void );
    void HandleAnimEvent( MonsterEvent_t *pEvent );
    
    // Hitbox Fix
    void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType );
};

LINK_ENTITY_TO_CLASS( monster_faster, CFaster );

void CFaster::Spawn()
{
    Precache();
    SET_MODEL(ENT(pev), "models/faster.mdl");
    
    // Hull Size 12 is the sweet spot (Slim enough for hallways, big enough for physics)
    UTIL_SetSize(pev, Vector(-12, -12, 0), Vector(12, 12, 72));

    pev->solid      = SOLID_SLIDEBOX;
    pev->movetype   = MOVETYPE_STEP;
    
    // Lift up 5 units so it drops to floor cleanly instead of spawning IN the floor
    pev->origin.z   += 5; 
    
    pev->flags      |= FL_MONSTER; 
    m_bloodColor    = BLOOD_COLOR_RED;
    pev->health     = 50; 
    pev->takedamage = DAMAGE_AIM; 
    pev->view_ofs   = Vector(0, 0, 60);
    m_MonsterState  = MONSTERSTATE_NONE;

    MonsterInit();
}

void CFaster::Precache()
{
    PRECACHE_MODEL("models/faster.mdl");
    // FIXED: Exact filenames
    PRECACHE_SOUND("faster/faster_alert1.wav");
    PRECACHE_SOUND("faster/faster_attack.wav");
    PRECACHE_SOUND("faster/faster_pain.wav");
    PRECACHE_SOUND("faster/faster_death.wav");
}


int CFaster::Classify( void )
{
    return CLASS_ALIEN_MONSTER; 
}

void CFaster::SetYawSpeed( void )
{
    pev->yaw_speed = 150; 
}

Schedule_t *CFaster::GetSchedule( void )
{
    switch( m_MonsterState )
    {
    case MONSTERSTATE_COMBAT:
        if ( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ) )
            return GetScheduleOfType( SCHED_MELEE_ATTACK1 );
        return GetScheduleOfType( SCHED_CHASE_ENEMY );
    }
    return CBaseMonster::GetSchedule();
}

// FIX: Handle Animation Events (Attack & Twitch)
void CFaster::HandleAnimEvent( MonsterEvent_t *pEvent )
{
    switch( pEvent->event )
    {
        case FASTER_AE_ATTACK:
        {
            // Do damage (Range: 70, Damage: 10)
            CBaseEntity *pHurt = CheckTraceHullAttack( 70, 10, DMG_SLASH );
            if ( pHurt )
            {
                if ( pHurt->pev->flags & (FL_MONSTER|FL_CLIENT) )
                {
                    pHurt->pev->velocity = pHurt->pev->velocity - gpGlobals->v_forward * 100;
                    pHurt->pev->velocity.z += 100;
                }
                EMIT_SOUND( ENT(pev), CHAN_WEAPON, "faster/faster_attack.wav", 1, ATTN_NORM );
            }
        }
        break;

        case FASTER_AE_STEP:
             EMIT_SOUND( ENT(pev), CHAN_BODY, "faster/faster_step.wav", 0.5, ATTN_NORM );
        break;

        case FASTER_AE_TWITCH:
             // Play the special sound found in the folder
             EMIT_SOUND( ENT(pev), CHAN_VOICE, "faster/faster_special.wav", 1, ATTN_NORM );
        break;

        default:
            CBaseMonster::HandleAnimEvent( pEvent );
            break;
    }
}

// FIX: Hitbox registration
void CFaster::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
    if ( pev->health <= 0 ) return;
    CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}