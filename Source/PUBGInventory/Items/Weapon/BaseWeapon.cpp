// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Weapon/BaseWeapon.h"


TArray<EWeaponSlot> ABaseWeapon::GetAllowedSlots() const
{
	// Main weapons: Primary first, then Secondary
	return { EWeaponSlot::Primary, EWeaponSlot::Secondary };
}

void ABaseWeapon::Fire()
{
}

UCoreItemData* ABaseWeapon::GetItemData() const
{
	return WeaponItemData;
}

bool ABaseWeapon::ApplyItemData(UCoreItemData* NewData)
{
	UWeaponData* TypedData = Cast<UWeaponData>(NewData);
	if (NewData && !TypedData) return false;
	WeaponItemData = TypedData;
	return true;
}
