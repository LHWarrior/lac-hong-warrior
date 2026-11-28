# RUN_02 — Character Workbench & Balancing Toolset — Progress

**Spec:** `Docs/IMPLEMENTATION_SPEC.md` v3.1 §4–§11 (RUN_02 scope only). RUN_01 contract: `Docs/RUN01_INTEGRATION_CONTRACT.md`.
**Expected branch:** `feature/character-workbench` — **actual outer repo branch:** `f002/character_workbench` (D:\lac-hong-warrior). Owner approved 2026-11-28. Inner HTLH `.git` (feat/001-gd-balance-toolset) ignored, as in RUN_01.
**Current milestone:** M7 integration testing — P0 vertical slice built, compiled and PIE-verified (see §4). Not committed.
**Last updated:** 2026-11-28 (end-of-session checkpoint)

## 1. Next executable task
Close the remaining P0 test gaps in §4 ((a) PIE clicks + docking: DONE 2026-11-28, see note under §4): (b) record a gameplay-driven stamina change (needs a target with non-zero `Stamina Cost by Action` / `TotalRecoverTime`, e.g. BP_LH18 — reaching it calls `SwitchCharacter`, which writes the real save, so back up `SaveData.sav` first); (c) re-run RUN_01 `BP_FormSkillTestRunner` for regression.

## 2. Milestone status
| Milestone | Status | Evidence |
|---|---|---|
| M0 inspection + capability | DONE | §5, §6 |
| Gameplay integration (owner Q1 "Wire DT, keep BP values") | DONE, PIE-verified | Cobra row loaded at BeginPlay, HP 5250 unchanged; after saving Cobra vit 5500 → next PIE MaxHP 5775 |
| M1 dockable EUW, layout, selection, PIE lifecycle | DONE (docking by drag not exercised) | tab opens as native nomad tab; Editor Preview / PIE Live / Post-PIE Review screenshots; open-mid-PIE attach |
| M2 stats inspector + runtime editing | DONE | Cobra base 6000 + 10 pts → MaxHP 9000 (canonical); HP 1000; Quan HUD bar ~57% after HP 300/525 |
| M3 DataTable authoring | DONE | stage→diff→save→readback, unrelated fields/rows intact, conflict detection, restored |
| M4 skill library/inspector/editor/debug unlock | DONE | 20 skills; details; deferred apply; save TEST_Horse_B 7.5 s used next PIE; restored |
| M5 four-form loadout | DONE | 4 forms equipped via debug; passive/wrong-form rejected; activation/cooldown rules intact |
| M6 telemetry + post-PIE retention | DONE (stamina gameplay-driven change not shown) | HP graph from Heal() 300→525; 1150 samples retained after PIE |
| M7 integration/regression | PARTIAL | §4 |
| M8 P1 polish | DEFERRED | — |

## 3. Public APIs added (for gameplay/editor callers)
- `BP_StatsComponent`: `WB_LoadBaseStatsFromTable()→Loaded`, `WB_SetStatValue(Layer[Base|Points], StatName, Value)→Success,Reason`, `WB_SetCurrentResource(Resource[HP|Stamina], Value)→Success,Reason`, `WB_RecalculateAndClamp()`, `WB_ResetDebugState()`, `WB_CaptureDebugBaseline()`; vars `BaseStatSourceRow`, `bBaseStatLoadedFromTable`.
- `BP_SkillTreeComponent`: `IsDebugAuthorized()→Authorized`, `IsDebugUnlockActive()→Active`, `SetDebugUnlockOverride(Enable, Source)→Success,Reason`; `IsSkillEffectivelyUnlocked` = actual OR active debug override.
- Workbench consumes RUN_01 APIs only: `GetAllRegisteredSkills` (via catalog DA), `IsSkillUnlocked`, `IsSkillEffectivelyUnlocked`, `GetUnlockCost`, `ArePrerequisitesMet`, `EquipSkill`, `UnequipSkill`, `GetSkillSlot`, `GetSlotForForm`, `IsSkillEquipped`, `GetEquippedSkillIDs`, `ApplyRestoredLoadout`, `bPersistToSaveObject` (config flag), `GetCurrentForm`, `GetFormDisplayName`, `GetRemainingCooldown`, `IsExecutingSkill`.

