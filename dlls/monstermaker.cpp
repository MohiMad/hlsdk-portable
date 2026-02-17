/***
 *
 * Copyright (c) 1996-2002, Valve LLC. All rights reserved.
 * * This product contains software technology licensed from Id
 * Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
 * All Rights Reserved.
 *
 * Use, distribution, and modification of this source code and/or resulting
 * object code is restricted to non-commercial enhancements to products from
 * Valve LLC.  All other use, distribution, or modification is prohibited
 * without written permission from Valve LLC.
 *
 ****/
//=========================================================
// Monster Maker - CoF Version
//=========================================================

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "saverestore.h"

// Monstermaker spawnflags
#define SF_MONSTERMAKER_START_ON 1	  // start active ( if has targetname )
#define SF_MONSTERMAKER_CYCLIC 4	  // drop one monster every time fired.
#define SF_MONSTERMAKER_MONSTERCLIP 8 // Children are blocked by monsterclip
#define SF_MONSTERMAKER_FLICKER 64	  // CoF: Flicker/Glitch appearing effect

//=========================================================
// MonsterMaker - this ent creates monsters during the game.
//=========================================================
class CMonsterMaker : public CBaseMonster
{
public:
	void Spawn(void);
	void Precache(void);
	void KeyValue(KeyValueData *pkvd);

	// Inputs
	void EXPORT ToggleUse(CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value);
	void EXPORT CyclicUse(CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value);

	// Think Functions
	void EXPORT MakerThink(void);		// Standard Think
	void EXPORT MakeMonsterThink(void); // CoF: Delayed spawn Think

	// CoF Director Logic
	void CallTryMakeMonster(void);
	void TryMakeMonster(void);
	void MakeMonster(void);

	void DeathNotice(entvars_t *pevChild);

	virtual int Save(CSave &save);
	virtual int Restore(CRestore &restore);

	static TYPEDESCRIPTION m_SaveData[];

	string_t m_iszMonsterClassname; // Classname of the monster(s) to create
	int m_cNumMonsters;				// Max number of monsters this ent can create
	int m_cLiveChildren;			// Currently alive children
	int m_iMaxLiveChildren;			// Max allowed alive at once
	float m_flGround;				// Z coord of the ground (cached)
	BOOL m_fActive;
	BOOL m_fFadeChildren; // Should children fade on death?

	// --- CoF Specific Fields ---
	int m_iMonsterBody;		 // Bodygroup override (e.g. 1 = headless)
	float m_fSpawnDelay;	 // Delay before actual spawn
	string_t m_iszKeyScript; // Script to attach (for item_key)
};

LINK_ENTITY_TO_CLASS(monstermaker, CMonsterMaker)

TYPEDESCRIPTION CMonsterMaker::m_SaveData[] =
	{
		DEFINE_FIELD(CMonsterMaker, m_iszMonsterClassname, FIELD_STRING),
		DEFINE_FIELD(CMonsterMaker, m_cNumMonsters, FIELD_INTEGER),
		DEFINE_FIELD(CMonsterMaker, m_cLiveChildren, FIELD_INTEGER),
		DEFINE_FIELD(CMonsterMaker, m_flGround, FIELD_FLOAT),
		DEFINE_FIELD(CMonsterMaker, m_iMaxLiveChildren, FIELD_INTEGER),
		DEFINE_FIELD(CMonsterMaker, m_fActive, FIELD_BOOLEAN),
		DEFINE_FIELD(CMonsterMaker, m_fFadeChildren, FIELD_BOOLEAN),
		// CoF Additions
		DEFINE_FIELD(CMonsterMaker, m_iMonsterBody, FIELD_INTEGER),
		DEFINE_FIELD(CMonsterMaker, m_fSpawnDelay, FIELD_FLOAT),
		DEFINE_FIELD(CMonsterMaker, m_iszKeyScript, FIELD_STRING),
};

IMPLEMENT_SAVERESTORE(CMonsterMaker, CBaseMonster)

