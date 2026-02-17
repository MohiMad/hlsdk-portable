# Junior Engineer Task List — CoF Monster System Recovery

**Prerequisite:** Read `ARCHITECTURE_MONSTER_SPAWNING.md` first.  
**Tool:** Ghidra with hl.dll + hl.pdb loaded (GhidraMCP for scripted queries)

---

## Task 1: Map Entity Extraction ⭐ HIGH PRIORITY

**Goal:** Extract entity data from CoF map BSPs to build a per-map monster catalog.

**Context:** The DLL doesn't hard-code which monsters appear on which maps — that's entirely configured in the map files via entity placement. We need to extract this data to complete the picture.

**Steps:**
1. Locate the CoF map BSP files (in `cryoffear/maps/`)
2. Install a BSP entity extraction tool:
   - `bspinfo` (from HLSDK utils)
   - `entspy` (GUI-based, Windows)
   - Or write a simple Python script — BSP entity lumps are plaintext
3. For each map file, extract the entity lump
4. Search for entities with classname:
   - `monstermaker` → note `monstertype` and `monstercount` keyvalues
   - `cof_monster_random_spawn` → note `targetname`
   - `cof_randomtimedspawner` → note `target` (monster type) and `message` (spawn point group)
5. Cross-reference with `info_target` entities sharing the same targetnames

**Deliverable:** A CSV or JSON file mapping:
```
map_name, spawn_system, monster_type, spawn_location_x, spawn_location_y, spawn_location_z, max_alive, total_budget
```

**Estimated time:** 4-6 hours

---

## Task 2: Reverse Engineer CFlier (monster_nerd) ⭐ HIGH PRIORITY

**Goal:** Recover the original `CFlier` class that the source code's `CFlygare` was supposed to replace.

**Context:** The source code defines `CFlygare` as a basic ground monster for `monster_nerd`, but the original binary uses `CFlier` — a potentially flying monster class. This is a critical divergence.

**Steps:**
1. In Ghidra, go to the CFlier constructor at `0x1004ce00`
2. Read the vtable pointer assigned in the constructor (`*(undefined ***)this = &_vftable_;`)
3. Navigate to the vtable data and list all virtual method pointers
4. For each vtable entry, decompile the function and identify:
   - `Spawn()` — model, hull size, health, movetype (MOVETYPE_FLY?)
   - `HandleAnimEvent()` — attack types, damage values
   - `GetSchedule()` — AI behavior logic
   - `SetYawSpeed()` — rotation speed
   - `Classify()` — classification
   - Any flight-specific methods (Fly, ProbeZ, MoveExecute, etc.)
5. Compare each method with the source code's `CFlygare` class in `Nerd.cpp`

**Key Questions to Answer:**
- Does CFlier use `MOVETYPE_FLY` or `MOVETYPE_STEP`?
- Does CFlier inherit from `CFlyingMonster` or `CBaseMonster`?
- What attack types does it have (melee, ranged, dive)?
- What sounds does it use?

**Deliverable:** A documented C++ header file `CFlier.h` with:
- Class declaration
- All virtual method signatures
- Behavioral notes as comments

**Estimated time:** 6-8 hours

---

## Task 3: Document GoreCalculation Bitflags ⭐ MEDIUM PRIORITY

**Goal:** Create a complete header file for the dismemberment system.

**Context:** `GoreCalculation` at `0x100a9260` implements a gore/dismemberment system for `monster_slower` and `monster_zombie`. It uses bitflags at object offset `0x20c` to track which body parts have been severed.

**Steps:**
1. Decompile `GoreCalculation` at `0x100a9260` (already partially done — see architecture doc)
2. Create a mapping from hitgroup IDs (switch case values) to gore flags:
   - Case 1 → Head (hitgroup 1)
   - Case 10-13 → Arms (hitgroups 10-13)
   - Case 14-17 → Legs (hitgroups 14-17)
   - Case 18-19 → Hands (hitgroups 18-19)
