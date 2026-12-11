// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Throwable.h"
#include "ItemData/ThrowableData.h"

UCoreItemData* AThrowable::GetItemData() const
{
	return ThrowableData;
}

bool AThrowable::ApplyItemData(UCoreItemData* NewData)
{
	UThrowableData* TypedData = Cast<UThrowableData>(NewData);
	if (NewData && !TypedData) return false;
	ThrowableData = TypedData;
	return true;
}
