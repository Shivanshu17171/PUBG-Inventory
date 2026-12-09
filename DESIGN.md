# PUBG Inventory – Design Decisions

Single-player PUBG-style inventory in Unreal Engine 5.6. All logic in C++.

## Work order
1. Build the inventory storing system first: Bag → Armor → Consumables.
2. Only after that, add behaviour to each item class (healing, damage, using items).
   No behaviour is added to item classes before the storing system is done.
3. Weapon storage is in progress (no shooting yet). Save/load, key bindings, GameplayTags, ItemID cleanup: later.
4. Every change is proposed and approved before it is made.

## Status
- Bag: pickup tested and working. Stored in `EquippedBag`, dropped onto the ground, capacity is a decimal,
  only a higher level replaces the equipped bag.
  Pending: bag contents, dropping items that don't fit.
- Armor: stored in `EquippedVest` / `EquippedHelmet`. Swap rule: higher level wins, equal level → higher durability.
  Pending: testing; mesh/icon data on the armor assets (placeholders for now).
- Every inventory event is printed on screen and in the Output Log via `PrintInventoryMessage` (debug; toggle with `bShowDebugMessages`):
  green = picked up / stored, orange = partial pickup, yellow = ignored (not better), cyan = dropped,
  red = failed (no bag, bag full, empty pile, missing data asset).
- Equipment state is read through `HasBag()`, `HasVest()`, `HasHelmet()` (no duplicate bool flags).
- Consumables: stored in the bag as data (`FInventoryItem`: item data + count) in `ItemArray`.
  `StoreItemInBag` checks free weight, stores what fits, destroys the world actor or lowers its count.
  Pending: testing; dropping items from the bag (spawn `WorldItemClass` and set its data).
- Weapons: stored in `EquippedPrimary` / `EquippedSecondary` / `EquippedPistol` / `EquippedMelee`.
  Pending: swap/drop by key.
- Ammo: stored in the bag like consumables (`AAmmo` + `UAmmoData`). Pending: testing.
- Still to store: throwables, then attachments (later).

## Pickup
- Pickup happens on overlap for now.
- Every action is its own function so a key press (F) can call it later.
- Dropped items are placed on the ground in front of the player (ground trace).

## Storage
- Equipment is stored as separate variables in the inventory component: Helmet, Vest, Bag, and one per weapon slot.
- **All attach sockets live on the inventory component**, one per equipment slot: `BagSocket`, `VestSocket`, `HelmetSocket`
  and the four weapon sockets. Items have no socket field, so a placed or spawned item can never have a wrong socket.
- Equipped armor, bag and guns are visible on the character (attached to sockets).
- The attach socket is set on the inventory component, one per slot (see Equipment).
- Only items that go inside the bag are stored in the inventory array, as data (item data asset, count, durability), not as actors. The world actor is destroyed on pickup and spawned again on drop.
- Two separate limits:
  - Weight (bag): total weight = sum of ItemCount × ItemWeight; decides how many items can be picked up.
  - Stack size (slot): how many of one item fit in one slot of `ItemArray`. It only decides how items are split into slots.
- Stackable items fill existing slots up to `ItemStackSize`, then create new slots. `ItemStackSize` 0 = no limit.
- Non-stackable items always have quantity 1 and each gets its own slot.
- Items with weight 0 always fit.

## Weight and capacity
- `ItemWeight` on `UCoreItemData` is the weight of one item (float).
- Weight is a float (decimals allowed, e.g. 0.5 per bullet).
- Weight used = ItemCount × weight per item.
- Only the bag gives capacity. The vest does not add capacity.
- Armor and guns do not count toward bag weight.
- Weight values are **calculated, never stored**: `GetMaxBagWeight()` reads the equipped bag's data
  (`WeightThisBagCanCarry`, 0 with no bag) and `GetCurrentBagWeight()` sums `ItemArray` (count × item weight).
  So they can never go stale when items are added, removed or the bag changes.

## Bag
- Bags have a Level (1, 2, 3).
- A bag on the ground only replaces the equipped bag if its level is higher.
- If the new bag is too small for the current contents, the extra items are dropped on the ground.

