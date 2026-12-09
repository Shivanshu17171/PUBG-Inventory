// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Protection.h"
#include "ItemData/PProtectionItemData.h"


void AProtection::BeginPlay()
{
	Super::BeginPlay();

	// A new armor piece starts at full durability
	if (ArmorData && ArmorUpdateData.CurrentShieldMultiplier <= 0)
	{
		ArmorUpdateData.CurrentShieldMultiplier = ArmorData->TotalShieldMultiplier;
	}
}

UCoreItemData* AProtection::GetItemData() const
{
	return ArmorData;
}

bool AProtection::ApplyItemData(UCoreItemData* NewData)
{
	UPProtectionItemData* TypedData = Cast<UPProtectionItemData>(NewData);
	if (NewData && !TypedData) return false;
	ArmorData = TypedData;
	return true;
}