3. Document the cascading rules (e.g., upper arm loss implies lower arm loss)
4. Search for xrefs TO `GoreCalculation` to find which functions call it (likely `TraceAttack` or `TakeDamage`)
5. Search for reads of offset `0x20c` to find where gore flags affect rendering (bodygroup changes, gib spawning)

**Deliverable:** Create `dlls/gore_flags.h`:
```cpp
// Gore/Dismemberment Flag System
// Applies to: monster_slower, monster_zombie
// Storage: CBaseMonster offset 0x20c (uint32 bitfield)

enum GoreFlags {
    GOREFLAG_LOST_HEAD            = 0x001,
    GOREFLAG_LOST_LEFTHAND        = 0x002,
    GOREFLAG_LOST_RIGHTHAND       = 0x004,
    GOREFLAG_LOST_LOWER_LEFTARM   = 0x008,
    GOREFLAG_LOST_UPPER_LEFTARM   = 0x010,
    GOREFLAG_LOST_LOWER_RIGHTARM  = 0x020,
    GOREFLAG_LOST_UPPER_RIGHTARM  = 0x040,
    GOREFLAG_LOST_LOWER_LEFTLEG   = 0x080,
    GOREFLAG_LOST_UPPER_LEFTLEG   = 0x100,
    GOREFLAG_LOST_LOWER_RIGHTLEG  = 0x200,
    GOREFLAG_LOST_UPPER_RIGHTLEG  = 0x400,
};

// Hitgroup → GoreFlag mapping
// Hitgroup 1  → GOREFLAG_LOST_HEAD
// Hitgroup 10 → GOREFLAG_LOST_LOWER_LEFTARM (cascades: +LEFTHAND)
// Hitgroup 11 → GOREFLAG_LOST_UPPER_LEFTARM (cascades: +LOWER_LEFTARM, +LEFTHAND)
// ... etc
```

**Estimated time:** 2-3 hours

---

## Task 4: Reverse Engineer Boss AI State Machines ⭐ MEDIUM PRIORITY

**Goal:** Document the 4 boss monster behavior systems.

**Context:** CoF has 4 boss types with unique AI. These are the most complex monsters in the binary and need architectural documentation, not line-by-line translation.

**Steps (per boss):**

### 4a. CChainsawBoss (start here — likely simplest)
- Constructor: `0x10029c10`
- Entity factory: `monster_bosschainsaw` @ `0x100283e0`
- Find and decompile: Spawn, HandleAnimEvent, GetSchedule, TakeDamage
- Look for: health thresholds, phase changes, special attacks
- Helper: `BossDamageCheck` @ `0x10014910`

### 4b. CDoctorBoss
- Constructor: `0x100327c0`
- Entity factory: `monster_doctorboss` @ `0x1002f6e0`
- Also has: `CDoctorBossShoot` @ `0x10032d10` (ranged attack entity)
- Related: `cof_doctorshoot` @ `0x10032840`, `cof_doctorweaponset` @ `0x100c3fc0`

### 4c. CRoofBoss
- Constructor: `0x1007f920`
- Entity factory: `monster_roofboss` @ `0x1007e5c0`
- Also has: `CRoofBossHead` (head as separate entity), `CInfoRoofBossTarget` (movement targets)
- Helper: `UTIL_FindRoofBossTargetsInSphere` @ `0x1007e310`

### 4d. CSewerboss
- Constructor: `0x10082c60`
- Entity factory: `monster_sewerboss` @ `0x10081fb0`

**For each boss, document:**
1. Health and damage resistance
2. AI states and transitions
3. Special attacks (damage, range, effects)
4. Phase transitions (health thresholds)
5. Associated entities (projectiles, targets, etc.)

**Deliverable:** State machine diagrams (Mermaid or ASCII) for each boss:
```
[IDLE] --spot player--> [CHASE] --in range--> [ATTACK1]
                                              [ATTACK2] (if health < 50%)
       --health < 25%--> [RAGE_PHASE]
```

**Estimated time:** 8-12 hours (all 4 bosses)

---

