"""
Completes every non-weapon item data asset of the inventory, then writes a report.

Run in the Unreal Editor: Tools > Execute Python Script... > pick this file. Safe to run again.
 - Creates the data assets that are missing (Smoke Grenade, Stun Grenade, Adrenaline Syringe).
 - Sets level / type, numbers, names, descriptions, mesh, icon and World Item Class.
 - Numbers you set yourself are kept. Only values that were never set and fall back to a wrong default are
   corrected: heal cap, use time, boost amount and armor damage reduction.
 - Weapons: creates M416 and Sniper Rifle, and fills only empty fields on the others (your names and
   meshes stay). Weapon numbers are data only until weapon use is built. Range is in cm.
Report: <Project>/Saved/DataAssetReport.md (also printed in Output Log, filter "[Items]").
"""
import os
import re
import unreal

ROOT = "/Game/PUBGInventory"
DA = f"{ROOT}/DataAssets"
ICONS = f"{ROOT}/Assets/ItemIcons"
MESH = f"{ROOT}/Assets/ItemMesh"
BP = f"{ROOT}/Items"

eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()

def cls(name):
    return unreal.load_class(None, f"/Script/PUBGInventory.{name}")

def bp_class(path):
    return eal.load_blueprint_class(path) if eal.does_asset_exist(path) else None

def obj(path):
    return eal.load_asset(path) if path and eal.does_asset_exist(path) else None

AT, AR, TT = unreal.AmmoType, unreal.ArmorType, unreal.ThrowableType

# ---------- Import art from SourceAssets that is not in the project yet (meshes with materials, UI icons)
SRC = os.path.join(unreal.Paths.project_dir(), "SourceAssets")
IMPORTS = [  # (file in SourceAssets, content folder)
    ("Consumables/SM_Adrenaline.fbx", f"{MESH}/Consumables"),
    ("Consumables/T_Icon_Adrenaline.png", f"{ICONS}/Consumable"),
    ("Weapons/SM_Shotgun.fbx", f"{MESH}/Weapons"),
    ("Weapons/T_Icon_Shotgun.png", f"{ICONS}/Weapon"),
    ("Weapons/SM_SniperRifle.fbx", f"{MESH}/Weapons"),
    ("Weapons/T_Icon_SniperRifle.png", f"{ICONS}/Weapon"),
    ("Sounds/SFX_FragExplode.wav", f"{ROOT}/Sounds"),
    ("Sounds/SFX_SmokeHiss.wav", f"{ROOT}/Sounds"),
    ("Sounds/SFX_StunBang.wav", f"{ROOT}/Sounds"),
    ("Sounds/SFX_MolotovBurst.wav", f"{ROOT}/Sounds"),
]
for rel, dest in IMPORTS:
    src = os.path.join(SRC, rel)
    name = os.path.splitext(os.path.basename(rel))[0]
    if eal.does_asset_exist(f"{dest}/{name}") or not os.path.exists(src):
        continue
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", src)
    task.set_editor_property("destination_path", dest)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    if src.lower().endswith(".fbx"):
        ui = unreal.FbxImportUI()
        ui.set_editor_property("import_mesh", True)
        ui.set_editor_property("import_as_skeletal", False)
        ui.set_editor_property("import_materials", True)
        ui.set_editor_property("import_textures", False)
        ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
        task.set_editor_property("options", ui)
    tools.import_asset_tasks([task])
    tex = eal.load_asset(f"{dest}/{name}") if eal.does_asset_exist(f"{dest}/{name}") else None
    if isinstance(tex, unreal.Texture2D):
        tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        eal.save_loaded_asset(tex)
    unreal.log(f"[Items] Imported {rel} -> {dest}/{name}" if tex or eal.does_asset_exist(f"{dest}/{name}") else f"[Items] Import failed: {rel}")

