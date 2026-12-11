// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemData/ConsumableData.h"
#include "ActorComponents/InventoryComponent.h"

bool UConsumableData::UseItem(UInventoryComponent* Inventory) const
{
	// Healing comes in the "use item" step. Until then nothing is used up.
	if (Inventory)
	{
		Inventory->PrintInventoryMessage(FString::Printf(TEXT("Use %s: not implemented yet"), *ItemName.ToString()), FColor::Yellow);
	}
	return false;
}