## 4. Acceptance (master A08–A24 + RUN_02 brief §11)
| ID | Criterion | Status | Evidence |
|---|---|---|---|
| A08 | EUW opens, resizes, scrolls; controls work without Blueprint/DataTable editors | PASSED (open/resize/scroll/controls; drag-dock into Level Editor verified; real clicks during PIE verified after bIsEnabledInPIE fix) | `spawn_and_register_tab` opens native nomad tab "EUW Character Workbench"; real Slate clicks in editor mode: nav, form filter, library item, Row select, Stage, Save to DataTable (t1) |
| A09 | Stats/source rows before PIE; unavailable runtime fields labelled | PASSED (with limitation) | Source LH/Cobra rows shown; Calculated/Current labelled "PIE only" (canonical calc needs a live component — see §7) |
| A10 | Correct PIE target; open mid-PIE; target switching; no cross-world writes | PASSED | default possessed BP_Quan_C_0; reopened tab during PIE → attached; switched to BP_Cobra_C_1 and back (debug revoked/re-enabled on switch); writes only through PIE-world component refs |
| A11 | Runtime base + invested points recalc actual gameplay; HUD | PASSED | Cobra Working vit 6000, Invested 10 → BaseStat 6000, PointStat 10, MaxStat.Vitality 9000 (canonical RecalculateStats). Player HUD health bar ≈57% after HP 300/525 (screenshot main1.png) |
| A12 | HP/Stamina editable via validated API; bounds; reset | PASSED | `WB_SetCurrentResource` HP 1000 / 300, Stamina 1.0 / 0.2 / 0.5 clamped; modifiers N/A (no modifier system in project) |
| A13 | Level/points preview uses real rule, never spends progression | PASSED | Level/Exp/real `Current Stats Point`=0 shown; ActivatedSkill=[], points 0 unchanged after tests |
| A14 | Row edit, diff, explicit save, readback; unrelated fields/rows preserved; conflicts | PASSED; read-only/SCC-locked path NOT TESTED | Cobra vit 5000→5500 staged, diff "Vitality: 5000 -> 5500", saved (file 10:53:06), LH + other fields unchanged, not dirty; external edit (defense 250) → "CONFLICT … Nothing written"; restored to 5000/200 |
| A15 | New PIE uses saved config; staged changes survive PIE stop | PASSED | session after save: Cobra BaseStat 5500, MaxHP 5775; staged counts retained in History |
| A16 | Library lists full catalog across four forms incl. locked | PASSED | 20 entries from DA_FormSkillCatalog (13 real + 7 TEST), form filter buttons, placeholders labelled |
| A17 | Skill details complete; supported edits affect execution and persist | PASSED | details text (ID, name, form, category, unlock source/cost/prereqs, cooldown, duration, executor, montage, icon, placeholder flags, notes, runtime state; unimplemented fields N/A). Runtime apply while executing → deferred, applied after finish, running cooldown kept, next activation 2.0 s. Saved TEST_Horse_B cooldown 7.5 → next PIE cooldown 7.5; restored to 5 |
| A18 | Debug Unlock All default ON, ownership/points unchanged, equip + form rules | PASSED | bDebugActive=True on attach, `bPersistToSaveObject`=False; ThrustStrike/TEST_Elephant_A/TEST_Rooster_A/TEST_Horse_A equipped Slots 1–4; passive → InvalidSkillCategory; Quan skill → WrongForm; actual unlocked False / effective True |
| A19 | Revoke on off/detach/close/PIE end; normal saves unaffected; packaged cannot enable | PASSED (editor); **packaged NOT TESTED** | uncheck mid-PIE → override False, debug-only TEST_Horse_B cleared, re-equip → SkillNotUnlocked; target switch revoked; PIE end → bDebugActive False; `SaveData.sav` SHA-256 20712bea… unchanged after every PIE. Packaged guard = BP-only (IsPackagedForDistribution + `UEDPIE_` level prefix); code is not stripped from shipping |
| A20 | HP graph reflects damage/heal; Stamina graph expenditure/regen | HP PASSED; **Stamina gameplay-driven NOT TESTED** | HP series 300→400→500→525 from gameplay `Heal()`; Stamina series 0.5→1.0→0.2 only from Workbench resource edits (player BP_Quan has TotalRecoverTime 0 → no regen; all `Stamina Cost by Action` = 0) |
| A21 | Recording controls, bounded memory, pause, repeated PIE | PARTIAL | repeated PIE (session 2) clean; buffer cap 1200 in code (overflow not reached in test); Start/Stop/Clear/Pause/window/percent controls built, not individually exercised |
| A22 | Post-PIE final stats/loadout/graphs retained, no stale refs | PASSED | Mode PostPIEReview, Target/Tree refs None, 1150 samples, History "Final stats / Final loadout" lines |
| A23 | Independent actor states; no Stats/Combat/progression regression | PARTIAL | Quan and Cobra edited independently; RUN_01 test runner not re-run |
| A24 | All modified BPs compile and save | PASSED | compile OK, not dirty: BP_StatsComponent, BP_SkillTreeComponent, EUW_CharacterWorkbench, WBP_WB_StatRow, WBP_WB_LineChart, WBP_WB_ListItem |