# Every item the inventory should have. "names" = asset names to look for (first = name if it must be created).
# "set" = always set (identity of the item), "fill" = set only when empty/zero, "fix" = set when it differs.
ITEMS = [
    # ---------- Bags
    dict(folder="Bag", names=["DA_BagLevel1"], cls="PBagData", world=f"{BP}/BP_Bag",
         mesh=f"{MESH}/Bag/SM_BagLevel1", icon=f"{ICONS}/Bag/T_Icon_BagLevel1",
         name="Backpack (Level 1)", set=dict(level=1), fill=dict(weight_this_bag_can_carry=150.0),
         desc="Adds {weight_this_bag_can_carry:.0f} carrying capacity."),
    dict(folder="Bag", names=["DA_BagLevel2"], cls="PBagData", world=f"{BP}/BP_Bag",
         mesh=f"{MESH}/Bag/SM_BagLevel2", icon=f"{ICONS}/Bag/T_Icon_BagLevel2",
         name="Backpack (Level 2)", set=dict(level=2), fill=dict(weight_this_bag_can_carry=200.0),
         desc="Adds {weight_this_bag_can_carry:.0f} carrying capacity."),
    dict(folder="Bag", names=["DA_BagLevel3"], cls="PBagData", world=f"{BP}/BP_Bag",
         mesh=f"{MESH}/Bag/SM_BagLevel3", icon=f"{ICONS}/Bag/T_Icon_BagLevel3",
         name="Backpack (Level 3)", set=dict(level=3), fill=dict(weight_this_bag_can_carry=250.0),
         desc="Adds {weight_this_bag_can_carry:.0f} carrying capacity."),
    # ---------- Helmets
    *[dict(folder="Armor/Helmet", names=[f"HelmetL{l}"], cls="PProtectionItemData", world=f"{BP}/BP_Armor",
           mesh=f"{MESH}/Helmet/SM_HelmetLevel{l}", icon=f"{ICONS}/Armor/Helmet/T_Icon_HelmetLevel{l}",
           name=f"Helmet (Level {l})", set=dict(armor_type=AR.HELMET, level=l),
           fill=dict(total_shield_multiplier=d), fix=dict(damage_reduction=r),
           desc=f"Takes {int(r*100)}% off head damage. Durability {{total_shield_multiplier}}.")
      for l, d, r in ((1, 80, 0.30), (2, 150, 0.40), (3, 230, 0.55))],
    # ---------- Vests
    *[dict(folder="Armor/Vest", names=[f"VestL{l}"], cls="PProtectionItemData", world=f"{BP}/BP_Armor",
           mesh=f"{MESH}/Vest/SM_VestLevel{l}", icon=f"{ICONS}/Armor/Vest/T_Icon_VestLevel{l}",
           name=f"Vest (Level {l})", set=dict(armor_type=AR.VEST, level=l),
           fill=dict(total_shield_multiplier=d), fix=dict(damage_reduction=r),
           desc=f"Takes {int(r*100)}% off body and explosion damage. Durability {{total_shield_multiplier}}.")
      for l, d, r in ((1, 200, 0.30), (2, 220, 0.40), (3, 250, 0.55))],
    # ---------- Heals (instant: heal up to a cap) and boosts
    dict(folder="Consumable", names=["Bandage"], cls="PInstantHealData", world=f"{BP}/BP_Consumable",
         mesh=f"{MESH}/Consumables/SM_Bandage", icon=f"{ICONS}/Consumable/T_Icon_Bandage",
         name="Bandage", set=dict(item_is_stackable=True),
         fix=dict(health_cap=75.0, use_time=4.0), fill=dict(total_heal=10.0, item_weight=2.0),
         desc="Restores {total_heal:.0f} health. Can't heal above {health_cap:.0f}."),
    dict(folder="Consumable", names=["HealthKit"], cls="PInstantHealData", world=f"{BP}/BP_Consumable",
         mesh=f"{MESH}/Consumables/SM_HealthKit", icon=f"{ICONS}/Consumable/T_Icon_HealthKit",
         name="First Aid Kit", set=dict(item_is_stackable=True),
         fix=dict(health_cap=75.0, use_time=6.0), fill=dict(total_heal=75.0, item_weight=10.0),
         desc="Restores {total_heal:.0f} health, up to {health_cap:.0f}."),
    dict(folder="Consumable", names=["MedKit"], cls="PInstantHealData", world=f"{BP}/BP_Consumable",
         mesh=f"{MESH}/Consumables/SM_MedKit", icon=f"{ICONS}/Consumable/T_Icon_MedKit",
         name="Med Kit", set=dict(item_is_stackable=True),
         fix=dict(health_cap=100.0, use_time=8.0), fill=dict(total_heal=100.0, item_weight=20.0),
         desc="Restores {total_heal:.0f} health, up to {health_cap:.0f}."),
    dict(folder="Consumable", names=["Energy"], cls="PSlowHealData", world=f"{BP}/BP_Consumable",
         mesh=f"{MESH}/Consumables/SM_EnergyDrink", icon=f"{ICONS}/Consumable/T_Icon_EnergyDrink",
         name="Energy Drink", set=dict(item_is_stackable=True),
         fix=dict(boost_amount=40.0, use_time=4.0), fill=dict(item_weight=4.0),
         desc="Adds 40 boost. Boost slowly heals you over time."),
    dict(folder="Consumable", names=["PainKiller"], cls="PSlowHealData", world=f"{BP}/BP_Consumable",
         mesh=f"{MESH}/Consumables/SM_PainKiller", icon=f"{ICONS}/Consumable/T_Icon_PainKiller",
         name="Painkiller", set=dict(item_is_stackable=True),
         fix=dict(boost_amount=60.0, use_time=6.0), fill=dict(item_weight=10.0),
         desc="Adds 60 boost. Boost slowly heals you over time."),
    dict(folder="Consumable", names=["Adrenaline", "DA_Adrenaline"], cls="PSlowHealData", world=f"{BP}/BP_Consumable",
         mesh=f"{MESH}/Consumables/SM_Adrenaline", icon=f"{ICONS}/Consumable/T_Icon_Adrenaline",
         name="Adrenaline Syringe", set=dict(item_is_stackable=True),
         fix=dict(boost_amount=100.0, use_time=8.0), fill=dict(item_weight=20.0),
         desc="Fills boost to the maximum."),
    # ---------- Ammo
    *[dict(folder="Ammo", names=[n], cls="AmmoData", world=f"{BP}/Ammo/BP_Ammo",
           mesh=f"{MESH}/Bullets/SM_{m}", icon=f"{ICONS}/Ammo/T_Icon_{m}",
           name=title, set=dict(ammo_type=t, item_is_stackable=True), fill=dict(item_weight=w), desc=desc)
      for n, m, t, title, w, desc in (
          ("5_56", "Ammo556", AT.AMMO556, "5.56mm Ammo", 0.5, "Ammo for assault rifles such as the M416."),
          ("7_62", "Ammo762", AT.AMMO762, "7.62mm Ammo", 0.7, "Ammo for the AKM and sniper rifles."),
          ("9mm", "Ammo9mm", AT.AMMO9MM, "9mm Ammo", 0.375, "Ammo for pistols and SMGs such as the UZI."),
          ("12Gauge", "Gauge12", AT.GAUGE12, "12 Gauge Shells", 1.25, "Shells for shotguns."))],
    # ---------- Throwables
    *[dict(folder="Throwable", names=names, cls="ThrowableData", world=f"{BP}/Throwable/BP_Throwable",
           mesh=f"{MESH}/Throwables/SM_{m}", icon=f"{ICONS}/Throwables/T_{m}",
           name=title, set=dict(throwable_type=t, item_is_stackable=True),
           fill=dict(item_weight=w, throw_speed=1500.0, fuse_time=f, effect_radius=r, damage=dmg, effect_duration=dur),
           desc=desc, sound=f"{ROOT}/Sounds/{snd}", effect=f"/Game/StarterContent/Particles/{fx}")
      for (names, m, t, title, w, f, r, dmg, dur, desc), snd, fx in zip((
          (["Granade", "DA_FragGrenade"], "FragGrenade", TT.FRAG, "Frag Grenade", 12.0, 5.0, 600.0, 150.0, 0.0,
           "Explodes 5 seconds after the throw. Heavy damage nearby; walls block it."),
          (["DA_SmokeGrenade", "Smoke"], "SmokeGrenade", TT.SMOKE, "Smoke Grenade", 14.0, 3.0, 700.0, 0.0, 40.0,
           "Releases a thick smoke cloud after 3 seconds that blocks vision for 40 seconds."),
          (["DA_StunGrenade", "Stun"], "StunGrenade", TT.STUN, "Stun Grenade", 12.0, 2.5, 1000.0, 0.0, 5.0,
           "Bursts with a blinding flash after 2.5 seconds. Look away to recover faster."),
          (["Moltov", "DA_Molotov"], "Molotov", TT.MOLOTOV, "Molotov Cocktail", 18.0, 0.0, 350.0, 12.0, 10.0,
           "Shatters on impact and sets the ground on fire for 10 seconds. Armor does not help.")),
          ("SFX_FragExplode", "SFX_SmokeHiss", "SFX_StunBang", "SFX_MolotovBurst"),
          ("P_Explosion", "P_Smoke", "P_Sparks", "P_Fire"))],
]