void CMonsterMaker::KeyValue(KeyValueData *pkvd)
{
	if (FStrEq(pkvd->szKeyName, "monstercount"))
	{
		m_cNumMonsters = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_imaxlivechildren"))
	{
		m_iMaxLiveChildren = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "monstertype"))
	{
		m_iszMonsterClassname = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	// --- CoF Logic Integration ---
	else if (FStrEq(pkvd->szKeyName, "m_iMonsterBody"))
	{
		m_iMonsterBody = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_fSpawnDelay"))
	{
		m_fSpawnDelay = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "keyscript"))
	{
		m_iszKeyScript = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else
		CBaseMonster::KeyValue(pkvd);
}

void CMonsterMaker::Spawn()
{
	pev->solid = SOLID_NOT;
	m_cLiveChildren = 0;
	Precache();

	// CoF/HL Initialization Logic
	if (!FStringNull(pev->targetname))
	{
		if (pev->spawnflags & SF_MONSTERMAKER_CYCLIC)
			SetUse(&CMonsterMaker::CyclicUse);
		else
			SetUse(&CMonsterMaker::ToggleUse);

		if (FBitSet(pev->spawnflags, SF_MONSTERMAKER_START_ON))
		{
			m_fActive = TRUE;
			SetThink(&CMonsterMaker::MakerThink);
			pev->nextthink = gpGlobals->time + m_flDelay;
		}
		else
		{
			m_fActive = FALSE;
			SetThink(&CBaseEntity::SUB_DoNothing);
		}
	}
	else
	{
		// No targetname -> Always Active (Survival Mode behavior)
		pev->nextthink = gpGlobals->time + m_flDelay;
		m_fActive = TRUE;
		SetThink(&CMonsterMaker::MakerThink);
	}

	m_fFadeChildren = (m_cNumMonsters != 1);
	m_flGround = 0;
}

void CMonsterMaker::Precache(void)
{
	CBaseMonster::Precache();
	UTIL_PrecacheOther(STRING(m_iszMonsterClassname));
}

// ---------------------------------------------------------
// CoF Logic: CallTryMakeMonster
// Entry point for Cyclic/Toggle use
// ---------------------------------------------------------
void CMonsterMaker::CallTryMakeMonster(void)
{
	m_fActive = TRUE;
	TryMakeMonster();
}

// ---------------------------------------------------------
// CoF Logic: TryMakeMonster
// Checks limits and handles the Spawn Delay before spawning
// ---------------------------------------------------------
void CMonsterMaker::TryMakeMonster(void)
{
	// 1. Check Limits
	if (m_iMaxLiveChildren > 0 && m_cLiveChildren >= m_iMaxLiveChildren)
		return;

	// 2. Check Ground (Cache ground Z)
	if (!m_flGround)
	{
		TraceResult tr;
		UTIL_TraceLine(pev->origin, pev->origin - Vector(0, 0, 2048), ignore_monsters, ENT(pev), &tr);
		m_flGround = tr.vecEndPos.z;
	}

	// 3. Check for Blocking Entities
	Vector mins = pev->origin - Vector(34, 34, 0);
	Vector maxs = pev->origin + Vector(34, 34, 0);
	maxs.z = pev->origin.z;
	mins.z = m_flGround;

	CBaseEntity *pList[2];
	int count = UTIL_EntitiesInBox(pList, 2, mins, maxs, FL_CLIENT | FL_MONSTER);
	if (count)
	{
		// Blocked - do not spawn, but do not abort (try again next think)
		return;
	}

	// 4. CoF Spawn Delay Logic
	if (m_fSpawnDelay > 0)
	{
		// If we have a delay, fire targets NOW, but schedule spawn LATER
		if (!FStringNull(pev->target))
			FireTargets(STRING(pev->target), this, this, USE_TOGGLE, 0);

		SetThink(&CMonsterMaker::MakeMonsterThink);
		pev->nextthink = gpGlobals->time + m_fSpawnDelay;
	}
	else
	{
		// Immediate spawn
		MakeMonster();
	}
}

// ---------------------------------------------------------
// CoF Logic: MakeMonsterThink
// Helper for delayed spawns
// ---------------------------------------------------------
void CMonsterMaker::MakeMonsterThink(void)
{
	MakeMonster();

	// Restore normal thinking if active
	if (m_fActive)
	{
		SetThink(&CMonsterMaker::MakerThink);
		pev->nextthink = gpGlobals->time + m_flDelay;
	}
}

// ---------------------------------------------------------
// CoF Logic: MakeMonster
// The actual instantiation with CoF properties
// ---------------------------------------------------------
void CMonsterMaker::MakeMonster(void)
{
	edict_t *pent = CREATE_NAMED_ENTITY(m_iszMonsterClassname);
	if (FNullEnt(pent))
	{
		ALERT(at_console, "NULL Ent in MonsterMaker!\n");
		return;
	}

	// If NO delay, fire targets now (Standard HL behavior).
	// If delay existed, we already fired them in TryMakeMonster.
	if (m_fSpawnDelay <= 0 && !FStringNull(pev->target))
	{
		FireTargets(STRING(pev->target), this, this, USE_TOGGLE, 0);
	}

	// --- Apply Properties ---
	entvars_t *pevCreate = VARS(pent);
	pevCreate->origin = pev->origin;
	pevCreate->angles = pev->angles;
	SetBits(pevCreate->spawnflags, SF_MONSTER_FALL_TO_GROUND);

	// CoF: Propagate MonsterClip flag
	if (pev->spawnflags & SF_MONSTERMAKER_MONSTERCLIP)
		SetBits(pevCreate->spawnflags, SF_MONSTER_HITMONSTERCLIP);

	// CoF: Body Group (Headless, weapon variants, etc.)
	if (m_iMonsterBody > 0)
	{
		pevCreate->body = m_iMonsterBody;
	}

	// CoF: Item Scripts (Requires m_iszScript support in CBaseEntity)
	if (!FStringNull(m_iszKeyScript))
	{
		CBaseEntity *pEntity = CBaseEntity::Instance(pent);
		if (pEntity)
		{
			// TODO: Uncomment if/when you add m_iszScript to CBaseEntity
			// pEntity->m_iszScript = m_iszKeyScript;
		}
	}

	// --- Spawn ---
	DispatchSpawn(ENT(pevCreate));
	pevCreate->owner = edict();

	// --- CoF: Flicker Appearing Effect ---
	if (pev->spawnflags & SF_MONSTERMAKER_FLICKER)
	{
		CBaseMonster *pMon = (CBaseMonster *)CBaseEntity::Instance(pent);
		if (pMon)
		{
			// TODO: Uncomment if/when you add StartFlickerEffect to CBaseMonster
			// pMon->StartFlickerEffect();
		}
	}

	if (!FStringNull(pev->netname))
		pevCreate->targetname = pev->netname;

	m_cLiveChildren++;
	m_cNumMonsters--;

	if (m_cNumMonsters == 0)
	{
		SetThink(NULL);
		SetUse(NULL);
	}
}

void CMonsterMaker::CyclicUse(CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value)
{
	CallTryMakeMonster();
}

void CMonsterMaker::ToggleUse(CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value)
{
	if (!ShouldToggle(useType, m_fActive))
		return;

	if (m_fActive)
	{
		m_fActive = FALSE;
		SetThink(NULL);
	}
	else
	{
		m_fActive = TRUE;
		SetThink(&CMonsterMaker::MakerThink);
		CallTryMakeMonster(); // CoF fires immediately on Toggle ON
	}
}

void CMonsterMaker::MakerThink(void)
{
	pev->nextthink = gpGlobals->time + m_flDelay;
	TryMakeMonster();
}

void CMonsterMaker::DeathNotice(entvars_t *pevChild)
{
	m_cLiveChildren--;
	if (!m_fFadeChildren)
		pevChild->owner = NULL;
}