PIE click bug (owner report 2026-11-28) — FIXED: root cause = `UEditorUtilityWidgetBlueprint::bIsEnabledInPIE` was false (inherited from the duplicated engine EUW). `IsWidgetEnabled()` disables the whole tab content while `GEditor->PlayWorld` exists, so clicks fell through to `SDockingTabStack` (proved with `SlateDebugger.Event.LogInputEvent`). Set `bIsEnabledInPIE=true` on `EUW_CharacterWorkbench` (saved). Verified with real Slate clicks during PIE: nav pages, library item select, Equip ("TEST_Rooster_A -> Slot 3: OK"), target switch to Cobra, typed Working vit 5200 + Apply to Runtime ("Applied 1 change(s)", Cobra BaseStat 5200 / MaxHP 5460). Drag-docking into the Level Editor also verified (test tab docked next to Output Log). Button click method left at engine default (DownAndUp). Earlier PIE tests used an editor-Python harness calling the same functions; those results stand.

## 5. Capability results (2026-11-28)
| Capability | Result |
|---|---|
| `CreateWidgetBlueprint(parent=EditorUtilityWidget)` | creates a plain WidgetBlueprint (not runnable as a tab). `BlueprintTools.create(EditorUtilityWidgetBlueprint)` fails |
| True EUW asset | duplicated engine `/Landmass/.../EUW_ErosionKey`, stripped all widgets/vars/nodes (deps only `/Script/UMG`, `/Script/Blutility`) → base for EUW_CharacterWorkbench; test copies deleted |
| Open as tab | `EditorUtilitySubsystem.spawn_and_register_tab` via editor console `py` (test harness = designer "Run Editor Utility Widget") |
| DSL rules | widget getter `(Variables|<BP>|Get<Widget>)`; events `(event OnClicked(Btn))`; bool vars drop `b`; `write_graph_dsl` does not clear old nodes; nested if/else does not rejoin; impure inline nodes get pruned (bind first); `==` on strings unreliable (use EqualExactly); `None` literal not allowed (omit pin); UWorld is not a BP var type (use Object); ComboBoxString functions not targetable (ListItem buttons used); components cannot be ConstructObject'ed |
| PIE start | pre-existing compile errors (WBP_BuyingItem/WBP_ItemInventory) can raise a modal; owner approved agent sending Enter to the Unreal window |
| EditorAssetLibrary during PIE | refuses to operate (asset "does not exist") → consistent with Workbench "save blocked during PIE" policy |

## 6. M0 findings
- `EUW_StatsEditor` / StatRow do not exist in this branch → Workbench built new.
- `BP_StatsComponent` canonical `RecalculateStats` (verified numerically): MaxHP = Base × (1 + 0.05 × Points); MaxStamina = Base × 1.03 (1 point default); other stats ≈ Base at 1 point. **Discrepancy with GDD** (Vitality 0.03/pt, Stamina 0.03/pt, STR 0.02/pt…). Reported, not changed.
- Base stats were never read from `DT_CharacterStats` (no referencers); now loaded at BeginPlay via the component's existing `Data` map (owner-approved), rows synced first so gameplay did not change.
- BP_Quan (player in /Game/Menu) has no DataTable row (keeps BP defaults: all stats 1, TotalRecoverTime 0 → pre-existing divide-by-zero warning at BeginPlay).
- `DT_CharacterStats` has no import source (no CSV/JSON reimport risk).

## 7. Decisions / deviations
| ID | Decision | Reason |
|---|---|---|
| W1 | Base-stat source = `DT_CharacterStats` via `Data` map; actors without a row keep BP defaults | owner approved ("Wire DT, keep BP values") |
| W2 | Editor Preview Calculated column = "PIE only" | canonical formula is a runtime component function; component cannot be constructed in an editor tool without spawning a level actor; duplicating the formula is forbidden |
| W3 | Layout uses tabs (Stats / Skills / Telemetry / History) in the main area + sidebar + toolbar + status bar instead of fixed right/bottom panels | spec allows tabs for narrow docks; reduces nesting |
| W4 | List items (buttons) instead of combo boxes for targets/rows/skills; 4 fixed buttons for time window | DSL cannot target ComboBoxString functions |
| W5 | DataTable/skill saves blocked during PIE; runtime skill edits write the DataAsset in memory and are reverted at PIE end unless saved | spec default; engine also blocks EditorAssetLibrary in PIE |
| W6 | Checkout required only when revision control is enabled | `CheckoutLoadedAsset` returns false when no SCC is configured |
| W7 | Debug HP set clamps to [1, MaxHP] (cannot kill); no free refill when Max drops (clamp only) | no existing preservation rule |
| W8 | While Workbench debug is active, `bPersistToSaveObject` stays false for the rest of that PIE session | stricter save isolation |
| W9 | Telemetry sampled in the Workbench 10 Hz throttled Tick from the live component (gameplay timestamps); ring buffer 1200 samples | tab must be open for sampling (documented) |
| W10 | `DT_CharacterStats` read-only file attribute cleared (not an LFS lock) | required for saving |

## 8. Modified / created assets
| Asset | Created/Modified | Change | Compile/save |
|---|---|---|---|
| `/Game/Characters/LacHong/Mesh/System/Stats/DT_CharacterStats` | Modified | rows synced to BP templates (LH vit 5000→1000, spAtk 300→200; Cobra str 500→200, spAtk 1000→200); test edits restored | saved, readback OK |
| `/Game/Characters/LacHong/Mesh/System/Stats/BP_StatsComponent` | Modified (additive) | §3 functions/vars; BeginPlay → WB_LoadBaseStatsFromTable → existing RecalculateStats (one exec rewire) | compiled, saved |
| `/Game/Characters/LacHong/Mesh/System/FormSkill/Components/BP_SkillTreeComponent` | Modified | debug authorization + override in IsSkillEffectivelyUnlocked | compiled, saved |
| `/Game/Characters/LacHong/Mesh/System/FormSkill/Data/Skills/DA_FS_TEST_Horse_B` | Re-saved (test) | cooldown 5→7.5→5 (values restored; binary re-serialized) | saved |
| `/Game/Characters/LacHong/Mesh/System/Workbench/EUW_CharacterWorkbench` | Created | the Workbench (true EUW) | compiled, saved |
| `/Game/Characters/LacHong/Mesh/System/Workbench/WBP_WB_StatRow` | Created | stat row (Source/Working/Growth/Invested/Calculated/Current, change highlight) | compiled, saved |
| `/Game/Characters/LacHong/Mesh/System/Workbench/WBP_WB_LineChart` | Created | reusable OnPaint/DrawLines chart (2 series, grid, pre-scaled points) | compiled, saved |
| `/Game/Characters/LacHong/Mesh/System/Workbench/WBP_WB_ListItem` | Created | clickable list item → Workbench.OnListItemClicked | compiled, saved |
| `Workbench/Test/EUW_CapTestA`, `EUW_CapTestB` | Created then DELETED | capability tests | removed |
| Not saved (dependency recompiles only, no content change): `BP_PlayableCharacterManager`, `BP_FormSkillComponent`, `BP_SkillLoadoutComponent` | — | choose "Don't Save" if prompted | — |

## 9. Known limitations / risks
- Real-click path during PIE not verified (viewport mouse capture; release with Shift+F1). Drag-docking not exercised.
- Stamina telemetry from gameplay expenditure/regen not demonstrated (no stamina costs configured; player TotalRecoverTime 0).
- Debug isolation is Blueprint-only; it cannot strip code from packaged builds (guard: IsPackagedForDistribution + PIE level prefix). Stronger isolation needs an approved editor-only C++ bridge.
- No Undo/Redo for DataTable/skill writes (AddDataTableRow/SaveLoadedAsset are not transacted); recovery = Revert before save, or git.
- Skill data only exposes Cooldown/ExecutionDuration as editable (other spec fields not implemented in PDA_FormSkillData → N/A).
- Telemetry samples only while the Workbench tab is open; ticking stops if the tab is closed/hidden.
- GDD growth discrepancy (§6) unresolved — owner/developer decision.
- `EUW_CharacterWorkbench.uasset` is large (~7.7 MB, many generated nodes).

## 10. Session log
| Date | Item | Detail |
|---|---|---|
| 2026-11-28 | Branch base | owner approved `git merge f001/form-based-skill-system` (fast-forward 7e59116). Nothing committed. |
| 2026-11-28 | Pre-existing local edits | 7 modified assets + LH.uproject (MCP plugins) kept per owner |
| 2026-11-28 | Real save | `SaveData.sav` SHA-256 20712beae88f2bc2… verified unchanged after every PIE run |
| 2026-11-28 | Editor | agent launched UE 5.8; loaded `/Game/Menu` in the editor (was `Work`) for PIE tests |
