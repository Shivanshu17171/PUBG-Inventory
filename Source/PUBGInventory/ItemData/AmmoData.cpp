// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemData/AmmoData.h"

void UAmmoData::GetDetailLines(TArray<FText>& OutLines) const
{
	Super::GetDetailLines(OutLines);
	if (AmmoType == EAmmoType::None) return;
	OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "AmmoCaliber", "Caliber: {0}"),
		StaticEnum<EAmmoType>()->GetDisplayNameTextByValue(static_cast<int64>(AmmoType))));
}

UAmmoData::UAmmoData()
{
	bItemIsStackable = true;
	ItemStackSize = 0;
	ItemWeight = 0.5f;
}

void UAmmoData::ApplyTypeDefaults()
{
	switch (AmmoType)
	{
	case EAmmoType::Ammo556: ItemWeight = 0.5f; break;
	case EAmmoType::Ammo762: ItemWeight = 0.7f; break;
	case EAmmoType::Ammo9mm: ItemWeight = 0.375f; break;
	case EAmmoType::Gauge12: ItemWeight = 1.25f; break;
	default: break;
	}
}

#if WITH_EDITOR
void UAmmoData::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (PropertyChangedEvent.GetMemberPropertyName() == GET_MEMBER_NAME_CHECKED(UAmmoData, AmmoType)) ApplyTypeDefaults();
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif
