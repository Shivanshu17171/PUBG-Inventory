// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Bag.h"
#include "ItemData/PBagData.h"

UCoreItemData* ABag::GetItemData() const
{
	return BagData;
}

bool ABag::ApplyItemData(UCoreItemData* NewData)
{
	UPBagData* TypedData = Cast<UPBagData>(NewData);
	if (NewData && !TypedData) return false;
	BagData = TypedData;
	return true;
}
