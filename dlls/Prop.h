#ifndef PROP_H
#define PROP_H

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"

// Renamed to CEnvModel to avoid conflict with SDK's CFurniture
class CEnvModel : public CBaseMonster
{
public:
    void Spawn( void );
    void Die( void );
    int  Classify( void );
};

#endif // PROP_H
