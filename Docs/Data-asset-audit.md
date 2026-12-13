# Data asset audit (read from C:\PUBG-Inventory, 12 Dec)

## How many there should be
Inventory items (not weapons): **27**. You have **24**, so **3 are missing**.

| Group | Should have | You have | Missing |
|---|---|---|---|
| Backpacks | 3 (L1, L2, L3) | 3 | - |
| Helmets | 3 | 3 | - |
| Vests | 3 | 3 | - |
| Heals and boosts | 6 (Bandage, First Aid Kit, Med Kit, Energy Drink, Painkiller, Adrenaline Syringe) | 5 | Adrenaline Syringe |
| Ammo | 4 (5.56, 7.62, 9mm, 12 Gauge) | 4 | - |
| Throwables | 4 (Frag, Smoke, Stun, Molotov) | 2 | Smoke Grenade, Stun Grenade |
| Weapons (later) | AK-47, Knife, Pistol, Shotgun | 4 | Sniper (BP_Sniper exists, no data asset); M416 icon is unused |

## What is wrong or missing on the existing ones
- **Armor damage reduction:** never set on any helmet or vest, so Level 2 and 3 only absorb 30% like Level 1. Should be 30 / 40 / 55%.
- **Armor World Item Class:** empty on all 6 helmets and vests (BP_Armor).
- **Bags:** World Item Class empty on L2 and L3. Level not set on L1 (defaults to 1, fine). The descriptions say 100 / 200 / 300 but the bag values are what count. The script rewrites the descriptions from the real capacity.
- **Heal cap and use time never set:** First Aid Kit and Med Kit use the bandage defaults (4 s, cap 75), so the Med Kit can't heal above 75. Should be First Aid Kit 6 s / cap 75 and Med Kit 8 s / cap 100.
- **Boost never set:** Energy Drink and Painkiller both give 40. Painkiller should give 60 (6 s).
- **Ammo:** 7.62 and 9mm have no description. 5.56 is named "5.5mm".
- **Throwables:** Frag and Molotov have no Detonate Effect or Detonate Sound (they fall back to the debug sphere).
- **Descriptions:** most are placeholders ("Heal some", "This is vest 1"). The script writes proper ones built from the numbers.
- **Weapons (report only, not changed):** Shotgun is empty (no name, mesh or icon). AK-47 and Pistol have no description. Knife has no World Item Class. Pistol uses the UZI icon and SMG mesh. No damage, range or fire-rate numbers saved on any weapon.

## What the script does (Scripts\complete_data_assets.py)
- Creates DA_SmokeGrenade, DA_StunGrenade (Throwable folder) and Adrenaline (Consumable folder).
- Sets level, armor/ammo/throwable type and stackable on every item.
- Fills empty numbers (weight, capacity, durability, heal, fuse, radius, damage, duration).
- Corrects the values above that fell back to wrong defaults (heal cap, use time, boost, damage reduction).
- Keeps any number you set yourself. Rewrites names and descriptions to a clean set.
- Fills empty mesh, icon and World Item Class. Never touches weapons.
- Writes Saved\DataAssetReport.md with every change and anything it could not fill.

## Assets still to make (after the script, all the text and numbers are done)
| # | Asset | For | Notes |
|---|---|---|---|
| 1 | SM_Adrenaline (mesh) | Adrenaline Syringe | Content/PUBGInventory/Assets/ItemMesh/Consumables |
| 2 | T_Icon_Adrenaline (icon) | Adrenaline Syringe | Content/PUBGInventory/Assets/ItemIcons/Consumable |
| 3 | Explosion effect + sound | Frag Grenade | Starter Content P_Explosion + Explosion01 work |
| 4 | Smoke cloud effect + pop/hiss sound | Smoke Grenade | Starter Content P_Smoke works |
| 5 | Flash effect + bang sound | Stun Grenade | Short white burst |
| 6 | Fire effect + glass break / fire sound | Molotov | Starter Content P_Fire + Fire01 work |
| 7 | Use sounds (optional) | each heal | Today they all use SFX_UseLoop |
| - | Weapons | later | Sniper data asset, Shotgun mesh/icon, numbers |