## Task 5: Document the Flicker Appearing System ⭐ MEDIUM PRIORITY

**Goal:** Understand and document the horror flicker materialization effect.

**Context:** When MonsterMaker spawnflag 0x40 is set, spawned monsters get `m_bIsFlickerAppearing = true`. This creates a horror-style glitch effect where the monster flickers in/out of existence before fully appearing.

**Steps:**
1. In `MakeMonster` at `0x100eda20`, locate the flicker code (near the end, guarded by spawnflag 0x40)
2. Search for `m_bIsFlickerAppearing` across all functions:
   - Use Ghidra string search or search for the field offset
3. Find the think function that drives the flicker (likely alternates `pev->effects` with `EF_NODRAW`)
4. Document:
   - What triggers it (spawnflag 0x40 on monstermaker)
   - Duration (appears to be 0.5 seconds from MakeMonster analysis)
   - Visual mechanism (nodraw toggling? renderamt? model switching?)
   - When it ends (m_flFlickerAppearTime reached)
5. Check if any monsters override this behavior

**Deliverable:** Technical spec document for the flicker system with:
- Trigger conditions
- Timing diagram
- Visual effect implementation
- Related field offsets

**Estimated time:** 3-4 hours

---

## Task 6: Catalog All 50+ Monster Classes ⭐ LOW PRIORITY

**Goal:** Build a complete monster registry from the binary.

**Context:** The source code only has 8 monsters. The binary has 50+. We need to catalog them all.

**Steps:**
1. For each entity in the monster roster table (see architecture doc), use Ghidra to:
   - Navigate to the entity factory function
   - Identify the GetClassPtr template parameter (the C++ class name)
   - Decompile the Spawn method to extract: model path, hull size, health, movetype
2. Categorize each monster by:
   - Movement type: ground (MOVETYPE_STEP), flying (MOVETYPE_FLY), crawling, stuck
   - Attack type: melee, ranged, suicide, special
   - Health tier: weak (<50), medium (50-150), strong (150-300), boss (300+)
3. Note any unique behaviors (custom schedules, special attacks, AI overrides)

**Start with these high-interest monsters:**
- `monster_krypande` (0x10069c80) — "krypande" is Swedish for "crawling"
- `monster_spitter` (0x1008af80) — ranged attacker
- `monster_sawrunner` (0x10081190) — iconic CoF monster
- `monster_twitcher` variants (4 types at 0x1009c4f0+)
- `monster_custom` (0x10068460) — configurable monster

**Deliverable:** `docs/MONSTER_CATALOG.json`:
```json
[
  {
    "entity": "monster_slower",
    "class": "CSlower",
    "model": "models/slower.mdl",
    "health": 100,
    "hull": [-12, -12, 0, 12, 12, 72],
    "movetype": "MOVETYPE_STEP",
    "attack_type": "melee",
    "damage": 20,
    "special": ["gore_system"],
    "address": "0x10088db0"
  }
]
```

**Estimated time:** 12-16 hours (all monsters)

---

## Task 7: Source ↔ Binary Divergence Report ⭐ LOW PRIORITY

**Goal:** Catalog all differences between the hlsdk-portable source code and the original binary.

**Context:** The source code is a custom rebuild that diverges from the original in several ways. We need a complete divergence report to guide source code corrections.

**Steps:**
1. For each source file, compare the rebuild's implementation with the binary:

   | Source File | Entity | Focus Areas |
   |---|---|---|
   | `monstermaker.cpp` | `monstermaker` | Missing: m_fSpawnDelay, m_iMonsterBody, flicker, keyscript |
   | `Child.cpp` | `monster_child` | Compare suicide logic, sounds, animations |
   | `Faster.cpp` | `monster_faster` | Compare HP, damage, AI schedules |
   | `Slower.cpp` | `monster_slower` | Compare HP, damage, gore integration |
   | `Taller.cpp` | `monster_taller` | Compare HP, hull size, reach |
   | `Sewmo.cpp` | `monster_sewmo` | Compare HP, missing HandleAnimEvent |
   | `Suicider.cpp` | `monster_suicider` | Compare explosion logic, radius, damage |
   | `Nerd.cpp` | `monster_nerd` | **CRITICAL: CFlygare vs CFlier class mismatch** |

