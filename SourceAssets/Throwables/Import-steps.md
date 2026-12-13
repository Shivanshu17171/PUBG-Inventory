# Throwable 3D models and icons: import steps

Files (in C:\PUBG-Inventory\SourceAssets\Throwables):
- SM_FragGrenade.fbx, SM_SmokeGrenade.fbx, SM_StunGrenade.fbx, SM_Molotov.fbx: real-world size, pivot at the bottom center, materials included
- T_FragGrenade.png, T_SmokeGrenade.png, T_StunGrenade.png, T_Molotov.png: 256x256 icons with transparent background
- build.py: the Blender script that made them (run it with Blender to tweak shapes or colors)

Made from scratch for this project, so there are no license limits.

## Import
1. Content Browser: make a folder Content/PUBGInventory/Assets/Throwables.
2. Drag the 4 .fbx files in. In the FBX dialog: Import Mesh on, Skeletal Mesh off, Import Materials on,
   Material Import Method: Create New Materials. Click Import All.
3. Drag the 4 .png files into the same folder. Open each texture and set Texture Group: UI and
   Compression Settings: UserInterface2D (RGBA) so the icon stays sharp.

## Assign
Open each throwable data asset (DA_FragGrenade, DA_SmokeGrenade, DA_StunGrenade, DA_Molotov):
- Item Mesh = the matching SM_ mesh
- Item Icon = the matching T_ texture
Save. The world pickup (BP_Throwable) and the thrown grenade both use the data's mesh, and the bag, slots and
nearby list use the icon.

The molotov glass is a little see-through only if the material is set to Translucent; it looks fine opaque too.
