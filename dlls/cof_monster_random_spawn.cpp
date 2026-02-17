#include "extdll.h"
#include "util.h"
#include "cbase.h"

// Magic constant used by CoF to identify template entities
#define COF_TEMPLATE_MAGIC_TAG 66.0f

class CCofMonsterRandomSpawn : public CBaseEntity
{
public:
    void Spawn(void);
    void Use(CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value);
    void DoSpawnStuff(void);

    // Save/Restore if needed, though this is a one-shot entity
    virtual int ObjectCaps(void) { return CBaseEntity::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
};

LINK_ENTITY_TO_CLASS(cof_monster_random_spawn, CCofMonsterRandomSpawn);

void CCofMonsterRandomSpawn::Spawn(void)
{
    // Standard generic setup
    pev->solid = SOLID_NOT;
    pev->movetype = MOVETYPE_NONE;

    // In CoF, this might be set up to think, but usually spawners wait for a trigger.
    // We explicitly map the logic to the Use input.
}

void CCofMonsterRandomSpawn::Use(CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value)
{
    DoSpawnStuff();
}

void CCofMonsterRandomSpawn::DoSpawnStuff(void)
{
    // 1. Check: field at offset 0x160 (mapped to pev->frags)
    // The decompilation logic: if (fVar1 < 0.0 == (fVar1 == 0.0))
    // This evaluates to TRUE if fVar1 > 0.0.
    if (pev->frags <= 0.0f)
    {
        // If the condition isn't met, we might just remove ourselves or return.
        // Based on typical logic, if the 'check' fails, we might just abort.
        // However, the decompilation suggests the spawn logic runs inside the IF block.
        // So if frags <= 0, we do NOT spawn.
        // But the user notes say "Check: <= 0 (trigger condition)".
        // We will assume positive frags enables the spawner.
        UTIL_Remove(this);
        return;
    }

    CBaseEntity *pEntity = NULL;
    CBaseEntity *pTemplateList[32]; // aiStack_90 (size 32 approx)
    int iTemplateCount = 0;

    // 2. Scan ALL entities to build the pool
    // Loop 1 to maxEntities.
    for (int i = 1; i < gpGlobals->maxEntities; i++)
    {
        edict_t *pEdict = g_engfuncs.pfnPEntityOfEntIndex(i);

        if (!pEdict || pEdict->free)
            continue;

        // Filter: takedamage magic constant
        if (pEdict->v.takedamage != COF_TEMPLATE_MAGIC_TAG)
            continue;

        pEntity = CBaseEntity::Instance(pEdict);
        if (!pEntity)
            continue;

        // Filter: targetname matches this spawner's targetname
        if (FStrEq(STRING(pev->targetname), STRING(pEntity->pev->targetname)))
        {
            if (iTemplateCount < 30) // Cap at 30 to stay safe
            {
                // Note: The loop uses 1-based indexing for logic, so we store at 0-based index
                // but keep track of count.
                pTemplateList[iTemplateCount] = pEntity;
                iTemplateCount++;
            }
        }
    }

    // 3. Spawn Loop
    if (iTemplateCount > 0)
    {
        // The loop runs 'count' times, attempting to spawn that many monsters.
        // Due to the random pick + null check, this is a "sampling with replacement rejection"
        // approach, meaning collisions result in NO spawn for that iteration.
        for (int i = 0; i < iTemplateCount; i++)
        {
            // Pick random index from 0 to Count-1
            int iRandIndex = RANDOM_LONG(0, iTemplateCount - 1);

            CBaseEntity *pTemplate = pTemplateList[iRandIndex];

            // If this slot hasn't been used yet
            if (pTemplate != NULL)
            {
                // Offset 0x1d4 extraction.
                // We assume the template entity stores the monster classname in 'message'.
                // If the original used 'classname', it would spawn a copy of the template (e.g. info_target).
                // It's highly likely 0x1d4 mapped to a string field like message/netname.
                const char *pszMonsterClass = STRING(pTemplate->pev->message);

                // Create the monster
                // CBaseEntity::Create calls Spawn() internally usually.
                CBaseEntity *pMonster = CBaseEntity::Create(
                    pszMonsterClass,
                    pTemplate->pev->origin,
                    pTemplate->pev->angles,
                    NULL);

                if (pMonster)
                {
                    // Body Randomization Logic (Decompilation strstr check)
                    // The decompilation checks for specific substrings to apply body changes.
                    // You should populate these strings with CoF specific monster names.
                    const char *pClassname = STRING(pMonster->pev->classname);

                    if (strstr(pClassname, "faceless") || strstr(pClassname, "slower"))
                    {
                        // Random body 0 to 2
                        pMonster->pev->body = RANDOM_LONG(0, 2);
                    }

                    // Model Override
                    // If the spawner (this) has a model set, override the monster's model.
                    if (pev->model)
                    {
                        SET_MODEL(ENT(pMonster->pev), STRING(pev->model));

                        // Recalculate size/link because model changed?
                        // The decompilation calls func at 0x2c (Spawn/PostSpawn) here.
                        pMonster->Spawn();
                    }

                    // Post Spawn Logic
                    // User note: "If classname contains certain substring -> call PostSpawn"
                    if (strstr(pClassname, "custom_boss_name"))
                    {
                        // Call offset 0x2c. In generic SDK, we just call Spawn() again
                        // or a custom method if you have one.
                        pMonster->Spawn();
                    }
                }

                // Mark slot as used so it cannot be picked again
                pTemplateList[iRandIndex] = NULL;
            }
        }
    }

    // 4. Self-destruct
    UTIL_Remove(this);
}