WM = f"{MESH}/Weapons"
WI = f"{ICONS}/Weapon"
FPS = "/Game/FPS_Weapon_Bundle/Weapons/Meshes"
def gun(names, c, title, desc, world, mesh, icon, ammo, dmg, rng, rate, recoil, reload, mag, **extra):
    fill = dict(weapon_damage=dmg, weapon_range=rng, weapon_fire_rate=rate, weapon_recoil=recoil,
                weapon_reload_time=reload, weapon_magazine_size=mag, **extra)
    return dict(folder="Weapon", names=names, cls=c, world=world, mesh=mesh, icon=icon, name=title,
                keep_text=True, set=dict(ammo_type=ammo) if ammo is not None else {}, fill=fill, desc=desc)

ITEMS += [
    gun(["AK-47"], "GunData", "AKM", "Hard-hitting 7.62mm assault rifle with strong recoil.", f"{BP}/Weapon/BP_AR",
        f"{FPS}/Ka47/SM_KA47_X", f"{WI}/T_Icon_AK47", AT.AMMO762, 49.0, 40000.0, 10.0, 0.8, 2.9, 30.0),
    gun(["DA_M416", "M416"], "GunData", "M416", "Steady 5.56mm assault rifle that is easy to control.", f"{BP}/Weapon/BP_AR",
        f"{FPS}/AR4/SM_AR4_X", f"{WI}/T_Icon_M416", AT.AMMO556, 43.0, 50000.0, 11.7, 0.5, 2.1, 30.0),
    gun(["Pistol"], "GunData", "UZI", "Very fast-firing 9mm sidearm for close range.", f"{BP}/Weapon/BP_Pistol",
        f"{FPS}/SMG11/SM_SMG11_X", f"{WI}/T_Icon_UZI", AT.AMMO9MM, 26.0, 10000.0, 20.0, 0.3, 3.1, 25.0),
    gun(["Shotgun"], "ShotgunData", "Pump Shotgun", "Fires 9 pellets per shot. Deadly up close.", f"{BP}/Weapon/BP_Shotgun",
        f"{WM}/SM_Shotgun", f"{WI}/T_Icon_Shotgun", AT.GAUGE12, 26.0, 3000.0, 1.1, 1.0, 4.0, 5.0,
        pellet_count=9, pellet_spread=5.0),
    gun(["DA_SniperRifle", "Sniper"], "GunData", "Sniper Rifle", "Bolt-action 7.62mm rifle. One shot, big damage.", f"{BP}/Weapon/BP_Sniper",
        f"{WM}/SM_SniperRifle", f"{WI}/T_Icon_SniperRifle", AT.AMMO762, 79.0, 80000.0, 0.5, 1.0, 4.0, 5.0),
    dict(folder="Weapon", names=["Knife"], cls="MeleeData", world=f"{BP}/Weapon/BP_Melee",
         mesh=f"{FPS}/M9_Knife/SM_M9_Knife_X", icon=f"{WI}/T_Icon_Knife", name="Knife", keep_text=True,
         fill=dict(weapon_damage=60.0, weapon_range=150.0, swing_rate=1.5), desc="Close-range melee weapon."),
]

