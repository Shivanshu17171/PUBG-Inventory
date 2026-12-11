// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemData/AmmoData.h"

void UAmmoData::GetDetailLines(TArray<FText>& OutLines) const
{
	Super::GetDetailLines(OutLines);
	if (AmmoType == EAmmoType::None) return;
	OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "AmmoCaliber", "Caliber: {0}"),
		StaticEnum<EAmmoType>()->GetDisplayNameTextByValue(static_cast<int64>(AmmoType))));
}
