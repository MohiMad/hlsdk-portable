# Cry of Fear — Monster Spawning Architecture Recovery

**Author:** Lead Reverse Engineer  
**Date:** 2026-02-16  
**Binary:** hl.dll (Cry of Fear 1.55, server-side logic)  
**Tools:** GhidraMCP with PDB symbols loaded  

---

## 1. Overview

The monster spawning system in Cry of Fear uses **three complementary mechanisms**, all configured via map entity data. The DLL provides the spawning *mechanics* while maps provide the *configuration*. **Monster selection is entirely map-driven — there are no per-map monster lists hard-coded in the DLL.**

### Three Spawning Systems

| System | Entity Name | Class | Purpose |
|--------|-------------|-------|---------|
| MonsterMaker | `monstermaker` | `CMonsterMaker` | Standard HL spawner, CoF-modified |
| Random Spawn | `cof_monster_random_spawn` | `CCofMonsterRandomSpawn` | One-shot random pool spawner |
| Timed Spawner | `cof_randomtimedspawner` | `CCoFRandomTimedSpawner` | Respawning on death |

---

## 2. System A: CMonsterMaker (Standard HL, CoF-Modified)

### Spawn Chain

```
CallTryMakeMonster (0x100ede90)
  └─ sets m_fActive = 1
  └─ TryMakeMonster (0x100ed7b0)
       ├─ Check: live children < max children
       ├─ Find ground via TraceLine (4096 units down)
       ├─ Check: no blocking entities in spawn zone
       ├─ If m_fSpawnDelay > 0:
       │    └─ FireTargets, set MakeMonsterThink, schedule delay
       └─ Else:
            └─ MakeMonster (0x100eda20)
                 ├─ CREATE_NAMED_ENTITY(m_iszMonsterClassname)
                 ├─ Set origin, angles from maker entity
                 ├─ Set spawnflags (FALL_TO_GROUND | 0x80000000)
                 ├─ CoF: item_key + keyscript handling
                 ├─ CoF: monsterclip flag propagation
                 ├─ CoF: custom model override
                 ├─ DispatchSpawn
                 ├─ Set owner to maker
                 ├─ CoF: m_iClass / m_iPlayerReact assignment
                 ├─ CoF: targetname from netname
                 ├─ CoF: m_iMonsterBody → body group
                 ├─ Decrement counters, disable if exhausted
                 ├─ CoF: FLICKER APPEARING system (spawnflag 0x40)
                 │    └─ m_bIsFlickerAppearing = true
                 │    └─ m_flNextFlickerAppear = now
                 │    └─ m_flFlickerAppearTime = now + 0.5s
                 └─ CoF: conditional PostSpawn via strstr() check
```

### Key Fields (from binary, not all in source)
- `m_iszMonsterClassname` — What to spawn (map-configured)
- `m_cNumMonsters` — Total spawn budget
- `m_iMaxLiveChildren` — Concurrent alive limit
- `m_cLiveChildren` — Current alive count
- `m_flGround` — Cached ground Z
- `m_fSpawnDelay` — CoF: delay before actual spawn
- `m_iMonsterBody` — CoF: bodygroup to set on spawn
- `keyscript` — CoF: script for item_key entities

### CoF-Specific Extension: Flicker Appearing
When spawnflag 0x40 is set, spawned monsters get a horror-style flicker/glitch materialization effect:
- `m_bIsFlickerAppearing` = true
- `m_flFlickerAppearTime` = 0.5 seconds from spawn
- Driven by a think function on the spawned monster

---

## 3. System B: CCofMonsterRandomSpawn (One-Shot Random Pool)

**Entity:** `cof_monster_random_spawn`  
**Core Method:** `DoSpawnStuff` @ `0x100c6d00`

### Algorithm

