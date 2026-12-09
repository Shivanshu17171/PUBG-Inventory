// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Weapon/Shotgun.h"

#include "ItemData/ShotgunData.h"

UShotgunData* AShotgun::GetShotgunData() const
{
	return Cast<UShotgunData>(WeaponItemData);
}

void AShotgun::Fire()
{
	// Fire logic comes in the fire step
}

bool AShotgun::ApplyItemData(UCoreItemData* NewData)
{
	if (NewData && !Cast<UShotgunData>(NewData)) return false;
	return Super::ApplyItemData(NewData);
}
