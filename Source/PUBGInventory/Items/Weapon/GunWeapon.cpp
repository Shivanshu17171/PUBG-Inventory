// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Weapon/GunWeapon.h"


void AGunWeapon::BeginPlay()
{
	Super::BeginPlay();

	// PUBG Mobile style: a gun in the world starts with a full magazine
	if (const UGunData* GunData = GetGunData(); GunData && WeaponReadWriteData.CurrentBulletsInMag <= 0)
	{
		WeaponReadWriteData.CurrentBulletsInMag = FMath::RoundToInt32(GunData->WeaponMagazineSize);
	}
}

UGunData* AGunWeapon::GetGunData() const
{
	return Cast<UGunData>(WeaponItemData);
}

bool AGunWeapon::ApplyItemData(UCoreItemData* NewData)
{
	if (NewData && !Cast<UGunData>(NewData)) return false;
	return Super::ApplyItemData(NewData);
}