```
DoSpawnStuff():
  1. Check: field at offset 0x160 <= 0 (trigger condition)
  2. Scan ALL entities (up to maxEntities):
     - Filter: entity.free == 0
     - Filter: entity.takedamage == 66.0 (magic constant)
     - Filter: entity.targetname matches this.targetname
     - Collect up to 30 matching "template" entities
  3. For each template (random order):
     - Pick random index from pool
     - Create monster: classname from template offset 0x1d4
     - Position/angles from template entity
     - If classname contains certain substring → random body (0-2)
     - If spawner has model → override created entity's model
     - If classname contains certain substring → call PostSpawn
     - Mark slot as used (prevent re-pick)
  4. UTIL_Remove(this) — self-destruct
```

### Map Designer Usage Pattern
1. Place multiple "template" entities (e.g., `info_target` with special keyvalues) sharing a targetname
2. Each template defines WHERE to spawn (its origin) and WHAT to spawn (netname/message)
3. Place one `cof_monster_random_spawn` with matching targetname
4. When triggered, random monsters appear at random positions from the pool

---

## 4. System C: CCoFRandomTimedSpawner (Respawning on Death)

**Entity:** `cof_randomtimedspawner`  
**Core Method:** `SpawnMonster` @ `0x100cd790`

### Algorithm

```
SpawnMonster():
  1. Scan ALL entities (up to maxEntities):
     - Filter: entity.free == 0
     - Filter: entity.targetname matches this.pev->message
     - Collect up to 16 matching spawn points
  2. Pick ONE random spawn point from pool
  3. Create entity:
     - Classname from this.pev->target
     - Position/angles from selected spawn point
  4. Store spawned entity reference in pev->euser1
  5. Set think to CheckIfDead
  6. When monster dies → SpawnMonster again (loop)
```

### Key Difference from MonsterMaker
- MonsterMaker: configurable delay, multiple simultaneous, finite budget
- RandomTimedSpawner: one-at-a-time, respawns on death, infinite

---

## 5. Supporting System: CCoFSurvivalMode

**Entity:** `cof_survivalmode`  
**Core Method:** `SurvivalThink` @ `0x100cce60`

This is a **timer/victory condition system**, NOT a spawn system. It:
- Counts time (seconds → minutes → hours)
- Sends `gmsgTimer` HUD message to clients
- Fires `m_sSurvivalTriggerWhenWon` when time expires
- References global `m_iSimonMode` (Simon Says mode variant)
- Stops player MP3 on win

Monster spawning in survival maps is handled by MonsterMaker entities placed in the map.

---

## 6. Monster Roster (Binary Analysis)

### Complete Entity → Class Mapping

| Entity Name | Address | Binary Class | Category |
|---|---|---|---|
| `monster_child` | `0x100652c0` | `CChild` | Suicide |
| `monster_baby` | `0x10064650` | Unknown | Regular |
| `monster_faster` | `0x10045a60` | Unknown | Fast melee |
| `monster_slower` | `0x10088db0` | Unknown | Slow melee |
| `monster_slower3` | `0x1006c480` | Unknown | Slow variant |
| `monster_slowerstuck` | `0x1008a100` | Unknown | Stuck variant |
| `monster_taller` | `0x10096450` | Unknown | Tall melee |
| `monster_sewmo` | `0x1006afb0` | Unknown | Sewer |
| `monster_suicider` | `0x10091040` | Unknown | Explosion |
| `monster_nerd` | `0x1004aa60` | **CFlier** | Flying/special |
| `monster_faceless` | `0x100416d0` | Unknown | Face horror |
| `monster_facelessv` | `0x100424b0` | Unknown | Face variant |
| `monster_krypande` | `0x10069c80` | Unknown | Crawling |
| `monster_spitter` | `0x1008af80` | Unknown | Ranged |
| `monster_stranger` | `0x1008edb0` | Unknown | Story |
| `monster_watro` | `0x100a3360` | Unknown | Water |
| `monster_crab` | `0x1002c850` | Unknown | Crab |
| `monster_crazybitch` | `0x10066130` | Unknown | Crazy |
| `monster_rcrazy` | `0x1007f990` | Unknown | Crazy variant |
| `monster_sawcrazy` | `0x10080640` | Unknown | Saw crazy |
| `monster_sawrunner` | `0x10081190` | Unknown | Saw runner |
| `monster_twitcher` | `0x1009c4f0` | Unknown | Twitcher |
| `monster_twitcher2` | `0x1009d3b0` | Unknown | Twitcher v2 |
| `monster_twitcher3` | `0x1009e270` | Unknown | Twitcher v3 |
| `monster_twitcher4` | `0x1009f130` | Unknown | Twitcher v4 |
| `monster_booksimon` | `0x100858c0` | Unknown | Story/Simon |
| `monster_booksimonsledgehammer` | `0x100244b0` | Unknown | Story/Simon |
| `monster_ruben` | `0x100ec500` | Unknown | Story/Ruben |
| `monster_custom` | `0x10068460` | Unknown | Configurable |
| `monster_bosschainsaw` | `0x100283e0` | `CChainsawBoss` | Boss |
| `monster_doctorboss` | `0x1002f6e0` | `CDoctorBoss` | Boss |
| `monster_roofboss` | `0x1007e5c0` | `CRoofBoss` | Boss |
| `monster_sewerboss` | `0x10081fb0` | `CSewerboss` | Boss |
| `monster_zombie` | `0x10088d90` | Unknown | HL zombie |