2. For each divergence, classify as:
   - **CRITICAL** — Wrong class, wrong behavior, game-breaking
   - **MAJOR** — Missing feature, wrong values
   - **MINOR** — Missing sound, cosmetic difference

**Deliverable:** `docs/DIVERGENCE_REPORT.md` with a table per source file showing:
```
| Field/Method | Source Value | Binary Value | Severity |
|---|---|---|---|
| Class name | CFlygare | CFlier | CRITICAL |
| Movetype | MOVETYPE_STEP | MOVETYPE_FLY (?) | CRITICAL |
| Health | 100 | TBD | MAJOR |
```

**Estimated time:** 8-10 hours

---

## Priority Order

1. **Task 1** (Map extraction) — Unlocks understanding of per-map monster variety
2. **Task 2** (CFlier) — Fixes the most critical source/binary divergence
3. **Task 3** (Gore flags) — Quick win, self-contained
4. **Task 5** (Flicker system) — Quick win, horror-essential feature
5. **Task 4** (Boss AI) — Complex but valuable
6. **Task 6** (Monster catalog) — Comprehensive but time-consuming
7. **Task 7** (Divergence report) — Depends on tasks 2 and 6

---

## Notes for Junior Engineer

- **Don't decompile entire functions unless you need to.** Focus on understanding the *architecture* — what calls what, what data flows where.
- **Use `search_functions_by_name` and `get_xrefs_to`** to navigate the binary quickly.
- **The PDB gives you constructor names** but NOT virtual method names. You must trace through vtables to find Spawn, HandleAnimEvent, etc.
- **`_padding_` in Ghidra output** refers to the entity's `entvars_s` (pev) pointer at offset 0x4 of the class. Fields like `_padding_ + 0x8` = `pev->origin`, `_padding_ + 0x50` = `pev->angles`.
- **When you see `strstr()`** — Ghidra sometimes fails to show the arguments. Check the assembly (push instructions before the call) to find what strings are being compared.
- **All addresses are relative to image base `0x10000000`.**

---
## Architectural Recovery Complete

I analyzed Cry of Fear's hl.dll (8,221 functions, PDB loaded) using GhidraMCP alongside the hlsdk-portable source code rebuild, and recovered the complete monster spawning architecture.

**Key Findings:**

1. **Three spawning systems** work together — `CMonsterMaker` (standard HL, CoF-modified with flicker-appearing, spawn delay, body groups, keyscript), `CCofMonsterRandomSpawn` (one-shot random pool via `DoSpawnStuff` at `0x100c6d00`), and `CCoFRandomTimedSpawner` (respawn-on-death via `SpawnMonster` at `0x100cd790`).

2. **Monster selection is entirely map-driven** — there are NO per-map monster lists hard-coded in the DLL. Maps place template entities that define WHERE and WHAT to spawn; the DLL provides the spawning mechanics.

3. **50+ monster types exist in the binary** vs only 8 in the source code rebuild. Critical divergence: `monster_nerd` maps to `CFlier` in the original binary but `CFlygare` in the source. Binary-only features include the gore/dismemberment system (`GoreCalculation` with 11 body-part bitflags), flicker-appearing horror effect, 4 boss AI systems (`CChainsawBoss`, `CDoctorBoss`, `CRoofBoss`, `CSewerboss`), and unique monsters like `monster_krypande` (crawling), `monster_spitter` (ranged), and 4 twitcher variants.

**Deliverables created:**
- `docs/ARCHITECTURE_MONSTER_SPAWNING.md` — Complete architectural recovery with spawn chain diagrams, algorithms, monster roster, gore flag table, and heavy function inventory
- `docs/JUNIOR_TASKS.md` — 7 prioritized tasks with step-by-step instructions, Ghidra addresses, key questions, deliverable specs, and time estimates
