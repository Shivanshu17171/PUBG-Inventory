// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Consumable.h"
#include "ItemData/ConsumableData.h"

UCoreItemData* AConsumable::GetItemData() const
{
	return ConsumableData;
}

bool AConsumable::ApplyItemData(UCoreItemData* NewData)
{
	UConsumableData* TypedData = Cast<UConsumableData>(NewData);
	if (NewData && !TypedData) return false;
	ConsumableData = TypedData;
	return true;
}
