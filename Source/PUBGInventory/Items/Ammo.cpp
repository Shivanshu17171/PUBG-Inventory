// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Ammo.h"
#include "ItemData/AmmoData.h"

UCoreItemData* AAmmo::GetItemData() const
{
	return AmmoData;
}

bool AAmmo::ApplyItemData(UCoreItemData* NewData)
{
	UAmmoData* TypedData = Cast<UAmmoData>(NewData);
	if (NewData && !TypedData) return false;
	AmmoData = TypedData;
	return true;
}
