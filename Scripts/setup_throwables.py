"""
Creates and fills the throwable data assets, then lists what is still missing on every item data asset.
Run in the Unreal Editor: Tools > Execute Python Script... > pick this file. Safe to run again.
It never changes numbers you set by hand on an existing asset: it only fills fields that are empty.
"""
import unreal

DA_FOLDER = "/Game/PUBGInventory/DataAssets/Throwable"
MESH_FOLDER = "/Game/PUBGInventory/Assets/ItemMesh/Throwables"
ICON_FOLDER = "/Game/PUBGInventory/Assets/ItemIcons/Throwables"
WORLD_BP = "/Game/PUBGInventory/Items/Throwable/BP_Throwable"

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
throwable_class = unreal.load_class(None, "/Script/PUBGInventory.ThrowableData")

T = unreal.ThrowableType
THROWABLES = [
    # existing names first, so Anil's assets are reused instead of duplicated
    dict(names=["Granade", "Grenade", "DA_FragGrenade"], new="DA_FragGrenade", type=T.FRAG,
         name="Frag Grenade", desc="Explodes 5 seconds after the throw. Deals heavy damage nearby; walls block it.",
         mesh="SM_FragGrenade", icon="T_FragGrenade", weight=12.0, fuse=5.0, radius=600.0, damage=150.0, duration=0.0),
    dict(names=["Smoke", "SmokeGrenade", "DA_SmokeGrenade"], new="DA_SmokeGrenade", type=T.SMOKE,
         name="Smoke Grenade", desc="Releases a thick smoke cloud after 3 seconds that blocks vision for 40 seconds.",
         mesh="SM_SmokeGrenade", icon="T_SmokeGrenade", weight=14.0, fuse=3.0, radius=700.0, damage=0.0, duration=40.0),
    dict(names=["Stun", "StunGrenade", "DA_StunGrenade"], new="DA_StunGrenade", type=T.STUN,
         name="Stun Grenade", desc="Bursts with a blinding flash after 2.5 seconds. Look away to recover faster.",
         mesh="SM_StunGrenade", icon="T_StunGrenade", weight=12.0, fuse=2.5, radius=1000.0, damage=0.0, duration=5.0),
    dict(names=["Moltov", "Molotov", "DA_Molotov"], new="DA_Molotov", type=T.MOLOTOV,
         name="Molotov Cocktail", desc="Shatters on impact and sets the ground on fire for 10 seconds. Armor does not help.",
         mesh="SM_Molotov", icon="T_Molotov", weight=18.0, fuse=0.0, radius=350.0, damage=12.0, duration=10.0),
]


def find_existing(names):
    for n in names:
        path = f"{DA_FOLDER}/{n}"
        if eal.does_asset_exist(path):
            return eal.load_asset(path)
    return None


def is_empty(asset, prop):
    value = asset.get_editor_property(prop)
    if value is None:
        return True
    if isinstance(value, unreal.Text):
        return value.is_empty()
    if isinstance(value, (int, float)):
        return value == 0
    return False


def set_if_empty(asset, prop, value, changed):
    if value is not None and is_empty(asset, prop):
        asset.set_editor_property(prop, value)
        changed.append(prop)


world_class = eal.load_blueprint_class(WORLD_BP) if eal.does_asset_exist(WORLD_BP) else None
if not world_class:
    unreal.log_warning(f"{WORLD_BP} not found: World Item Class is left empty (needed to drop throwables)")

for t in THROWABLES:
    asset = find_existing(t["names"])
    created = asset is None
    if created:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", throwable_class)
        asset = asset_tools.create_asset(t["new"], DA_FOLDER, throwable_class, factory)

    changed = []
    mesh_path, icon_path = f"{MESH_FOLDER}/{t['mesh']}", f"{ICON_FOLDER}/{t['icon']}"
    mesh = eal.load_asset(mesh_path) if eal.does_asset_exist(mesh_path) else None
    icon = eal.load_asset(icon_path) if eal.does_asset_exist(icon_path) else None

    set_if_empty(asset, "item_name", unreal.Text(t["name"]), changed)
    set_if_empty(asset, "item_description", unreal.Text(t["desc"]), changed)
    set_if_empty(asset, "item_mesh", mesh, changed)
    set_if_empty(asset, "item_icon", icon, changed)
    set_if_empty(asset, "world_item_class", world_class, changed)

    # The type decides what the throwable does: always make it match
    if asset.get_editor_property("throwable_type") != t["type"]:
        asset.set_editor_property("throwable_type", t["type"])
        changed.append("throwable_type")

    if not asset.get_editor_property("item_is_stackable"):
        asset.set_editor_property("item_is_stackable", True)
        changed.append("item_is_stackable")

    # Numbers: on a new asset set them all; on an existing one only fill zeros
    numbers = dict(item_weight=t["weight"], fuse_time=t["fuse"], effect_radius=t["radius"],
                   damage=t["damage"], effect_duration=t["duration"], throw_speed=1500.0)
    for prop, value in numbers.items():
        if created or (asset.get_editor_property(prop) == 0 and value != 0):
            asset.set_editor_property(prop, value)
            changed.append(prop)

    eal.save_loaded_asset(asset)
    state = "created" if created else "updated"
    unreal.log(f"[Throwables] {asset.get_name()} {state}: {', '.join(changed) if changed else 'nothing to change'}")

# ---- Audit every item data asset for missing basics
unreal.log("[Audit] Checking all item data assets under /Game/PUBGInventory/DataAssets ...")
core_class = unreal.load_class(None, "/Script/PUBGInventory.CoreItemData")
for path in eal.list_assets("/Game/PUBGInventory/DataAssets", recursive=True, include_folder=False):
    asset = eal.load_asset(path)
    if not asset or not isinstance(asset, unreal.CoreItemData):
        continue
    missing = [p for p in ("item_name", "item_icon", "item_mesh", "world_item_class") if is_empty(asset, p)]
    if missing:
        unreal.log_warning(f"[Audit] {asset.get_name()}: missing {', '.join(missing)}")
    else:
        unreal.log(f"[Audit] {asset.get_name()}: OK")
unreal.log("[Audit] Done. Open Window > Output Log and filter by [Audit] or [Throwables] to read this.")
