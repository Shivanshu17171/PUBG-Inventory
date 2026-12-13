# Adrenaline Syringe: import steps

Files (C:\PUBG-Inventory\SourceAssets\Consumables): SM_Adrenaline.fbx (real size, lies on its side, pivot at bottom
center, materials included), T_Icon_Adrenaline.png (256x256, transparent), build_adrenaline.py (Blender script).

1. Drag SM_Adrenaline.fbx into Content/PUBGInventory/Assets/ItemMesh/Consumables
   (Skeletal Mesh off, Import Materials on, Create New Materials). Keep the name SM_Adrenaline.
2. Drag T_Icon_Adrenaline.png into Content/PUBGInventory/Assets/ItemIcons/Consumable.
   Open it: Texture Group UI, Compression UserInterface2D (RGBA). Keep the name T_Icon_Adrenaline.
3. Run Tools > Execute Python Script > C:\PUBG-Inventory\Scripts\complete_data_assets.py.
   It creates the Adrenaline data asset and finds the mesh and icon by these names.
