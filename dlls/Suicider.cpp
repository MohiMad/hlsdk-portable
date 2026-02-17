#include "Suicider.h"
#include "weapons.h" // <--- CRITICAL: Defines ::RadiusDamage

// Bring in the global model index (defined in weapons.cpp usually)
extern short g_sModelIndexFireball;

LINK_ENTITY_TO_CLASS( monster_suicider, CSuicider );

// Define CVars locally if they aren't in skill.h
cvar_t sk_suicider_health = {"sk_suicider_health", "60"};
cvar_t sk_suicider_dmg_suicide = {"sk_suicider_suicide", "100"};

// Store fireball index locally to avoid linker issues
int g_iExplosionSprite = 0;

// --- PRECACHE ---
void CSuicider::Precache()
{
    PRECACHE_MODEL("models/suicider.mdl");
    PRECACHE_SOUND("baby/b_attack1.wav");
    PRECACHE_SOUND("baby/b_attack2.wav");
    
    // Cache the sprite index here
    g_iExplosionSprite = PRECACHE_MODEL("sprites/zerogxplode.spr"); 
}

// --- SPAWN ---
void CSuicider::Spawn()
{
    Precache();

    SET_MODEL(ENT(pev), "models/suicider.mdl");
    UTIL_SetSize(pev, Vector(-12, -12, 0), Vector(12, 12, 72));

    pev->solid      = SOLID_SLIDEBOX;
    pev->movetype   = MOVETYPE_STEP;
    pev->origin.z += 1;
    pev->flags |= FL_MONSTER;
    m_bloodColor    = BLOOD_COLOR_RED;
    pev->health     = sk_suicider_health.value;
    pev->view_ofs   = Vector(0, 0, 50);

    m_MonsterState = MONSTERSTATE_NONE;

    
    MonsterInit();
}

// --- CLASSIFY ---
int CSuicider::Classify( void )
{
    return CLASS_ALIEN_MONSTER; 
}

// --- MOVEMENT ---
void CSuicider::SetYawSpeed( void )
{
    pev->yaw_speed = 120;
}

// --- ANIMATION EVENTS ---
void CSuicider::HandleAnimEvent( MonsterEvent_t *pEvent )
{
    switch( pEvent->event )
    {
        case 100: 
            SuicideShot();
            break;
        default:
            CBaseMonster::HandleAnimEvent( pEvent );
            break;
    }
}

// --- EXPLOSION LOGIC ---
void CSuicider::SuicideShot( void )
{
    pev->body = 1; // Headless bodygroup

    if ( RANDOM_LONG(0, 1) )
        EMIT_SOUND(ENT(pev), CHAN_VOICE, "baby/b_attack1.wav", 1.0, ATTN_NORM);
    else
        EMIT_SOUND(ENT(pev), CHAN_VOICE, "baby/b_attack2.wav", 1.0, ATTN_NORM);

    // Call GLOBAL RadiusDamage (::) from weapons.h
    // (Origin, Inflictor, Attacker, Damage, Radius, ClassIgnore, DamageBits)
    ::RadiusDamage( pev->origin, pev, pev, sk_suicider_dmg_suicide.value, 100, CLASS_NONE, DMG_BLAST );

    // Visual Effect
    MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
        WRITE_BYTE( TE_EXPLOSION );
        WRITE_COORD( pev->origin.x );
        WRITE_COORD( pev->origin.y );
        WRITE_COORD( pev->origin.z + 30 );
        WRITE_SHORT( g_iExplosionSprite ); // Use our local index
        WRITE_BYTE( 20 ); // Scale
        WRITE_BYTE( 15 ); // Framerate
        WRITE_BYTE( 0 ); // Flags
    MESSAGE_END();

    UTIL_Remove( this );
}

// --- AI SCHEDULES ---
Task_t tlSuiciderAttack[] =
{
    { TASK_STOP_MOVING,          0 },
    { TASK_FACE_ENEMY,           (float)0 },
    { TASK_PLAY_SEQUENCE,        (float)ACT_MELEE_ATTACK1 },
    { TASK_SUICIDER_EXPLODE,     (float)0 },
};

Schedule_t slSuiciderAttack[] =
{
    {
        tlSuiciderAttack,
        ARRAYSIZE( tlSuiciderAttack ),
        bits_COND_CAN_MELEE_ATTACK1 | bits_COND_CAN_MELEE_ATTACK2 | bits_COND_TASK_FAILED,
        0,
        "SuiciderAttack"
    },
};

DEFINE_CUSTOM_SCHEDULES( CSuicider )
{
    slSuiciderAttack,
};

IMPLEMENT_CUSTOM_SCHEDULES( CSuicider, CBaseMonster );

Schedule_t *CSuicider::GetSchedule( void )
{
    switch( m_MonsterState )
    {
    case MONSTERSTATE_COMBAT:
        if ( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ) )
        {
            return GetScheduleOfType( SCHED_SUICIDER_ATTACK );
        }
        return GetScheduleOfType( SCHED_CHASE_ENEMY );
    }
    return CBaseMonster::GetSchedule();
}

Schedule_t *CSuicider::GetScheduleOfType( int Type )
{
    switch( Type )
    {
    case SCHED_SUICIDER_ATTACK:
        return &slSuiciderAttack[0];
    }
    return CBaseMonster::GetScheduleOfType( Type );
}

void CSuicider::StartTask( Task_t *pTask )
{
    switch ( pTask->iTask )
    {
    case TASK_SUICIDER_EXPLODE:
        SuicideShot();
        break;
    default:
        CBaseMonster::StartTask( pTask );
        break;
    }
}
