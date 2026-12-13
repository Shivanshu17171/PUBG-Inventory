# PUBG Inventory: playtest checklist

How to use: run each test, tick it, and for any failure send me the **ID** (e.g. "P4 fails") plus what you saw.
Setup: place in the level at least: 2 bags (L1, L2), helmets + vests of 2 levels, AK and pistol and knife,
5.56 ammo, 9mm ammo, bandages, first aid, med kit, energy drink, painkiller (piles of 10+ for heals).
Console (~ in the game view): `PUBGDamage 50`, `PUBGHeal 50 75`, `PUBGBoost 40`, `PUBGTestUseBar 4`.

## A. Auto pickup (walk over items, no key)
| ID | Do | Expected |
|---|---|---|
| A1 | Walk over a bag with no bag on | Bag equipped on the back, "Picked up" notification, Backpack panel shows weight bar 0 / max |
| A2 | Walk over a helmet / vest with none on | Equipped, armor slot shows icon + durability |
| A3 | Walk over a helmet when you already wear one | NOT picked up; it appears in the nearby list |
| A4 | Walk over a gun with all its slots empty | Goes to Primary; weapon panel shows name and "30 / 0" |
| A5 | Walk over a 2nd rifle with Primary full, Secondary empty | NOT auto picked (only when all its slots are empty); listed nearby |
| A6 | Walk over 5.56 with the AK equipped, no 5.56 in bag | Picked up; AK shows "30 / <ammo>" |
| A7 | Walk over 5.56 when the bag already has 5.56 | NOT auto picked |
| A8 | Walk over 9mm with no pistol | NOT auto picked |
| A9 | Walk over a pile of 10 bandages, bag has 0 | Takes 5, leaves 5 on the ground (pile count shows 5 in the list) |
| A10 | Walk over heals with no bag | Nothing picked up |

## P. Manual pickup (crosshair + F, nearby list)
| ID | Do | Expected |
|---|---|---|
| P1 | Aim the crosshair at an item within ~2.5 m | Dot turns amber, "[F]  Pick up X" prompt, item row outlined amber with F hint |
| P2 | Press F while aiming | Item picked up with the normal rules |
| P3 | Press F aiming at nothing | Nothing happens |
| P4 | Aim at an item farther than 2.5 m | No prompt, dot stays white |
| P5 | Aim at an item behind a wall | No prompt (walls block the aim) |
| P6 | Click a row in the nearby list (HUD or Tab screen) | That item is picked up |
| P7 | Pick up a WORSE helmet by hand (F or click) | Swaps: old helmet drops, new one equipped |
| P8 | Pick up a 2nd rifle by hand with Primary + Secondary full | Primary gun drops, new one goes to Primary |
| P9 | Pick up a higher level bag | Bag swapped, items stay, weight max goes up |
| P10 | Pick up a same/lower level bag | Ignored with a message |
| P11 | Pick up heals until the bag is full | Takes what fits, rest stays on the ground, "Bag full" when nothing fits |
| P12 | Walk away from items | They leave the nearby list; list hides when empty |

## D. Drop (Tab, right-click a bag row)
| ID | Do | Expected |
|---|---|---|
| D1 | Right-click a stack > Drop | Slider opens at the full stack; Confirm drops that many in front of you |
| D2 | Drop part of a stack (slider to 3) | 3 dropped, row count goes down, weight goes down |
| D3 | Drop 5.56 / 7.62 / 9mm / 12 gauge | Pile appears on the ground (needs World Item Class = BP_Ammo) |
| D4 | Dropped item lands at your feet | NOT picked straight back up; walk away and back to auto pick |
| D5 | Right-click elsewhere / click empty space | Menu closes |
| D6 | Close inventory with the menu open | Menu closes |
| D7 | Try to drop the bag while it has items | Blocked with "empty the bag first" |

## U. Use items (Tab, right-click > Use)
| ID | Do | Expected |
|---|---|---|
| U1 | `PUBGDamage 50`, use a bandage | "Using Bandage" bar 4 s, walk slower, then health 50 → 60, 1 bandage removed |
| U2 | Use a bandage at 75+ health | Blocked: "health is already 75 or more", nothing used |
| U3 | At 30 health use first aid | 6 s, health → 75 |
| U4 | At 30 health use med kit | 8 s, health → 100 |
| U5 | Use an energy drink | 4 s, boost bar +40, then health slowly rises while boost drains |
| U6 | Painkiller | 6 s, boost +60 |
| U7 | Use with boost full (`PUBGBoost 100`) | Blocked: "boost is already full" |
| U8 | Jump while using | Cancelled, nothing used, walk speed back to normal |
| U9 | Start a 2nd item while using | First cancelled, second starts |
| U10 | Drop the last bandage while using one | Use cancelled |
| U11 | Close the inventory while using | Use continues and finishes |
| U12 | Right-click ammo | Only "Drop" (no Use) |

