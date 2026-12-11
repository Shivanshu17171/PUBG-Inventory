// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemData/PProtectionItemData.h"

void UPProtectionItemData::GetDetailLines(TArray<FText>& OutLines) const
{
	Super::GetDetailLines(OutLines);
	OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "ArmorLevel", "Level {0} {1}"), FText::AsNumber(Level),
		StaticEnum<EArmorType>()->GetDisplayNameTextByValue(static_cast<int64>(ArmorType))));
	OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "ArmorDurability", "Max durability: {0}"), FText::AsNumber(TotalShieldMultiplier)));
}
