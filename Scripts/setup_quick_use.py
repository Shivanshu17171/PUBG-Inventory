"""
Sets up the quick-use keys: 4 = use the quick heal, 5 = next heal, 6 = next throwable.
Run it after building the C++ (the controller needs the new Use Heal / Next Heal / Next Throwable fields):
Tools > Execute Python Script... > pick this file. Safe to run again.
It creates IA_UseHeal, IA_NextHeal, IA_NextThrowable, maps them in IMC_Default and sets them on
BP_ThirdPersonPlayerController.
"""
import unreal

ACTIONS_DIR = "/Game/Input/Actions"
IMC_PATH = "/Game/Input/IMC_Default"
CONTROLLER_BP = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonPlayerController"
SETUP = [  # (asset name, key, controller property)
    ("IA_UseHeal", "Four", "use_heal_action"),
    ("IA_NextHeal", "Five", "next_heal_action"),
    ("IA_NextThrowable", "Six", "next_throwable_action"),
]

eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


def get_or_create_action(name):
    path = f"{ACTIONS_DIR}/{name}"
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    factory = unreal.InputAction_Factory()
    action = tools.create_asset(name, ACTIONS_DIR, unreal.InputAction, factory)
    action.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
    eal.save_loaded_asset(action)
    unreal.log(f"[QuickUse] Created {path}")
    return action


def mapped_actions(imc):
    """Actions already mapped in the context (5.6 keeps them in default_key_mappings, older versions in mappings)"""
    for prop in ("mappings",):
        try:
            return [m.get_editor_property("action") for m in imc.get_editor_property(prop)]
        except Exception:
            pass
    try:
        return [m.get_editor_property("action")
                for m in imc.get_editor_property("default_key_mappings").get_editor_property("mappings")]
    except Exception:
        return []


imc = eal.load_asset(IMC_PATH)
bp = eal.load_asset(CONTROLLER_BP)
cdo = unreal.get_default_object(bp.generated_class()) if bp else None

for name, key_name, prop in SETUP:
    action = get_or_create_action(name)

    if imc and action not in mapped_actions(imc):
        key = unreal.Key()
        key.set_editor_property("key_name", key_name)
        imc.map_key(action, key)
        unreal.log(f"[QuickUse] Mapped {name} to {key_name} in IMC_Default")

    if cdo:
        try:
            cdo.set_editor_property(prop, action)
            unreal.log(f"[QuickUse] Set {prop} on the player controller")
        except Exception as e:
            unreal.log_error(f"[QuickUse] Could not set {prop} (build the C++ first): {e}")

if imc:
    eal.save_loaded_asset(imc, False)
if bp:
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    eal.save_loaded_asset(bp, False)
unreal.log("[QuickUse] Done: 4 uses the quick heal, 5 picks the next heal, 6 picks the next throwable, G throws.")