## Armor
- Armor has a Level (1, 2, 3).
- Higher level replaces the equipped piece; on equal level, higher durability wins.
- Armor durability absorbs damage 1:1. Example: 100 HP and a 100-durability vest, 100 body damage → vest is used up, HP stays 100.
- Damage only reaches health after the armor is used up.
- The helmet only takes headshot damage; the vest takes body damage.
- Armor at 0 durability is destroyed and removed.
- Durability lives on the armor item (single source of truth). The character no longer keeps copies of armor values.

## Weapons
- Four slots (`EWeaponSlot`): Primary, Secondary, Pistol, Melee (knife).
- Class hierarchy (each type only overrides what differs, mainly `Fire()`):
  - `ABaseWeapon` (abstract): storage only: data, mesh, allowed slots, virtual `Fire()`.
  - `AGunWeapon` (abstract): shared gun logic: magazine, ammo, reload, fire rate.
    - `AAssaultRifle` (full auto), `APistol` (single shot), `ASniperRifle` (single shot + bolt delay), `AShotgun` (pellets with spread).
  - `AMeleeWeapon`: knife, no ammo.
- Data assets follow the same split: `UWeaponData` (damage, range) → `UGunData` (fire rate, recoil, reload time,
  magazine size) → `UShotgunData` (pellet count, spread); `UWeaponData` → `UMeleeData` (swing rate).
  All are assigned to `WeaponItemData`; typed getters (`GetGunData`, `GetShotgunData`, `GetMeleeData`) return null on a wrong type.
- The slot comes from the class (`GetAllowedSlots`), not from a data field: guns → Primary, then Secondary;
  `APistol` → Pistol only; `AMeleeWeapon` → Melee only.
- Weapons are stored as actors (each keeps its own state, e.g. bullets in the magazine), attached to the character.
- Each slot has its own socket, set on the inventory component (`PrimaryWeaponSocket`, `SecondaryWeaponSocket`,
  `PistolSocket`, `MeleeSocket`).
- On overlap the weapon goes into the first free allowed slot. If all are full it stays on the ground
  (no auto-swap on overlap; swapping comes later with a key).
- Two of the same weapon are allowed.
- PUBG Mobile style: a gun in the world starts with a full magazine (`CurrentBulletsInMag` = magazine size at BeginPlay).
- Weapons do not count toward bag weight.
- `OnWeaponChanged(slot, weapon)` fires on equip and on drop (null).
- `Fire()` is empty in every class for now; fire logic is a later step.

## Ammo
- Types (`EAmmoType`): 5.56mm (AR), 7.62mm (sniper), 9mm (pistol), 12 gauge (shotgun). One type per gun.
- `UAmmoData::AmmoType` says what the ammo is; `UGunData::AmmoType` says what a gun uses.
- `AAmmo` is the world pile (`CurrentItemCount` = pile size), stored through `StoreItemInBag`:
  needs a bag, takes what fits by weight, leaves the rest on the ground, stacks by `ItemStackSize`.
- Stack size and weight are set per data asset (no code defaults).

## Health
- Health and armor values stay on the character for now.

## Consumables
- Consumable is the main category; Instant heals (bandage, first aid, med kit) and Slow heals (energy drink, painkiller) are sub-types.
- Each item type gets its own slots in the inventory array, e.g. Bandage ×5 and Energy Drink ×2 are separate slots.
- `UConsumableData` is a child of `UCoreItemData` (shares name, icon, mesh, weight).
- One world actor class for all of them: `AConsumable`. The **data class** decides how it heals:
  - `UPInstantHealData`: heals `TotalHeal` at once (bandage, health kit, med kit).
  - `UPSlowHealData`: heals `TotalHeal` step by step over `HealDuration` seconds (energy drink, painkiller);
    the rate per second is calculated (`TotalHeal / HealDuration`), not stored.
  - `UConsumableData` itself is abstract (cannot be created as an asset).