### Source ↔ Binary Divergence
| Source | Binary | Issue |
|---|---|---|
| `CFlygare` for `monster_nerd` | `CFlier` for `monster_nerd` | **Class name mismatch** |
| 8 monster types | 50+ monster types | Source is incomplete rebuild |
| No flicker system | Full flicker appearing | Missing CoF feature |
| No spawn delay | `m_fSpawnDelay` | Missing CoF feature |
| No body groups | `m_iMonsterBody` | Missing CoF feature |
| No gore system | `GoreCalculation` | Missing CoF feature |

---

## 7. Special Systems

### GoreCalculation (Dismemberment)
**Address:** `0x100a9260`  
**Applies to:** `monster_slower`, `monster_zombie` only

Bitflag system at object offset `0x20c`:
| Bit | Flag | Body Part |
|---|---|---|
| 0x001 | GOREFLAG_LOST_HEAD | Head |
| 0x002 | GOREFLAG_LOST_LEFTHAND | Left hand |
| 0x004 | GOREFLAG_LOST_RIGHTHAND | Right hand |
| 0x008 | GOREFLAG_LOST_LOWER_LEFTARM | Lower left arm |
| 0x010 | GOREFLAG_LOST_UPPER_LEFTARM | Upper left arm |
| 0x020 | GOREFLAG_LOST_LOWER_RIGHTARM | Lower right arm |
| 0x040 | GOREFLAG_LOST_UPPER_RIGHTARM | Upper right arm |
| 0x080 | GOREFLAG_LOST_LOWER_LEFTLEG | Lower left leg |
| 0x100 | GOREFLAG_LOST_UPPER_LEFTLEG | Upper left leg |
| 0x200 | GOREFLAG_LOST_LOWER_RIGHTLEG | Lower right leg |
| 0x400 | GOREFLAG_LOST_UPPER_RIGHTLEG | Upper right leg |

Cascading rules: losing an upper limb also sets the lower limb flag.

### CCofSimonRandomSpawn
**Constructor:** `0x100d5b10`  
A variant of the random spawn system specific to Simon (story character). Likely used for Simon-specific scripted encounters.

---

## 8. Structurally Heavy Functions

| Function | Address | Complexity Source |
|---|---|---|
| `CMonsterMaker::MakeMonster` | `0x100eda20` | 8+ conditional branches, CoF extensions |
| `CCofMonsterRandomSpawn::DoSpawnStuff` | `0x100c6d00` | Full entity scan, 3 strstr checks, random selection |
| `CBaseMonster::GoreCalculation` | `0x100a9260` | 13-case switch, bitflag cascades |
| `CMonsterMaker::TryMakeMonster` | `0x100ed7b0` | Ground trace, blocking, delay branching |
| `CCoFSurvivalMode::SurvivalThink` | `0x100cce60` | Timer + message + win condition |
| Boss HandleAnimEvent × 4 | Various | Multi-phase boss AI (unexplored) |
