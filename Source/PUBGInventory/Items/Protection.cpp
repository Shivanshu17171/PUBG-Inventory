// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Protection.h"
#include "ItemData/PProtectionItemData.h"

void AProtection::SetItemStaticMesh()
{
	Mesh->SetStaticMesh(ProtectionItemData->ItemMesh);
}
