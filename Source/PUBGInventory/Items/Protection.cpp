// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemData/PProtectionItemData.h"
#include "Items/Protection.h"


void AProtection::BeginPlay()
{
	Super::BeginPlay();
	SetItemStaticMesh();
	if (ArmorData && ArmorUpdateData.CurrentShieldMultiplier <= 0)
	{
		ArmorUpdateData.CurrentShieldMultiplier = ArmorData->TotalShieldMultiplier;
	}
}


void AProtection::SetItemStaticMesh()
{
	if (Mesh && ArmorData)
	{
		Mesh->SetStaticMesh(ArmorData->ItemMesh);
	}
}
