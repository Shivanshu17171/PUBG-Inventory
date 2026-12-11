// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemData/GunData.h"

void UGunData::GetDetailLines(TArray<FText>& OutLines) const
{
	Super::GetDetailLines(OutLines);
	if (AmmoType != EAmmoType::None)
	{
		OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "GunAmmo", "Uses {0} ammo"),
			StaticEnum<EAmmoType>()->GetDisplayNameTextByValue(static_cast<int64>(AmmoType))));
	}
	OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "GunMagazine", "Magazine: {0}"),
		FText::AsNumber(FMath::RoundToInt32(WeaponMagazineSize))));
}
