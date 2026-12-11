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
