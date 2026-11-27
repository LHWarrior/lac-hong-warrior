# RUN_01 — Form-Based Skill & Loadout System — Progress

**Spec:** `Docs/IMPLEMENTATION_SPEC.md` v3.1 §2, §3 (RUN_01 scope only; Workbench = RUN_02, not started)
**Expected branch:** `feature/form-based-skill` — **actual outer repo branch:** `f001/form-based-skill-system` (D:\lac-hong-warrior). Owner approved using the current branch on 2026-11-27. The inner HTLH `.git` (branch feat/001-gd-balance-toolset) is ignored per owner.
**Current milestone:** RUN_01 COMPLETE — stable verified checkpoint (all assets compiled + saved; RUN_02 not started)
**Last updated:** 2026-11-27 (final RUN_01 checkpoint)
**Integration contract for RUN_02:** `Docs/RUN01_INTEGRATION_CONTRACT.md`

## 1. Next executable task
RUN_01 is complete. Next (owner decision): review/commit RUN_01 changes, then start RUN_02 by reading `Docs/RUN01_INTEGRATION_CONTRACT.md` §4 (debug-unlock choke point `BP_SkillTreeComponent.IsSkillEffectivelyUnlocked`). Do not start RUN_02 without approval.

## 2. M0 — environment and capability verification (DONE)

| Item | Verified fact | How |
|---|---|---|
| Engine / project | UE 5.8 editor running (PID 20168), project `D:\lac-hong-warrior\HTLH\LH.uproject`, Blueprint-only | tasklist, uproject |
| Editor bridge | UE `ModelContextProtocol` + `EditorToolset` + `AllToolsets` plugins (uncommitted uproject change by owner), HTTP MCP at `127.0.0.1:8000/mcp`; called via scratch client (`list_toolsets`/`describe_toolset`/`call_tool`) | initialize + tools/list |
| BP create / vars / functions / DSL graph write / compile | WORKS on test asset `FormSkill/Test/BP_CapTest` | create, add_variable, add_function_param, write_graph_dsl, read_graph_dsl, compile_blueprint |
| Limits | `add_variable`/`add_function_param`: only bool,int,float,byte,name,string,text,Vector,Rotator,Transform,Vector2D,LinearColor (+ struct/object variants). **No enum-typed vars/params. Map keys = string only. No UserDefinedStruct/Enum create/edit tool.** Function params must exist before `write_graph_dsl`. | error messages |
| DSL read is lossy | `read_graph_dsl` drops nodes (e.g. renders `ToolMenus|Get`) ⇒ **never rewrite existing production graphs with write_graph_dsl**; use new graphs + surgical `create_node`/`connect_pins` only | dump comparison |
| `get_node_type_pins` side effect | Creates a transient node and marks the target BP dirty. Happened once on `BP_ProgressionSystem` (no node left, not saved, disk unchanged). Use only on scratch graphs. | is_dirty / find_nodes |
| DataAsset from BP PDA class | WORKS (`Test/PDA_CapTest`, `Test/DA_CapTest`; set/get properties OK) | DataAssetTools.create, ObjectTools |
| DataTable read | WORKS (`DT_Playable` schema/rows read) | DataTableTools |
| PIE | StartPIE/StopPIE/IsPIERunning tools available — exercised in M1 tests | EditorAppToolset |
| Logs | `LogsToolset.GetLogEntries` readable (used for compile + PIE evidence) | — |
| Pre-existing compile errors (baseline, unrelated) | `WBP_ItemInventory`, `WBP_BuyingItem`: "Could not find a variable named Current Exp in BP_PlayableCharacterManager" | LogBlueprint at editor start |

### Existing project assets reused (actual paths)
- Forms enum: `/Game/Characters/LacHong/Mesh/System/E_FormChange` — values (byte): Quan=0, Avian=1, Elephant=2, Rooster=3, Horse=4.
- Skill enum: `/Game/Characters/LacHong/Mesh/System/Stats/E_SkillName` — 0 Invisible, 1 Thrust Strike, 2 Grand Blade, 3 Empowered Edge, 4 Flash, 5 Counter Attack, 6 Airbone Strike, 7 Sacred Ground, 8 Swirl Slash, 9 Light Wave, 10 Meteor Dive, 11 Rapid Flurry, 12 Wings of Blades (order confirmed by `WBP_SavePointInteract` button→enum mapping).
- Canonical skill tree: `BP_ProgressionSystem` (`.../System/Stats/`, ActorComponent on `BP_PlayableCharacterManager`): `AllSkill` Map<E_SkillName, ST_Skill{Character:E_FormChange, RequireSkillArray, SkillPoint Required}>, `ActivatedSkill` (owned skills), `Current Skill Point`, `ActivateSkill(CanActivate, SkillName, PointRequire)` (AddUnique + deduct), `CheckCanActivateSkill`. Skill points: +1 every 5 levels (`CheckCanLevelUp`). 12 skills Avian, 1 Quan (Invisible).
- Existing save-point skill UI: `/Game/Characters/LacHong/Mesh/System/MainUI/WBP_SavePointInteract` (unlock only) — left untouched.
- SaveGame: `MySaveData` (`.../Dialogue/Quest/QuestDetails/`) with `ST Save Data` (ActivatedSkills, Skill/Stats points, CharIndex…); saved by `BP_PlayableCharacterManager.SaveData` to slot "SaveData"; GameInstance `MyGameInstance.GetSaveData`. No loadout/form field exists.
- Character switching: `BP_PlayableCharacterManager.SwitchCharacter` respawns actors from `DT_Playable` (rows Quan, LH18 only).
- Input: `/Game/Input/IMC_Default` (E,Q,R,C,B,F,J,Tab,LeftShift,LMB,RMB used; keys 0–6 raw key events in `BP_ThirdPersonPlayerController`). Free: X, G, K.
- Stats: `BP_StatsComponent` (CurrentStamina, Stamina Cost by Action, etc.) — no skill resource cost contract for tree skills ⇒ no cost enforced.

## 3. Decisions (owner-approved 2026-11-27 unless marked "agent")

| ID | Decision | Rationale |
|---|---|---|
| D1 | Form_01..04 = Avian, Elephant, Rooster, Horse (E_FormChange 1..4). Default Form_01 = Avian. Quan is not a form; `Invisible` (Quan) is a wrong-form case. | Owner choice; E_FormChange has 5 values vs spec 4 |
| D2 | Form switching is logical state in `BP_FormSkillComponent`; no actor respawn. `OnFormChanged` is the integration point for visuals. | Only Quan/LH18 actors exist |
| D3 | Extended skill data in Blueprint PrimaryDataAsset `PDA_FormSkillData`, one DA per skill. Tree fields (form/prereqs/cost) for the 13 real skills remain canonical in `BP_ProgressionSystem.AllSkill`; ownership in `ActivatedSkill`. Test placeholders (2 per empty form + 1 passive) are labeled test-only DAs with test-only ownership in the tree component. | Owner choice; bridge cannot create/edit structs |
| D4 (agent) | Enum-typed vars impossible via bridge ⇒ forms stored as `byte` E_FormChange values, categories as Name `Active`/`Passive`, failure reasons as Name codes (`InvalidSlot`, `SkillNotFound`, `SkillNotUnlocked`, `WrongForm`, `InvalidSkillCategory`, `InCombat`, `SkillExecuting`, `FormTransitionInProgress`, `OnCooldown`, `EmptySlot`, `NotInitialized`, `NoChange`, …). | Tool limitation; reversible |
| D5 (agent) | Components live on `BP_PlayableCharacterManager` (persists across character respawn, already owns BP_ProgressionSystem). Input forwarded by `BP_ThirdPersonPlayerController` (new nodes only). | Stable owner |
| D6 (agent) | Loadout persistence: additive variable on `MySaveData`, written to the GameInstance save object on change; persisted when the existing flow saves the slot. No new SaveGame. | Avoid editing lossy existing save graphs |

## 4. Modified / created assets
| Asset | Created/Modified | Change | Compile/save |
|---|---|---|---|
| `/Game/Characters/LacHong/Mesh/System/FormSkill/Test/BP_CapTest`, `PDA_CapTest`, `DA_CapTest` | Created then DELETED | M0 capability smoke test | removed |
| `FormSkill/Data/PDA_FormSkillData`, `PDA_FormSkillCatalog`, `DA_FormSkillCatalog`, `Data/Skills/DA_FS_*` (13 real + 7 TEST_) | Created | skill data/catalog (D3) | saved |
| `FormSkill/Components/BP_SkillTreeComponent` | Created | unlock validation/ownership adapter over BP_ProgressionSystem | compiled, saved |
| `FormSkill/Components/BP_SkillLoadoutComponent` | Created | 4 fixed slots, equip/unequip, save-object persistence, restore validation | compiled, saved |
| `FormSkill/Components/BP_FormSkillComponent` | Created | forms, activation lifecycle, ActivationID guard, cooldowns | compiled, saved |
| `FormSkill/Components/BP_SkillExecutorComponent` | Created | PLACEHOLDER timed executor (no damage/VFX) | compiled, saved |
| `FormSkill/Components/BP_FormSkillUIComponent` | Created | adds IMC_FormSkill, creates HUD, input handlers with feedback, Skill Tree toggle | compiled, saved |
| `FormSkill/Input/IA_SwitchForm`, `IA_UseSkill`, `IA_FormSkillTree`, `IMC_FormSkill` (X/G/K) | Created | dedicated mapping context; `IMC_Default` untouched | saved |
| `FormSkill/UI/WBP_FormSkillBar` | Created | 4-slot HUD (form, skill, READY/INACTIVE/CASTING/COOLDOWN/LOCKED/EMPTY, cooldown, active highlight, feedback line); 10 Hz timer refresh | compiled, saved |
| `FormSkill/UI/WBP_FormSkillTree`, `WBP_FormSkillTreeRow` | Created | gameplay Skill Tree: all registered skills, points, lock reason, Unlock/Equip/Unequip via component APIs only, result feedback | compiled, saved |
| `/Game/ThirdPerson/Blueprints/BP_ThirdPersonPlayerController` | Modified (additive) | new function `FS_ForwardFormSkillInput`; EventGraph +6 nodes (3 Enhanced Input events, Started → forward call); node count 153→159; existing nodes untouched. Read-only attribute cleared to save | compiled, saved |
| `FormSkill/Test/BP_FormSkillTestRunner` | Created (test-only) | automated PIE verification actor; placed only temporarily in unsaved level | compiled, saved |
| `/Game/ThirdPerson/Blueprints/Playable/BP_PlayableCharacterManager` | Modified (additive) | +5 components (SkillTree, SkillLoadout, SkillExecutor, FormSkill, FormSkillUI); no graph edits | compiled, saved |
| `/Game/Characters/LacHong/Mesh/System/Dialogue/Quest/QuestDetails/MySaveData` | Modified (additive) | +`FormSkillLoadout` (Name array). File was read-only on disk → cleared read-only attribute (not an LFS lock; no `lockable` in .gitattributes) | compiled, saved |