## H. HUD and UI
| ID | Do | Expected |
|---|---|---|
| H1 | `PUBGDamage 80` | Health bar red at 25 or below, number matches |
| H2 | Tab | Inventory opens, cursor shows, crosshair + prompt hide, HUD nearby list hides |
| H3 | Tab again | Closes, crosshair back |
| H4 | Notifications | Each pickup / drop / use shows one pill message that fades after ~3 s; no debug text top left |
| H5 | Bag weight near full | Weight bar turns red at 90 % |
| H6 | No bag | Backpack shows "No backpack" |
| H7 | Hover a bag row | Amber outline |
| H8 | Weapon slots | Labels "1 Primary" ... "4 Melee"; empty slots look faded |

## E. Edge cases
| ID | Do | Expected |
|---|---|---|
| E1 | Bag swap to a bag with LESS capacity (if you have one) | Overflow items drop on the ground, last picked first |
| E2 | Spam F on a pile | No duplicates, counts stay correct |
| E3 | Pick up and drop the same item quickly many times | No errors in the Output Log, no item lost |
| E4 | `PUBGDamage 200` | Health 0, items can't be used ("while dead") |
| E5 | Output Log after a full run | No red errors from LogPUBGInventory or widget bindings |

## Setup for the sections below
Run Tools > Execute Python Script > `Scripts\spawn_test_items.py` once. It places one of every item (heals incl.
Adrenaline, all 4 ammo, all 4 throwables, helmets/vests L1-L3, bags L1-L3, AK, M416, UZI, shotgun, sniper) in rows in
front of the Player Start (outliner folder TestItems). Save the level.

## T. Throwables (G throws the ready one)
| ID | Do | Expected |
|---|---|---|
| T1 | Pick up each throwable | Up to 3 auto picked; hover shows type, fuse, radius |
| T2 | Bag > right-click Frag > Use | It becomes the ready throwable |
| T3 | Press G | Grenade flies where you aim, bounces, explodes after 5 s with explosion effect + boom |
| T4 | Stand near a frag (console `PUBGThrow`) | Health drops by distance; a wall between you and it blocks the damage |
| T5 | Smoke | Pop + hiss, smoke cloud stays ~40 s |
| T6 | Stun facing it / facing away | White flash, stronger when facing it; sparks + bang with ringing |
| T7 | Molotov | Bursts on first bounce, fire on the ground ~10 s, standing in it hurts every 0.5 s |
| T8 | Press G with the inventory open | Nothing thrown |

## R. Armor damage
| ID | Do | Expected |
|---|---|---|
| R1 | Wear vest L1, `PUBGDamage 50` | Lose 35 health (30% absorbed), vest durability -50 |
| R2 | Vest L3, `PUBGDamage 50` | Lose ~23 (55% absorbed) |
| R3 | Helmet L2, `PUBGHeadshot 50` | Lose 30 (40% absorbed), helmet durability drops |
| R4 | Damage until durability 0 | Armor shows broken, absorbs nothing |
| R5 | Molotov fire with armor on | Armor does not reduce fire damage |

## E. Equipment drop, drag, hover, sounds
| ID | Do | Expected |
|---|---|---|
| E1 | Right-click helmet / vest / bag / weapon slot > Drop | Item dropped near you (bag only when empty) |
| E2 | Drag an equipment slot out of the panel | Dropped |
| E3 | Drag a bag stack out of the bag panel | Whole stack dropped, no slider |
| E4 | Drop several items | They land spread around you, not on top of each other |
| E5 | Hover any item | Tooltip with name, description, numbers and weight |
| E6 | Pickup / drop / use start-finish-cancel / error | Each plays its sound |

## H2. New heals and weapons
| ID | Do | Expected |
|---|---|---|
| H1 | Use Adrenaline Syringe | 8 s use, boost goes to 100 |
| H2 | Use Painkiller | 6 s, +60 boost |
| H3 | Use Med Kit at 30 health | 8 s, health to 100 |
| H4 | Use First Aid Kit at 30 health | 6 s, health to 75 |
| W1 | Pick up M416, shotgun, sniper | Go to weapon slots with name, icon and "mag / ammo" shown (no shooting yet) |
