// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemData/PProtectionItemData.h"

void UPProtectionItemData::GetDetailLines(TArray<FText>& OutLines) const
{
	Super::GetDetailLines(OutLines);
	OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "ArmorLevel", "Level {0} {1}"), FText::AsNumber(Level),
		StaticEnum<EArmorType>()->GetDisplayNameTextByValue(static_cast<int64>(ArmorType))));
	OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "ArmorReduction", "Damage reduction: {0}%"),
		FText::AsNumber(FMath::RoundToInt32(GetDamageReduction() * 100.f))));
	OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "ArmorDurability", "Max durability: {0}"), FText::AsNumber(TotalShieldMultiplier)));
}

float UPProtectionItemData::GetDamageReduction() const
{
	if (DamageReduction > 0.f) return DamageReduction;
	switch (Level)
	{
	case 1:  return 0.30f;
	case 2:  return 0.40f;
	default: return Level >= 3 ? 0.55f : 0.f;
	}
}

void UPProtectionItemData::ApplyLevelDefaults()
{
	const int32 LevelIndex = FMath::Clamp(Level, 1, 3) - 1;
	static const int32 HelmetDurability[] = { 80, 150, 230 };
	static const int32 VestDurability[] = { 200, 220, 250 };
	static const float Reduction[] = { 0.30f, 0.40f, 0.55f };

	TotalShieldMultiplier = ArmorType == EArmorType::Helmet ? HelmetDurability[LevelIndex] : VestDurability[LevelIndex];
	DamageReduction = Reduction[LevelIndex];
}

#if WITH_EDITOR
void UPProtectionItemData::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	const FName Changed = PropertyChangedEvent.GetMemberPropertyName();
	if (Changed == GET_MEMBER_NAME_CHECKED(UPProtectionItemData, Level) || Changed == GET_MEMBER_NAME_CHECKED(UPProtectionItemData, ArmorType))
	{
		ApplyLevelDefaults();
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif
