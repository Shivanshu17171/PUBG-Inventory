// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemData/ThrowableData.h"

void UThrowableData::GetDetailLines(TArray<FText>& OutLines) const
{
	Super::GetDetailLines(OutLines);
	OutLines.Add(StaticEnum<EThrowableType>()->GetDisplayNameTextByValue(static_cast<int64>(ThrowableType)));
	OutLines.Add(NSLOCTEXT("PUBGInventory", "ThrowableNotUsable", "Can't be thrown yet"));
}
