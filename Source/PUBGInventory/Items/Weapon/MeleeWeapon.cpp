// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Weapon/MeleeWeapon.h"

#include "ItemData/MeleeData.h"

TArray<EWeaponSlot> AMeleeWeapon::GetAllowedSlots() const
{
	return { EWeaponSlot::Melee };
}

UMeleeData* AMeleeWeapon::GetMeleeData() const
{
	return Cast<UMeleeData>(WeaponItemData);
}

void AMeleeWeapon::Fire()
{
	// Fire logic comes in the fire step
}

bool AMeleeWeapon::ApplyItemData(UCoreItemData* NewData)
{
	if (NewData && !Cast<UMeleeData>(NewData)) return false;
	return Super::ApplyItemData(NewData);
}
