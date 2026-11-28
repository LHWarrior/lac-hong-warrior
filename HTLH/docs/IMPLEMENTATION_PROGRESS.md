# HTLH — Implementation Progress & Acceptance Tests

Active Run: RUN_02
Expected Branch: feature/character-workbench
Progress File: Docs/PROGRESS_WORKBENCH.md

> Note: actual outer-repo branch is `f002/character_workbench` (D:\lac-hong-warrior); owner approved it on 2026-11-28. RUN_01 (`f001/form-based-skill-system`, commit 7e59116) was fast-forward merged into it with owner approval. RUN_01 evidence: `Docs/PROGRESS_FORM_SKILL.md`.

**Specification:** `Docs/IMPLEMENTATION_SPEC.md` v3.1  
**Execution:** sole Claude Code agent, no Herdr  
**Initial status:** NOT STARTED — this is a template; no project has been inspected or modified by this document's author.  
**Current milestone:** M0 — Project inspection and capability verification  
**Last updated:** pending Agent checkpoint

## 1. Next executable task

Read root `CLAUDE.md` and `Docs/IMPLEMENTATION_SPEC.md`; inspect actual Git status, Unreal version and available editor bridge. Identify existing StatsComponent, EUW_StatsEditor, DataTables, skill architecture and supported asset operations. Perform a safe capability smoke test before modifying production assets. Record results and proceed with M1 or the first unblocked vertical slice.

## 2. Milestones

| ID | Deliverable | Priority | Status | Evidence / next action |
|---|---|---|---|---|
| M0 | Project inspection and editor capability test | P0 | DONE (RUN_01) | `Docs/PROGRESS_FORM_SKILL.md` §2 |
| M1 | Form, Skill Tree, Loadout, Activation and cooldown | P0 | DONE (RUN_01, PIE-verified) | `Docs/PROGRESS_FORM_SKILL.md`; contract `Docs/RUN01_INTEGRATION_CONTRACT.md` |
| M2 | Dockable EUW, target resolution, PIE lifecycle | P0 | NOT STARTED | — |
| M3 | Live stat editing and persistent DataTable authoring | P0 | NOT STARTED | — |
| M4 | Skill library, details, authoring, debug equipment | P0 | NOT STARTED | — |
| M5 | Health/Stamina recording, chart and retained history | P0 | NOT STARTED | — |
| M6 | Integrated verification, persistence and isolation | P0 | NOT STARTED | — |
| M7 | UI polish, expanded analysis | P1 | DEFERRED | Only after P0 stable |
| — | Presets, multi-session compare, CSV, multi-target | P2 | DEFERRED | — |

## 3. Environment and actual asset inventory

Fill with verified facts. Do not assume suggested asset names in the spec exist.

| Item | Actual path / version / capability | Verified by |
|---|---|---|
| Unreal version / project root | TBD | — |
| Git branch and pre-existing modifications | TBD | — |
| Blueprint editor bridge / available commands | TBD | — |
| Create/edit graph and compile | TBD | — |
| UMG/EUW hierarchy editing | TBD | — |
| DataTable update/save/readback | TBD | — |
| PIE launch or inspection | TBD | — |
| Player / Enemy / Boss | TBD | — |
| StatsComponent / stats and invested-point structs | TBD | — |
| Character data / canonical formulas | TBD | — |
| Level progression and resources | TBD | — |
| Combat system and executor | TBD | — |
| Skill tree/catalog/loadout/forms | TBD | — |
| Input/HUD/SaveGame | TBD | — |
| EUW_StatsEditor / StatRow / reflection | TBD | — |

## 4. Modified assets and changes

| Milestone | Asset path | Created / Modified | Change summary | Compile/save result |
|---|---|---|---|---|
| — | — | — | — | — |

## 5. Decisions, deviations and approvals

Record choice, reason, affected assets, reversible or consequential, and approval if required. Document discrepancies with GDD and existing gameplay formulas without silently changing them. Include test-only placeholders and missing production features.

| ID | Decision / deviation | Rationale | Approval or next action |
|---|---|---|---|
| — | — | — | — |

## 6. Acceptance tests (P0)

Status vocabulary: PASSED / FAILED / NOT TESTED / BLOCKED. All tests start NOT TESTED. Add actual evidence (asset path, PIE observation, log, screenshot path, test inputs and observed values). Mark PASSED only after real verification. A compile success does not prove runtime behavior. If an existing dependency is missing, mark its affected requirement BLOCKED with explanation, not PASSED or silently removed.

