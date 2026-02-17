#ifndef SUICIDER_H
#define SUICIDER_H

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "decals.h"

// Define custom schedule/task enums
enum
{
    SCHED_SUICIDER_ATTACK = LAST_COMMON_SCHEDULE + 1,
};

enum
{
    TASK_SUICIDER_EXPLODE = LAST_COMMON_TASK + 1,
};

class CSuicider : public CBaseMonster
{
public:
    void Spawn( void );
    void Precache( void );
    int  Classify( void );
    void SetYawSpeed( void );
    
    // AI Scheduling
    Schedule_t *GetSchedule( void );
    Schedule_t *GetScheduleOfType( int Type );
    void StartTask( Task_t *pTask );
    
    // REQUIRED MACRO FOR CUSTOM SCHEDULES
    CUSTOM_SCHEDULES; 

    // Events & Logic
    void HandleAnimEvent( MonsterEvent_t *pEvent );
    void SuicideShot( void ); 
};

#endif // SUICIDER_H
