"""
Places one pickup of every item in the open level, in rows next to the Player Start, so everything can be tested.
Run in the Unreal Editor with the level open: Tools > Execute Python Script... > pick this file. Then save the level.
Safe to run again: it first removes the pickups it placed before (outliner folder "TestItems").
"""
import unreal

ROOT = "/Game/PUBGInventory"
DA = f"{ROOT}/DataAssets"
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
eal = unreal.EditorAssetLibrary

# (row, data asset, blueprint, data property, count)
ROWS = [
    ("Heals", ["Consumable/Bandage", "Consumable/HealthKit", "Consumable/MedKit", "Consumable/Energy",
               "Consumable/PainKiller", "Consumable/Adrenaline"], "BP_Consumable", "consumable_data", 3),
    ("Ammo", ["Ammo/5_56", "Ammo/7_62", "Ammo/9mm", "Ammo/12Gauge"], "Ammo/BP_Ammo", "ammo_data", 60),
    ("Throwables", ["Throwable/Granade", "Throwable/DA_SmokeGrenade", "Throwable/DA_StunGrenade", "Throwable/Moltov"],
     "Throwable/BP_Throwable", "throwable_data", 2),
    ("Armor", ["Armor/Helmet/HelmetL1", "Armor/Helmet/HelmetL2", "Armor/Helmet/HelmetL3",
               "Armor/Vest/VestL1", "Armor/Vest/VestL2", "Armor/Vest/VestL3"], "BP_Armor", "armor_data", 1),
    ("Bags", ["Bag/DA_BagLevel1", "Bag/DA_BagLevel2", "Bag/DA_BagLevel3"], "BP_Bag", "bag_data", 1),
    ("Weapons", [("Weapon/AK-47", "Weapon/BP_AR"), ("Weapon/DA_M416", "Weapon/BP_AR"), ("Weapon/Pistol", "Weapon/BP_Pistol"),
                 ("Weapon/Shotgun", "Weapon/BP_Shotgun"), ("Weapon/DA_SniperRifle", "Weapon/BP_Sniper")],
     None, "weapon_item_data", 1),
]
FOLDER = "TestItems"
SPACING, ROW_GAP = 150.0, 200.0

actors = eas.get_all_level_actors()
for a in actors:
    if str(a.get_folder_path()) == FOLDER:
        eas.destroy_actor(a)

start = next((a for a in eas.get_all_level_actors() if isinstance(a, unreal.PlayerStart)), None)
origin = start.get_actor_location() if start else unreal.Vector(0, 0, 100)
forward = start.get_actor_forward_vector() if start else unreal.Vector(1, 0, 0)
right = start.get_actor_right_vector() if start else unreal.Vector(0, 1, 0)
base = origin + forward * 400.0
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
GROUND_OFFSET = 5.0  # cm above the floor


def ground_at(loc):
    """Traces straight down from above the point and returns the floor height (or the point's own height)."""
    start = unreal.Vector(loc.x, loc.y, loc.z + 1000.0)
    end = unreal.Vector(loc.x, loc.y, loc.z - 10000.0)
    hit = unreal.SystemLibrary.line_trace_single(world, start, end, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False,
                                                 [], unreal.DrawDebugTrace.NONE, True)
    if hit:
        t = hit.to_tuple()
        if t[0]:  # blocking hit
            return t[5].z  # impact point
    return loc.z

placed = 0
for r, (row, entries, bp_default, prop, count) in enumerate(ROWS):
    for i, entry in enumerate(entries):
        da_rel, bp_rel = entry if isinstance(entry, tuple) else (entry, bp_default)
        data = eal.load_asset(f"{DA}/{da_rel}") if eal.does_asset_exist(f"{DA}/{da_rel}") else None
        bp = eal.load_blueprint_class(f"{ROOT}/Items/{bp_rel}") if eal.does_asset_exist(f"{ROOT}/Items/{bp_rel}") else None
        if not data or not bp:
            unreal.log_warning(f"[TestItems] skipped {da_rel}: {'data asset' if not data else 'blueprint'} not found")
            continue
        loc = base + forward * (r * ROW_GAP) + right * ((i - (len(entries) - 1) / 2) * SPACING)
        loc.z = ground_at(loc) + GROUND_OFFSET
        actor = eas.spawn_actor_from_class(bp, loc, unreal.Rotator(0, 0, 0))
        try:
            actor.set_editor_property(prop, data)
            actor.set_editor_property("current_item_count", count)
        except Exception as e:
            unreal.log_warning(f"[TestItems] {da_rel}: {e}")
        try:
            actor.rerun_construction_scripts()
        except Exception:
            pass
        # sit the visible mesh on the floor (collision boxes are ignored, they can be bigger than the item)
        try:
            bottoms = []
            for comp in actor.get_components_by_class(unreal.StaticMeshComponent):
                if comp.get_editor_property("static_mesh"):
                    o, ext, _ = unreal.SystemLibrary.get_component_bounds(comp)
                    bottoms.append(o.z - ext.z)
            if bottoms:
                actor.set_actor_location(unreal.Vector(loc.x, loc.y, loc.z + (loc.z - min(bottoms))), False, False)
        except Exception:
            pass
        actor.set_folder_path(FOLDER)
        actor.set_actor_label(f"Test_{da_rel.rsplit('/', 1)[1]}")
        placed += 1

unreal.log(f"[TestItems] Placed {placed} pickups in front of the Player Start (folder {FOLDER}). Save the level.")