| ID | Acceptance criterion | Status | Evidence / notes |
|---|---|---|---|
| A01 | Exactly four forms/slots initialize correctly; four switches cycle back; held input does not repeat unexpectedly | NOT TESTED | — |
| A02 | Normal tree unlock validates prerequisites/points; repeated unlock does not deduct twice or auto-equip | NOT TESTED | — |
| A03 | Unlocked compatible active skill equips/replaces/unequips; locked/passive/wrong-form/invalid slot rejected without losing old equipment | NOT TESTED | — |
| A04 | Current form only can activate equipped skill; inactive/empty slot rejected; no auto-switch | NOT TESTED | — |
| A05 | Cooldowns independent per SkillID and persist across form switch/re-equip; rejected activation starts no cooldown | NOT TESTED | — |
| A06 | Rapid input, interruption, stale completion and form transition do not corrupt execution state | NOT TESTED | — |
| A07 | Gameplay HUD/Skill Tree reflects actual state and input actions; existing save integration validated if present | NOT TESTED | — |
| A08 | EUW opens and docks/resizes in editor; controls work without Blueprint graph or manual DataTable editor | PASSED (incl. drag-dock and real clicks during PIE) | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A09 | All registered character stats and source rows displayed before PIE; unavailable runtime fields labeled | PASSED (Calculated = PIE only in Editor Preview) | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A10 | Correct initialized PIE target; opening mid-PIE and switching targets work; no cross-world writes | PASSED | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A11 | Runtime base override and invested points recalculate actual gameplay stats; HUD reflects changes | PASSED | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A12 | Current HP/Stamina and modifiers editable via validated API; valid bounds and reset policy | PASSED (no modifier system → N/A) | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A13 | Level/point preview uses existing rule or labeled test budget, does not spend normal progression | PASSED | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A14 | Source row edit, diff, explicit save and readback; preserves unrelated fields/rows and handles conflicts/save failures | PASSED (read-only/SCC-lock path NOT TESTED) | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A15 | New PIE and asset reload use saved test configuration; staged changes survive stopping PIE | PASSED | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A16 | Library lists complete actual catalog across four forms, including normally locked skills | PASSED | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A17 | Selecting skill shows complete available fields; unavailable labeled; supported edits affect real execution and persist to source | PASSED | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A18 | Debug Unlock All defaults ON for authorized PIE target, ownership/points unchanged; compatible equip works and actual form activation obeys rules | PASSED | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A19 | Debug off/detach/close/end PIE revokes permission and restores/clears invalid equipment; normal saves unaffected; packaged game cannot enable debug | PASSED in editor; packaged NOT TESTED | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A20 | HP graph reflects actual damage/heal; Stamina graph reflects actual expenditure/regen; current/max displayed | HP PASSED; Stamina gameplay-driven NOT TESTED | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A21 | Recording controls, bounded memory, pause and repeated PIE behave correctly | PARTIAL (repeated PIE OK; overflow/pause controls not exercised) | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A22 | Post-PIE final stats/loadout/graphs remain available without stale runtime references; actor destruction/respawn safe | PASSED | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A23 | Independent actor runtime states; no StatsComponent/Combat/progression regression | PARTIAL (RUN_01 runner not re-run) | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |
| A24 | All modified gameplay, UMG and Editor Utility Blueprints compile and save successfully | PASSED (RUN_02 assets) | RUN_02 evidence: Docs/PROGRESS_WORKBENCH.md §4 |

## 7. End-to-end designer smoke test

Use designated test assets/rows or restore verified temporary values. Do not modify real player saves or leave arbitrary production balance changes. Record test data and restore/cleanup outcome.

- [ ] Open and dock Workbench, select player source row.
- [ ] Modify a source base Health value, review diff, save, read back.
- [ ] Start PIE; confirm actual MaxHP reflects saved config.
- [ ] Modify invested points and runtime Health/Stamina; confirm real StatsComponent and HUD change.
- [ ] Select a skill for each form, inspect its details and equip via debug Workbench.
- [ ] Cycle four forms and activate each corresponding skill; verify inactive-slot rejection and cooldown independence.
- [ ] Execute stamina-consuming action and take damage; verify both live graphs against actual values.
- [ ] Edit a supported skill parameter; verify actual gameplay uses new test value without corrupting execution/cooldown.
- [ ] Stage selected persistent change, stop PIE; inspect retained snapshot and graph.
- [ ] Save staged config, run another PIE; verify persistence and cleanup/revoke debug permission.
- [ ] Restore designated test changes where required and verify unaffected normal saves/assets.

### Smoke-test observations

- Test row / actor / skills: TBD
- Source before / after / restored: TBD
- Calculated and runtime actual values: TBD
- Graph / skill activation evidence: TBD
- Save readback / restart evidence: TBD
- Cleanup: TBD

## 8. Compile and test log

| Timestamp | Scope | Operation | Result | Log / screenshot / observation |
|---|---|---|---|---|
| — | — | — | — | — |

## 9. Blockers and pending decisions

| Blocker | Affected P0 IDs | Attempted safe alternatives | Needed action |
|---|---|---|---|
| None assessed yet | — | — | Complete M0 |

## 10. Checkpoint / handoff

Update after each milestone or meaningful blocker; refresh before session ends or context compaction if possible.

- Last verified milestone: none
- Current usable vertical slice: unverified
- Current project compile status: unverified
- Unfinished P0 items: A01–A24 not tested
- P1/P2 deferred: see milestone table
- Uncommitted/unsaved assets and test cleanup: TBD
- RUN_02 checkpoint: see Docs/PROGRESS_WORKBENCH.md §1 (next task) and §4 (evidence).
- Next executable task: complete M0 and record actual capabilities

## 11. Final report (Agent fills in)

- Implemented features and actual asset paths:
- Reused architecture and decisions:
- P0 passed / failed / blocked / not tested:
- Actual compile, PIE and persistence evidence:
- UI evidence (docked tool, charts and skill editor):
- Unresolved GDD discrepancies and risks:
- P1/P2 deferred:
- Exact next task:

Do not declare MVP complete if mandatory items are blocked or untested. Preserve a usable compiling subset and report honestly.
