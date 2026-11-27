# RUN_01 → RUN_02 Integration Contract — Form-Based Skill & Loadout System

Status: delivered and PIE-verified on 2026-11-27 (branch `f001/form-based-skill-system`, owner-approved substitute for `feature/form-based-skill`). Evidence: `Docs/PROGRESS_FORM_SKILL.md`.
RUN_02 (Character Workbench) must consume only the public functions/events below; no raw property writes except where marked "config flag".

## 1. Where things live (actual asset paths)

| Role | Asset |
|---|---|
| Owner actor (persists across character respawn) | `/Game/ThirdPerson/Blueprints/Playable/BP_PlayableCharacterManager` (placed in persistent gameplay map **`/Game/Menu`**, actor `BP_PlayableCharacterManager_C_2`; Menu streams Work/Work2) |
| Skill tree / ownership adapter | component `SkillTreeComponent` : `/Game/Characters/LacHong/Mesh/System/FormSkill/Components/BP_SkillTreeComponent` |
| 4-slot loadout | component `SkillLoadoutComponent` : `.../FormSkill/Components/BP_SkillLoadoutComponent` |
| Forms + activation + cooldowns | component `FormSkillComponent` : `.../FormSkill/Components/BP_FormSkillComponent` |
| Executor (TEST/PLACEHOLDER, timed, no damage) | component `SkillExecutorComponent` : `.../FormSkill/Components/BP_SkillExecutorComponent` |
| Gameplay UI + input handling | component `FormSkillUIComponent` : `.../FormSkill/Components/BP_FormSkillUIComponent` |
| Skill data class / catalog class | `.../FormSkill/Data/PDA_FormSkillData`, `.../FormSkill/Data/PDA_FormSkillCatalog` |
| Canonical catalog instance | `.../FormSkill/Data/DA_FormSkillCatalog` (20 entries) → `.../FormSkill/Data/Skills/DA_FS_*` |
| Canonical tree for real skills (unchanged, existing) | `/Game/Characters/LacHong/Mesh/System/Stats/BP_ProgressionSystem` (`AllSkill`, `ActivatedSkill`, `Current Skill Point`, `ActivateSkill`) on the same manager |
| Input | `.../FormSkill/Input/IA_SwitchForm` (X), `IA_UseSkill` (G), `IA_FormSkillTree` (K), `IMC_FormSkill` (priority 1, added at runtime by UI component) |
| Input forwarder | `/Game/ThirdPerson/Blueprints/BP_ThirdPersonPlayerController` → function `FS_ForwardFormSkillInput(ActionIndex)` (0 switch, 1 use, 2 tree) on **Started** |
| HUD / Skill Tree widgets | `.../FormSkill/UI/WBP_FormSkillBar`, `WBP_FormSkillTree`, `WBP_FormSkillTreeRow` |
| Save field | `/Game/Characters/LacHong/Mesh/System/Dialogue/Quest/QuestDetails/MySaveData` → `FormSkillLoadout` (Name array, 4) |
| Automated verification (test-only) | `.../FormSkill/Test/BP_FormSkillTestRunner` (drop into `/Game/Menu` temporarily, PIE, read `[FSTEST]` log lines; do not save the map) |

PIE object paths (observed): `/Game/UEDPIE_0_Menu.Menu:PersistentLevel.BP_PlayableCharacterManager_C_2.<ComponentName>`. Prefer resolving at runtime via `GetActorOfClass(BP_PlayableCharacterManager)` on the PIE world, then `GetComponentByClass`.

## 2. Data structures (as implemented)

Enum/struct authoring is not supported by the editor bridge (see progress D4), so equivalents are used:

| Spec item | Implementation |
|---|---|
| E_CharacterForm | existing `E_FormChange` stored as **byte**: Avian=1 (Form_01, default), Elephant=2, Rooster=3, Horse=4. Quan=0 is **not** a form. Form index 0–3 ↔ `FormSkillComponent.FormOrder=[1,2,3,4]`, names in `FormDisplayNames` |
| E_SkillCategory | Name `Active` / `Passive` (`PDA_FormSkillData.SkillCategory`) |
| Failure reason | Name codes: `None` (success), `NotInitialized`, `InvalidSlot`, `InvalidForm`, `SkillNotFound`, `SkillNotUnlocked`, `WrongForm`, `InvalidSkillCategory`, `InCombat`, `SkillExecuting`, `FormTransitionInProgress`, `OnCooldown`, `EmptySlot`, `InactiveSlot`, `NoChange`, `AlreadyUnlocked`, `PrerequisiteMissing`, `NotEnoughSkillPoints`, `UnlockInProgress`, `NoExecutor`, `ExecutorRejected`, (UI only) `NotEquipped` |
| ST_SkillData | `PDA_FormSkillData` fields: `SkillID` (Name, stable), `SkillName` (Text), `Description` (Text), `Icon` (Texture2D), `RequiredForm` (byte), `SkillCategory` (Name), `bUseCanonicalTree` (bool), `TreeSkillEnum` (byte E_SkillName, 255 = none), `TestUnlockCost` (int), `TestPrerequisiteSkillIDs` (Name[]), `Cooldown` (float s), `ExecutionDuration` (float s), `SkillMontage` (AnimMontage, unset), `SkillExecutorID` (Name, `Placeholder`), `bIsTestPlaceholder`, `bExecutionIsPlaceholder`, `DesignNotes` |
| Unlock cost/prereqs for real skills | read live from `BP_ProgressionSystem.AllSkill[TreeSkillEnum]` (canonical; not duplicated in DA) |
| ST_SkillSlot | `SkillLoadoutComponent.GetSkillSlot(SlotIndex) → AssignedForm, EquippedSkillID, Valid`; storage `EquippedSkillIDs` (Name[4], `None` = empty) |
| ST_SkillRuntimeData | `FormSkillComponent`: `CooldownEndTimes` (Map String(SkillID)→game-time seconds), `bIsExecuting`, `ExecutingSkillID`, `CurrentActivationID` |
| ST_SkillTreeRuntimeData | points = `BP_ProgressionSystem.Current Skill Point`; ownership = `ActivatedSkill` (real) + `SkillTreeComponent.TestUnlockedSkillIDs` (test placeholders only, not saved) |

SkillIDs: real — `Invisible`(Quan), `ThrustStrike`, `GrandBlade`, `EmpoweredEdge`, `Flash`, `CounterAttack`, `AirboneStrike`, `SacredGround`, `SwirlSlash`, `LightWave`, `MeteorDive`, `RapidFlurry`, `WingsOfBlades` (Avian). Test-only — `TEST_Elephant_A/B` (B requires A), `TEST_Rooster_A/B`, `TEST_Horse_A/B`, `TEST_Avian_Passive`.

## 3. Public API

All functions are impure Blueprint functions (call with exec). Validation functions (`Can*`, `Is*`, `Get*`) do not mutate state.

### BP_SkillTreeComponent
- `GetAllRegisteredSkills() → Skills: PDA_FormSkillData[]` (full catalog, all 4 forms incl. locked + Quan + test)
- `GetSkillDataByID(SkillID) → Data, Found`
- `GetAvailableSkillPoints() → Points`
- `IsSkillUnlocked(SkillID) → Unlocked` (actual ownership)
- `IsSkillEffectivelyUnlocked(SkillID) → Unlocked` — **single choke point used by loadout, activation and UI** (currently == actual ownership)
- `GetUnlockCost(SkillID) → Cost, Found`; `ArePrerequisitesMet(SkillID) → Met`
- `CanUnlockSkill(SkillID) → CanUnlock, Reason, Cost`; `UnlockSkill(SkillID) → Success, Reason` (validates fully, deducts once, reentry-guarded, never equips)
- `GetUnlockedSkillsByForm(Form: byte) → Skills`
- Events: `OnSkillUnlocked(SkillID)`, `OnSkillPointsChanged(AvailablePoints)`, `OnSkillUnlockFailed(SkillID, Reason)`

### BP_SkillLoadoutComponent
- `InitializeSkillLoadout()` (auto, next tick after BeginPlay; restores + validates save object)
- `GetSlotCount()=4`, `GetSlotForm(SlotIndex) → Form, Valid`, `GetSlotForForm(Form) → SlotIndex (-1)`
- `GetSkillSlot(SlotIndex) → AssignedForm, EquippedSkillID, Valid`, `GetEquippedSkill(SlotIndex) → SkillID, HasSkill`, `GetEquippedSkillByForm(Form) → SkillID, HasSkill`, `IsSkillEquipped(SkillID) → Equipped, SlotIndex`
- `GetCompatibleSlots(SkillID) → int[]` (form + Active, ownership ignored)
- `IsSkillCompatibleWithSlot(SlotIndex, SkillID, CheckOwnership) → Compatible, Reason`
- `CheckGameplayStateForLoadoutChange() → Allowed, Reason` (order: SkillExecuting → FormTransitionInProgress → InCombat)
- `CanEquipSkill(SlotIndex, SkillID) → CanEquip, Reason`; `EquipSkill(SlotIndex, SkillID) → Success, Reason` (whole-op validation first; failure keeps old slot; same skill → `NoChange` with no events; replacement emits Unequipped(old) then Equipped(new); never touches cooldowns or points)
- `CanUnequipSkill(SlotIndex)`, `UnequipSkill(SlotIndex) → Success, Reason`
- `ApplyRestoredLoadout(SavedSkillIDs)` (normalizes to 4, clears unknown/locked/incompatible/passive; logs each cleared entry), `WriteLoadoutToSave()`, `GetSaveObject()`
- Config flags: `bPersistToSaveObject` (default **true**), `bAllowLoadoutChangeInCombat` (default **false**, never bypasses execution/transition checks)
- Events: `OnSkillEquipped(SlotIndex, SkillID)`, `OnSkillUnequipped(SlotIndex, SkillID)`, `OnSkillLoadoutChanged()`, `OnSkillEquipFailed(SlotIndex, SkillID, Reason)`

### BP_FormSkillComponent
- `InitializeForms()` (auto), `GetFormCount()=4`, `GetFormByIndex(FormIndex) → Form, Valid`, `GetFormDisplayName(FormIndex)`, `GetCurrentForm() → Form, FormIndex`, `GetNextFormIndex()`
- `CanSwitchForm(TargetFormIndex) → CanSwitch, Reason`; `SwitchForm(TargetFormIndex)`; `SwitchToNextForm()` (01→02→03→04→01; same form = `NoChange`, no event; blocked while executing)
- `GetActiveSkill() → SkillID, Data, Found`
- `CanUseSkill(SlotIndex) → CanUse, Reason, SkillID`; `TryUseSkillBySlot(SlotIndex) → Success, Reason, ActivationID`; `TryUseActiveSkill()` (never auto-switches)
- `GetRemainingCooldown(SkillID)`, `IsSkillOnCooldown(SkillID)`, `StartSkillCooldown(SkillID, Duration)`
- `IsExecutingSkill() → Executing, SkillID, ActivationID`, `IsFormTransitionInProgress()`
- `NotifySkillFinished(ActivationID, Interrupted) → Accepted` (stale/duplicate IDs ignored; synchronous finish during dispatch deferred until after OnSkillActivated)
- `InterruptActiveSkill() → Interrupted` (also called on EndPlay)
- Events (deterministic order on accept: `OnSkillCooldownStarted` → `OnSkillActivated` → … `OnSkillFinished`): `OnFormChanged(NewFormIndex, OldFormIndex, NewForm)`, `OnSkillActivated(SkillID, SlotIndex, ActivationID)`, `OnSkillActivationFailed(SlotIndex, SkillID, Reason)`, `OnSkillFinished(SkillID, ActivationID, Interrupted)`, `OnSkillCooldownStarted(SkillID, Duration)`

### BP_SkillExecutorComponent (placeholder executor contract)
- `ExecuteSkill(SkillID, ActivationID, Data, Requester) → Accepted`; must eventually call `Requester.NotifySkillFinished(ActivationID, false)`; `InterruptSkill(ActivationID) → Interrupted`; `IsRunning() → Running, ActivationID`. A production executor should implement the same three functions.

### BP_FormSkillUIComponent
- `HandleSwitchFormInput()`, `HandleUseSkillInput()`, `ToggleSkillTree()`, `CloseSkillTree()`, `ShowFeedback(Message)`; config `bCreateHUD` (default true).

## 4. Integration points RUN_02 must add (NOT implemented in RUN_01)

1. **Editor-authorized Debug Unlock All** — extend only `BP_SkillTreeComponent.IsSkillEffectivelyUnlocked`: `return IsSkillUnlocked(ID) OR (bDebugUnlockOverride AND IsDebugAuthorized())`. Never call `UnlockSkill`, never touch `ActivatedSkill`/points. `IsDebugAuthorized` must reject packaged builds (`IsPackagedForDistribution`) and non-PIE worlds. Blueprint-only cannot strip the function from shipping code; if stronger isolation is required, propose a minimal editor-only bridge (needs owner approval). While debug is active set `SkillLoadoutComponent.bPersistToSaveObject=false`. **Revoke** (off/detach/close/EndPIE): clear override, then call `ApplyRestoredLoadout(GetEquippedSkillIDs)` — it already removes any equipment no longer owned — then restore `bPersistToSaveObject=true` only if the session never wrote debug state.
2. **Runtime loadout editing** — call `CanEquipSkill`/`EquipSkill`/`UnequipSkill` on the PIE instance; inactive-form slots are allowed; never write `EquippedSkillIDs` directly. Optional combat-equip = set `bAllowLoadoutChangeInCombat` (debug-only, default off).
3. **Skill configuration overrides** — `Cooldown`/`ExecutionDuration` are read from the `PDA_FormSkillData` asset at activation time; cooldown end time is fixed when started, so edits apply to future activations. PIE does not duplicate DataAssets: editing a DA during PIE edits the editor asset in memory. For runtime-only overrides RUN_02 should add an override map on `FormSkillComponent` consulted in `TryUseSkillBySlot` (small change), and use editor authoring (set + save asset) for persistent changes. Do not change data of the currently executing skill until `OnSkillFinished`.
4. **Telemetry/state** — bind the events above; `GetRemainingCooldown` for live cooldown; `IsExecutingSkill` for execution state.

## 5. Known limitations / risks
- All execution is placeholder (timer only): no montage, damage, VFX or resource cost (no existing contract for tree skills). Real skills use placeholder `Cooldown=5`, `ExecutionDuration=1`.
- Forms are logical only (no actor/mesh swap); `OnFormChanged` is the hook for visuals. Quan/`Invisible` excluded from the four forms.
- In-combat state uses `BP_PlayableCharacterManager.OnWarField` as proxy (not exercised in tests; semantics unverified).
- HUD refreshes on a 10 Hz timer (no Tick); events are not bound by the HUD.
- Test-only ownership (`TestUnlockedSkillIDs`) is not persisted; only the four loadout IDs are persisted via `MySaveData.FormSkillLoadout`, written to the GameInstance save object and saved to disk only by the existing save flow.
- `ApplyRestoredLoadout` always returns `ClearedCount=0` (cleared entries are logged instead).
- Pre-existing project issues observed: `BP_ThirdPersonPlayerController` raw keys **2**/**6** call `SwitchCharacter` → `SaveData` → write the real save slot; `WBP_BuyingItem`/`WBP_ItemInventory` compile errors raise a modal dialog at PIE start; existing `WBP_SavePointInteract.ActivateSkills` unlocks without validation.