## 5. Acceptance tests (RUN_01 subset of master A01–A07, A24)
| ID | Criterion | Status | Evidence |
|---|---|---|---|
| A01 | Four forms/slots init; four switches cycle back; held input no repeat | PASSED | Runner A01_* (10 checks); real input: X via Slate key → form 0→1; X held 1.5 s (OS key-down) → exactly one switch 1→2 (Started binding) |
| A02 | Unlock validates prereqs/points; repeat unlock no double deduct, no auto-equip | PASSED | PIE run 3: 14 checks incl. canonical ThrustStrike via BP_ProgressionSystem.ActivateSkill, MeteorDive prereq reject, points 10→9 once |
| A03 | Equip/replace/unequip; locked/passive/wrong-form/invalid slot rejected, old equipment kept | PASSED | PIE run 3: 15 checks |
| A04 | Only current form's equipped skill activates; inactive/empty rejected; no auto-switch | PASSED | PIE run 3: InactiveSlot, EmptySlot, NoAutoSwitch, activation |
| A05 | Cooldowns per SkillID, persist across switch/re-equip; rejected activation no cooldown | PASSED | PIE run 3: 8 checks (remaining 2.0s kept after re-equip; OnCooldown reject didn't restart) |
| A06 | Rapid input, interruption, stale completion, form transition don't corrupt state | PASSED (API level) | PIE run 3: SkillExecuting rejects, interrupt, stale finish ignored (log "Ignored stale/duplicate finish for ActivationID 3"), new activation id 4 |
| A07 | HUD/Skill Tree reflect state + input; save integration validated | PASSED (with limitations) | Runner A07_* (6 checks: save-object write, restore normalize/clear unknown/locked/passive). HUD screenshot: Slot1 Avian [ACTIVE] ThrustStrike LOCKED, Slot2 Elephant INACTIVE, Slot3 EMPTY, Slot4 Horse INACTIVE. K opens/closes tree (`bSkillTreeOpen` true/false); tree shows points 0 → all Unlock disabled, lock reasons; real mouse click Equip on TEST_Rooster_A → loadout slot 3 = TEST_Rooster_A, result "Equip TEST_Rooster_A: OK", HUD updated. G activation via real key: `PLACEHOLDER execute TEST_Elephant_A id=5`, rapid 2nd G rejected. Not exercised via UI: Unlock click with points>0, Passive Equip click (API-verified; button now disabled for Passive). Disk persistence of loadout only via existing save flow (not triggered intentionally) |
| A24 (RUN_01 part) | All modified gameplay/UMG BPs compile and save | PASSED | compile_blueprint OK for all; no FormSkill/Controller/Manager/MySaveData errors in LogBlueprint; `save_assets` = true (39 assets); is_dirty false for all of them |

## 6. Compile / test log
| Time | Scope | Operation | Result |
|---|---|---|---|
| 2026-11-27 | M0 | BP_CapTest DSL write + compile | OK (LogBlueprint compiling, no error) |
| 2026-11-27 | M1 | Compile all FormSkill components + manager | OK, no FormSkill errors in log |
| 2026-11-27 | M1 | PIE run 1 (Work map) | INVALID — Work.umap has no BP_PlayableCharacterManager (gameplay persistent map is `/Game/Menu`, streams Work/Work2) |
| 2026-11-27 | M1 | PIE run 2 (Menu) | 58 pass / 11 fail — root cause: DSL `bind` of pure expression re-evaluates after mutation (ActivationID+1 recomputed ⇒ executor finish treated stale). Fixed with snapshot member vars (PreviousFormIndex, LastFinishedSkillID, TempOldSkillID) |
| 2026-11-27 | M1 | PIE run 3 (Menu) | **69 pass / 0 fail**, no Blueprint runtime errors |
| 2026-11-27 | M1 | PIE run 4 (input/UI, OS key injection) | X/G/K behaviour verified; **INCIDENT: real `SaveData.sav` rewritten at 16:32:00 UTC** by existing controller path (raw keys 2/6 → `SwitchCharacter` → `SaveData`), triggered while injecting OS key events. Restored byte-identical from pre-PIE backup (SHA-256 20712bea… re-verified). Modified copy kept in session scratchpad only. OS key injection abandoned; later runs use Slate in-process keys + mouse, wrapped in save backup/verify |
| 2026-11-27 | M1 | PIE run 5 (UI) | HUD + Skill Tree verified (see A07); save unchanged |
| 2026-11-27 | M1 | PIE run 6 (final regression) | **69 pass / 0 fail**, no runtime errors; save unchanged |

## 7. Blockers / risks
- PIE start shows modal "Blueprint Asset Compilation Errors" due to PRE-EXISTING broken `WBP_BuyingItem`/`WBP_ItemInventory`; blocks MCP game thread until dismissed (dismissed with Enter = continue).
- Many Content files carry a read-only file attribute; saving modified existing assets requires clearing it per file (done only for MySaveData so far).
- DSL pitfall: never reuse a `bind` of a pure expression after mutating its inputs; snapshot into a member var.
- Enum/struct authoring unavailable via bridge (worked around, D4).
- Placeholder skills only: tree skills have no executor/montage/cooldown data in the project ⇒ all execution is test placeholder (timed), not production combat.

## 8. Final checkpoint
- Last verified milestone: RUN_01 (M0 + M1 gameplay vertical slice).
- Compile status: all RUN_01 assets + 3 modified production BPs compile; saved.
- Unsaved in editor (do NOT save): `/Game/Menu` (temporary test runner added then removed — no net change), `BP_ProgressionSystem` (dirty flag from an M0 pin query; no content change). Choose "Don't Save" if prompted.
- Real player save: `Saved/SaveGames/SaveData.sav` = original (SHA-256 20712beae88f2bc2…).
- Not committed (per instructions). Changed files: 3 modified `.uasset` + new folder `Content/Characters/LacHong/Mesh/System/FormSkill/` (38 assets) + docs.
- P1/P2: deferred. RUN_02: not started.
