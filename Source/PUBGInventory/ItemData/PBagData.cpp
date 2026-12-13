// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemData/PBagData.h"

void UPBagData::GetDetailLines(TArray<FText>& OutLines) const
{
	Super::GetDetailLines(OutLines);
	FNumberFormattingOptions OneDecimal;
	OneDecimal.MaximumFractionalDigits = 1;
	OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "BagLevel", "Level {0} backpack"), FText::AsNumber(Level)));
	OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "BagCapacity", "Capacity: {0}"), FText::AsNumber(WeightThisBagCanCarry, &OneDecimal)));
}

void UPBagData::ApplyLevelDefaults()
{
	WeightThisBagCanCarry = Level <= 1 ? 150.f : (Level == 2 ? 200.f : 250.f);
}

#if WITH_EDITOR
void UPBagData::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (PropertyChangedEvent.GetMemberPropertyName() == GET_MEMBER_NAME_CHECKED(UPBagData, Level)) ApplyLevelDefaults();
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif
