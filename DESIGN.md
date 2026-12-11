# PUBG Inventory – Design Decisions

Single-player PUBG-style inventory in Unreal Engine 5.6. All logic in C++.
Single-player only (decided): nothing is replicated, and no networking is planned.

## Work order
1. Build the inventory storing system first: Bag → Armor → Consumables.
2. Only after that, add behaviour to each item class (healing, damage, using items).
   No behaviour is added to item classes before the storing system is done.
3. Weapon storage is in progress (no shooting yet). Save/load, key bindings, GameplayTags: later.
   Out of scope: real damage and weapon use (firing, switching, reloading).
4. Every change is proposed and approved before it is made.

## Status
- Bag: pickup tested and working. Stored in `EquippedBag`, dropped onto the ground, capacity is a decimal,
  only a higher level replaces the equipped bag.
  Bag swap keeps the contents (`DropBag(Bag, true)`); the new bag then drops what does not fit (`DropOverflowItems`).
  Dropping the bag on its own is blocked while it has items in it (for now): empty the bag first.
- Armor: stored in `EquippedVest` / `EquippedHelmet`. Swap rule: higher level wins, equal level → higher durability.
  Pending: testing; mesh/icon data on the armor assets (placeholders for now).
- Every inventory event is printed on screen and in the Output Log via `PrintInventoryMessage` (debug; toggle with `bShowDebugMessages`):
  green = picked up / stored, orange = partial pickup, yellow = ignored (not better), cyan = dropped,
  red = failed (no bag, bag full, empty pile, missing data asset).
- Equipment state is read through `HasBag()`, `HasVest()`, `HasHelmet()` (no duplicate bool flags).
- Consumables: stored in the bag as data (`FInventoryItem`: item data + count) in `ItemArray`.
  `StoreItemInBag` checks free weight, stores what fits, destroys the world actor or lowers its count.
  Removing / dropping from the bag is done (see "Dropping from the bag"). Pending: testing.
- Weapons: stored in `EquippedPrimary` / `EquippedSecondary` / `EquippedPistol` / `EquippedMelee`.
  Pending: swap/drop by key.
- Ammo: stored in the bag like consumables (`AAmmo` + `UAmmoData`). Pending: testing.
- Still to store: throwables, then attachments (later).

## Pickup (PUBG Mobile style)
- Items in range (overlapping the player's capsule) are kept in a nearby list (`GetNearbyItems`, closest first,
  `OnNearbyItemsChanged`). Equipped and destroyed items are left out.
- Auto-pickup when an item comes in range (`ShouldAutoPickup`, switch off with `bAutoPickup`):
  bag / vest / helmet if none is equipped; a weapon if every slot it can go in is empty (e.g. no main gun at all);
  ammo if an equipped gun uses it and the bag has none of that type; heals while the bag holds fewer than the
  item's `AutoPickupLimit` (on the consumable data asset, default 5), taking only enough to reach it.
  Anything else (upgrades, second gun, more heals, more ammo) is picked from the list or with F.
- `PickupItem(Item)` runs all the normal rules (free slot, better armor/bag, bag weight, partial piles). It is used by
  auto-pickup, the F key (`PickupAimedItem`, the item under the crosshair) and a click on a row in the list.