- Consumables in the bag are data only (the actor is destroyed on pickup), so healing logic lives in the data /
  inventory component, never in an actor subclass. No type enums: differences between items are values
  (later, with the "use item" step: `UseTime`, `MaxHealthPercent`).
- If only part of a pile fits, take what fits and leave the rest on the ground with a reduced count.
- Leftover piles are picked up only when the player overlaps them again (F key later).
- No bag equipped → consumables cannot be picked up (no base capacity).
- When a higher-level bag replaces the equipped one, the contents move into the new bag.
- The pile size comes from `CurrentItemCount` on the world actor.
- Heals take time to use and are cancelled by sprint or jump.
- Bandage and first aid kit heal up to 75% max; med kit heals to 100%.
- Energy drink and painkiller fill a boost meter that heals over time.

## UI
- All UI logic is in C++ (`Source/.../UIs`); Widget Blueprints only hold layout and styling.
  C++ connects to named widgets (BindWidget), e.g. `ArmorPanel`, `HelmetSlot`, `ItemImage`.
- `UInventoryUI` finds the inventory component and passes it to each panel (`InitPanel`).
- Panels (armor, bag items, weapons) each bind only to their own events and update only what changed
  (no full rebuild). They unbind in NativeDestruct.
- Empty slots hide their icon. Armor slots show the current durability number.
- The weapon panel has four fixed slots (`PrimarySlot`, `SecondarySlot`, `PistolSlot`, `MeleeSlot`), updated by
  `OnWeaponChanged`. Each slot shows icon, name, ammo type and "bullets in mag / ammo of that type in the bag"
  (`GetAmmoCountInBag`); the bag count refreshes when an ammo item changes in the bag. Melee hides the ammo texts.
  An empty weapon slot shows only its background (grey box from the Blueprint layout); C++ hides only the content.
  The magazine count updates on equip (no fire/reload yet, so it does not change otherwise).
- The bag item panel builds its rows once, then adds/updates/removes single rows by SlotId (SlotId -> row map).
  Rows show icon, name and quantity; the row widget class is set in the panel's Class Defaults (Slot Widget Class).
- Events on the inventory component (Blueprint-bindable): `OnHelmetChanged`, `OnVestChanged`, `OnBagChanged`
  (null = removed), `OnWeaponChanged` (slot, weapon), `OnBagItemChanged` (SlotId, Added/Updated/Removed, slot),
  `OnBagWeightChanged` (current, max).
- Bag slots are identified by `SlotId` (never reused), not by array index.
- A swap fires two events in the same frame: old item removed (null), then the new item.
- Panels fill themselves once from the current state when created, then only react to events.
- The player controller opens/closes the inventory with Tab (`ToggleInventoryAction`, `InventoryUIClass`).
  The widget is created once on the first open, gets its inventory component from the pawn, and is then only
  shown/hidden (so Construct and event binding run once). While open: cursor shown, camera look paused, movement allowed.

## Technical
- The item category comes from the item's class (`ABag` → Bag, `AProtection` → Armor, `AConsumable` → Consumable, `ABaseWeapon` → Weapon, `AAmmo` → Ammo). There is no hand-set Item Type field.
- `UCoreItemData::WorldItemClass` is the actor class spawned when an item is dropped from the bag; the spawned actor gets its data set.
- Every item gives its data through `AItemDefinition::GetItemData()` (each class returns its own typed variable:
  `BagData`, `ArmorData`, `ConsumableData`, `AmmoData`, `WeaponItemData`). Generic code (names, drop, UI) uses this, not casts.
- `SetItemData(Data)` sets an item's data and updates its mesh. It refuses data of the wrong type (returns false),
  e.g. weapons check Gun / Shotgun / Melee data. Used when spawning an item from `WorldItemClass`.
- The world mesh is set once, in `AItemDefinition::BeginPlay`, from the data asset's `ItemMesh`.
  If the data has no mesh, the mesh set on the Blueprint is kept.
- Consumables use `AConsumable::ConsumableData` as their single data slot (assign a `PInstantHealData` or `PSlowHealData` asset there).
- Enums for item categories (no GameplayTags for now).
- Keep the manual ItemID for now.
