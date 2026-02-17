#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "Prop.h"

#define SF_ENVMODEL_DROP_TO_FLOOR 2
#define SF_ENVMODEL_SOLID         4 

LINK_ENTITY_TO_CLASS( env_model, CEnvModel )

int CEnvModel::Classify( void ) { return CLASS_NONE; }

void CEnvModel::Die( void ) {
    SetThink( &CBaseEntity::SUB_Remove );
    pev->nextthink = gpGlobals->time;
}

void CEnvModel::Spawn()
{
    // 1. Load Model
    PRECACHE_MODEL( STRING( pev->model ) );
    SET_MODEL( ENT( pev ), STRING( pev->model ) );

    // 2. Default Physics (Make it essentially static)
    pev->movetype = MOVETYPE_NONE; 
    pev->view_ofs = Vector(0, 0, 0); // Fixes "no view_ofs" error

    // 3. Collision Logic
    if ( pev->spawnflags & SF_ENVMODEL_SOLID )
    {
        pev->solid = SOLID_BBOX;
    }
    else
    {
        pev->solid = SOLID_NOT; 
    }
    
    // 4. Health
    pev->health     = 80000;            
    pev->takedamage = DAMAGE_AIM;   
    
    // 5. Animation Setup (Manual, instead of AI)
    pev->effects    = 0;
    pev->yaw_speed  = 0;
    pev->sequence   = 0;
    pev->frame      = 0;
    pev->framerate  = 1.0; // Play animation if model has one
    
    // Reset sequence so it plays correctly
    ResetSequenceInfo();

    // 6. Positioning Logic
    // If Flag 2 is set, the mapper wants it dropped.
    if ( pev->spawnflags & SF_ENVMODEL_DROP_TO_FLOOR )
    {
        pev->origin.z += 1.0f; 
        DROP_TO_FLOOR( ENT(pev) );
    }

    // CRITICAL CHANGE: Do NOT call MonsterInit(). 
    // MonsterInit forces AI checks which cause "Stuck in Wall" errors.
    // Instead, we just let it exist.
    if ( pev->nextthink <= 0 )
        pev->nextthink = gpGlobals->time + 0.1;
        
    SetThink(&CBaseEntity::SUB_DoNothing); // Just sit there and look pretty
}