- On PC: the list is on the HUD (the aimed item's row shows the F hint) and in the Tab inventory screen,
  where any item can be clicked. The HUD list hides while the inventory is open.
- An item the player just dropped is listed but never auto-picked straight back up.
- Weapon slots full: auto pickup leaves it on the ground. Picking it up by hand (F or the nearby list) swaps:
  it replaces the weapon in hand if it fits that slot, otherwise Primary (for rifles), otherwise its own slot
  (pistol -> Pistol, knife -> Melee). The old weapon drops; the new one goes in hand if the old one was.
- "In hand" is tracked (`bHasWeaponInHand`, `WeaponInHandSlot`, `SetWeaponInHand`, `HolsterWeapon`); weapon
  switching keys and the hand socket come later, so for now nothing is in hand and swaps go to Primary.

## Crosshair and aiming
- A crosshair dot sits in the HUD (`Crosshair`, an Image drawn by the theme). `UInventoryComponent` traces from the
  camera along it 20 times a second (`AimUpdateInterval`, sphere radius `AimTraceRadius` 12) and keeps the first
  loose item within `AimPickupReach` (250 cm of the player) as the targeted item (`OnTargetedItemChanged`).
- Aiming at an item: the crosshair turns amber, the HUD shows "[F]  Pick up AK-47" (`InteractPromptText`, optional
  box `InteractPrompt`), and its nearby row gets an amber outline and the F hint. The aimed item is listed even if it
  is just outside the overlap range.
- F picks up only the aimed item (`PickupAimedItem`); aiming at nothing does nothing. Clicking a nearby row picks up
  that item. Both are manual pickups (`PickupItemManually`): same rules as auto, except armor is swapped even when
  the new piece is worse.
- Crosshair and prompt hide while the inventory is open.

## Notifications
- Every inventory message (`PrintInventoryMessage`) is also sent through `OnInventoryMessage(Message, Color)`.
  `UInventoryNotificationWidget` on the HUD shows them (newest at the bottom, max 5, fade out after 3 s).
  Colors as before: green stored, orange partial, yellow ignored, cyan dropped, red failed.
- The old on-screen debug text (`bShowDebugMessages`) is off by default; the HUD shows the notifications.

## Dropping from the bag
- Dropped items are placed on the ground in front of the player (ground trace).
- `DropItemFromBag(SlotId, Amount)` spawns one pile of `WorldItemClass` in front of the player with the data and count set
  (Amount <= 0 = the whole slot). The item is spawned first; if that fails (no `WorldItemClass`, wrong data type) the
  items stay in the bag and a red message is printed.
- `RemoveFromBagSlot(SlotId, Amount)` / `RemoveItemFromBag(ItemData, Amount)` take items out without spawning anything
  (for using heals and reloading later). They fire `OnBagItemChanged` (Updated, or Removed at 0) and `OnBagWeightChanged`.
- `DropOverflowItems()` runs after the bag changes: it drops from the last slot first, and only as many as needed to get
  back under the capacity. Weightless items never drop.
- A dropped item (bag item, bag, armor, weapon) is not picked up again for `PickupDelayAfterDrop` seconds (0.5),
  so it does not go straight back into the inventory. Walk away and back to pick it up.

## Using items
- `UCoreItemData::CanBeUsed()` says if an item has a Use action (false by default; `UConsumableData` returns true).
- `UCoreItemData::UseItem(Inventory)` does the work, in the data class (bag items are data, not actors).
  Returns true if one item was used up; `UInventoryComponent::UseItemFromBag(SlotId)` then removes one.
- `UConsumableData::UseItem` is a placeholder for now: it prints a message and uses nothing (healing comes later).

## Bag item menu (right-click)
- Right-click on a bag row opens `UBagItemActionMenu` right under that row, aligned to its left edge
  (class set on the bag panel: Action Menu Class).
- Which buttons show comes from the item's data: Use only if `CanBeUsed()` (consumables); Drop for every bag item.
  So consumables get Use + Drop, ammo gets Drop only.
- Drop on a single item (count 1, e.g. any non-stackable item) drops it at once.
  Drop on a stack opens an amount slider (1 to count, starts at the whole stack) with Confirm / Cancel.
- The menu has the row's width and a dark style with an amber accent (PUBG-like). Its colors and fonts are set in C++
  (`UBagItemActionMenu` Class Defaults > Menu Style) and also show in the designer; untick Apply Menu Style to style it
  by hand. This is the one widget styled from C++, on request.
- The menu closes after an action, on Cancel, on a click anywhere else on the inventory screen, when the slot is removed,
  and when the inventory closes. If the slot's count changes while the slider is open, the slider's maximum follows it.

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
- `UHealthComponent` on the character: MaxHealth 100, CurrentHealth, Boost 0-100. Events `OnHealthChanged`,
  `OnBoostChanged`, `OnDeath`. `ApplyDamage`, `Heal(Amount, Cap)` (never above the cap, e.g. 75 for bandages),
  `AddBoost`. Boost heals `BoostHealPerSecond` (0.5) and drains `BoostDrainPerSecond` (0.55); the component only
  ticks while there is boost. Armor values stay on the armor actors.
- Test console commands (until real damage and item use exist): `PUBGDamage 30`, `PUBGHeal 50 75`, `PUBGBoost 40`,
  `PUBGTestUseBar 6`.

## HUD
- `WBP_PlayerHUD` (PlayerHUDWidget): nearby list, notifications, `StatusPanel` (PlayerStatusWidget: `HealthBar`,
  optional `HealthText`, `BoostBar`, `StatusBackground`) and `ItemUsePanel` (ItemUseWidget: `UseBar`, optional
  `ItemNameText`, `TimeText`, `UseBackground`; hidden until an item is being used).
- Health bar light grey, red at or below 25 % (theme: Health Color, Low Health Fraction); boost bar amber.

## Consumables
- Consumable is the main category; Instant heals (bandage, first aid, med kit) and Slow heals (energy drink, painkiller) are sub-types.
- Each item type gets its own slots in the inventory array, e.g. Bandage ×5 and Energy Drink ×2 are separate slots.
- `UConsumableData` is a child of `UCoreItemData` (shares name, icon, mesh, weight).
- One world actor class for all of them: `AConsumable`. The **data class** decides how it heals:
  - `UPInstantHealData`: heals `TotalHeal` up to `HealthCap` when its use time ends (bandage, first aid, med kit).
  - `UPSlowHealData`: adds `BoostAmount` boost when its use time ends (energy drink, painkiller); boost then heals
    slowly over time.
  - `UConsumableData` itself is abstract (cannot be created as an asset).
- Consumables in the bag are data only (the actor is destroyed on pickup), so healing logic lives in the data /
  inventory component, never in an actor subclass. No type enums: differences between items are values
  (`UseTime`, `TotalHeal`, `HealthCap`, `BoostAmount`).
- If only part of a pile fits, take what fits and leave the rest on the ground with a reduced count.
- Leftover piles are picked up only when the player overlaps them again (F key later).
- No bag equipped → consumables cannot be picked up (no base capacity).
- When a higher-level bag replaces the equipped one, the contents move into the new bag.
- The pile size comes from `CurrentItemCount` on the world actor.
- Using items (right-click > Use in the bag): `UInventoryComponent::StartItemUse` runs a timer of the item's
  `UseTime`, slows walking (`UseMoveSpeedMultiplier` 0.5) and shows the HUD use bar (`OnItemUseStarted/Ended`).
  When the time is up the effect is applied (`UseItem`) and one item leaves the bag. Nothing is used up on cancel.
- Cancelled by: jumping, starting another item, dropping the last one of that item. Closing the inventory does not cancel.
- Blocked with a message: heals at or above their cap, boosts when boost is full, while dead. Checked again at the end.
- `UPInstantHealData` (TotalHeal, HealthCap): Bandage 10 / 75 / 4 s, First Aid 100 / 75 / 6 s, Med Kit 100 / 100 / 8 s.
- `UPSlowHealData` (BoostAmount): Energy Drink 40 / 4 s, Painkiller 60 / 6 s. Boost heals a little over time
  while it drains (UHealthComponent).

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

## UI look (theme)
- One theme for every inventory widget: dark panels, amber accent, simple and flat. It lives in
  Project Settings > Game > PUBG Inventory UI (`UInventoryUISettings`, saved in DefaultGame.ini) and is applied
  from C++ (`InventoryUIStyle`) in NativePreConstruct, so the designer shows it too. "Apply Theme" off = style by hand.
- Colors: panel (16,18,21,225), slot (34,38,43), empty slot (24,27,31), outline (62,67,74), accent amber (242,169,0),
  danger red (222,72,60), text (232,232,232), sub text (150,156,164). Corners 4 px, panel padding 10.
- Text roles: Title (panel titles, bold, uppercase, amber), Body (item names), Sub (labels, ammo type: small, grey,
  uppercase), Accent (quantities, ammo count, durability: bold, amber).
- Panels (equipment, backpack, weapons, nearby) share `UInventoryPanelWidget`: optional `PanelBackground` (Border)
  and `PanelTitle` (Text, default titles "Equipment", "Backpack", "Weapons", "Nearby").
- Slots style their `SlotBackground` Border (or the first Border in the layout): lighter with an item, darker and
  faded when empty. Bag rows get an amber outline on hover.
- Weapon slots show an optional `SlotLabel` ("1  Primary" ... "4  Melee"), always visible.
- The backpack shows weight as a bar and "current / max" (optional `WeightBar`, `WeightText`); the bar turns red at
  90 %. Optional `EmptyText` says "No backpack" or "Backpack is empty".
- The inventory screen dims the game behind it (optional `ScreenBackground` Border).
- Buttons (nearby rows, item menu) are dark with an amber outline on hover and an amber fill when pressed.
- Notifications sit in small dark pills outlined in the message's color.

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
- Items are recognised by class (`AItemDefinition`); there is no item interface and no ItemID.