# ---------- Extra fields so nothing shows as None / 0 in the editor
def _proj(n):
    return unreal.load_class(None, f"/Script/PUBGInventory.{n}")
use_loop = obj(f"{ROOT}/Sounds/SFX_UseLoop")
THROWN = {"Frag Grenade": "FragProjectile", "Smoke Grenade": "SmokeProjectile",
          "Stun Grenade": "StunProjectile", "Molotov Cocktail": "MolotovProjectile"}
STACK = {"Bandage": 20, "First Aid Kit": 5, "Med Kit": 3, "Energy Drink": 10, "Painkiller": 10, "Adrenaline Syringe": 5,
         "5.56mm Ammo": 300, "7.62mm Ammo": 300, "9mm Ammo": 300, "12 Gauge Shells": 100,
         "Frag Grenade": 10, "Smoke Grenade": 10, "Stun Grenade": 10, "Molotov Cocktail": 10}
for it in ITEMS:
    fill, fix = it.setdefault("fill", {}), it.setdefault("fix", {})
    fill["item_stack_size"] = STACK.get(it["name"], 1)  # 1 = one per slot (armor, bags, weapons)
    if it["name"] in THROWN:
        fix["thrown_class"] = _proj(THROWN[it["name"]])
    if it["cls"] in ("PInstantHealData", "PSlowHealData") and use_loop:
        fill["use_sound"] = use_loop
    if it["name"] == "First Aid Kit":
        fix["item_weight"] = 10.0
    if it["name"] == "Med Kit":
        fix["item_weight"] = 20.0

def is_empty(v):
    if v is None:
        return True
    if isinstance(v, unreal.Text):
        return v.is_empty() or len(str(v).strip()) < 3
    if isinstance(v, (int, float)) and not isinstance(v, bool):
        return v == 0
    return False

def same(a, b):
    if isinstance(a, float) or isinstance(b, float):
        return abs(float(a) - float(b)) < 1e-4
    return a == b

def show(v):
    if v is None:
        return "-"
    if isinstance(v, unreal.Object):
        return v.get_name()
    if isinstance(v, type) or hasattr(v, "get_name"):
        try:
            return v.get_name()
        except Exception:
            pass
    return str(v)

report, art_missing, created_list = [], [], []

def find(item):
    for n in item["names"]:
        p = f"{DA}/{item['folder']}/{n}"
        if eal.does_asset_exist(p):
            return eal.load_asset(p), False
    c = cls(item["cls"])
    f = unreal.DataAssetFactory()
    f.set_editor_property("data_asset_class", c)
    a = tools.create_asset(item["names"][0], f"{DA}/{item['folder']}", c, f)
    created_list.append(f"{item['folder']}/{item['names'][0]}")
    return a, True

for item in ITEMS:
    asset, created = find(item)
    if not asset:
        report.append(f"| {item['names'][0]} | could not create | |")
        continue
    changes = []

    def put(prop, value, mode):
        try:
            old = asset.get_editor_property(prop)
        except Exception as e:
            changes.append(f"{prop}: not found ({e})")
            return
        need = {"set": not same(old, value) if not isinstance(value, unreal.Text) else True,
                "fill": is_empty(old) or created,
                "fix": not same(old, value)}[mode]
        if need and value is not None and not (not isinstance(value, unreal.Text) and same(old, value)):
            asset.set_editor_property(prop, value)
            changes.append(f"{prop}: {show(old)} -> {show(value)}")

    for k, v in item.get("set", {}).items():
        put(k, v, "set")
    for k, v in item.get("fill", {}).items():
        put(k, v, "fill")
    for k, v in item.get("fix", {}).items():
        put(k, v, "fix")

    # Name and description: rewritten for inventory items; on weapons only filled when empty
    keep = item.get("keep_text", False)
    old_name = str(asset.get_editor_property("item_name"))
    if old_name.strip() != item["name"] and (not keep or is_empty(asset.get_editor_property("item_name"))):
        asset.set_editor_property("item_name", unreal.Text(item["name"]))
        changes.append(f"item_name: '{old_name}' -> '{item['name']}'")
    vals = {k: asset.get_editor_property(k) for k in re.findall(r"{(\w+)", item["desc"])}
    desc = item["desc"].format(**vals)
    old_desc = str(asset.get_editor_property("item_description"))
    if old_desc != desc and (not keep or is_empty(asset.get_editor_property("item_description"))):
        asset.set_editor_property("item_description", unreal.Text(desc))
        changes.append(f"item_description: '{old_desc}' -> '{desc}'")

    # Art and world class: only filled when empty, never replaced
    for prop, path in (("item_mesh", item["mesh"]), ("item_icon", item["icon"])):
        if asset.get_editor_property(prop) is None:
            a = obj(path)
            if a:
                asset.set_editor_property(prop, a)
                changes.append(f"{prop}: - -> {a.get_name()}")
            else:
                art_missing.append(f"{item['name']}: {prop} ({path.rsplit('/', 1)[1]})")
    if asset.get_editor_property("world_item_class") is None:
        c = bp_class(item["world"])
        if c:
            asset.set_editor_property("world_item_class", c)
            changes.append(f"world_item_class: - -> {c.get_name()}")
        else:
            art_missing.append(f"{item['name']}: World Item Class blueprint ({item['world']})")

    if item["cls"] == "ThrowableData":
        for prop, path, what in (("detonate_sound", item["sound"], "Detonate Sound"),
                                 ("detonate_effect", item["effect"], "Detonate Effect (add Starter Content for it)")):
            if asset.get_editor_property(prop) is None:
                a = obj(path)
                if a:
                    asset.set_editor_property(prop, a)
                    changes.append(f"{prop}: - -> {a.get_name()}")
                else:
                    art_missing.append(f"{item['name']}: {what} ({path.rsplit('/', 1)[1]})")

    eal.save_loaded_asset(asset)
    state = "CREATED" if created else ("updated" if changes else "ok")
    unreal.log(f"[Items] {asset.get_name()} {state}: {'; '.join(changes) if changes else 'nothing to change'}")
    report.append(f"| {item['folder']}/{asset.get_name()} | {state} | {'<br>'.join(changes) if changes else '-'} |")

# ---------- Any other item data asset not in the list above
known = {f"{i['folder']}/{n}" for i in ITEMS for n in i["names"]}
extra = []
for path in eal.list_assets(DA, recursive=True, include_folder=False):
    rel = path.split("/DataAssets/", 1)[1].split(".")[0]
    if rel not in known:
        extra.append(rel)

lines = ["# Data asset report", "",
         f"Created: {', '.join(created_list) or 'nothing'}", "",
         "| Asset | State | Changes |", "|---|---|---|", *report, "",
         "## Art or assets still missing", *([f"- {m}" for m in art_missing] or ["- none"]), "",
         "## Other data assets not in the expected list", *([f"- {e}" for e in extra] or ["- none"])]
out = os.path.join(unreal.Paths.project_saved_dir(), "DataAssetReport.md")
with open(out, "w", encoding="utf-8") as fh:
    fh.write("\n".join(lines) + "\n")
unreal.log(f"[Items] Done. Report written to {out}")
