# PUBG Inventory – Design Decisions

Single-player PUBG-style inventory in Unreal Engine 5.6. All logic in C++.

## Work order
1. Build the inventory storing system first: Bag → Armor → Consumables.
2. Only after that, add behaviour to each item class (healing, damage, using items).
   No behaviour is added to item classes before the storing system is done.
3. Weapons, UI, save/load, key bindings, GameplayTags, ItemID cleanup: later.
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

## Pickup
- Pickup happens on overlap for now.
- Every action is its own function so a key press (F) can call it later.
- Dropped items are placed on the ground in front of the player (ground trace).

## Storage
- Equipment is stored as separate variables in the inventory component: Helmet, Vest, Bag (guns later).
- Equipped armor, bag and guns are visible on the character (attached to sockets).
- The attach socket is set per placed item (`AttachSocketName` on the actor).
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

## Health
- Health and armor values stay on the character for now.

## Consumables
- Consumable is the main category; Instant heals (bandage, first aid, med kit) and Slow heals (energy drink, painkiller) are sub-types.
- Each item type gets its own slots in the inventory array, e.g. Bandage ×5 and Energy Drink ×2 are separate slots.
- `UConsumableData` is a child of `UCoreItemData` (shares name, icon, mesh, weight).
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
- Panels (armor, bag items; weapons later) each bind only to their own events and update only what changed
  (no full rebuild). They unbind in NativeDestruct.
- Empty slots hide their icon. Armor slots show the current durability number.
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
- The item category comes from the item's class (`ABag` → Bag, `AProtection` → Armor, `AConsumable` → Consumable, `ABaseWeapon` → Weapon). There is no hand-set Item Type field.
- `UCoreItemData::WorldItemClass` is the actor class spawned when an item is dropped from the bag; the spawned actor gets its data set.
- Bags, armor and consumables all take their world mesh from their data asset (`ItemMesh`) at BeginPlay.
- Consumables use `AConsumable::ConsumableData` as their single data slot (assign a `PInstantHealData` or `PSlowHealData` asset there).
- Enums for item categories (no GameplayTags for now).
- Keep the manual ItemID for now.
