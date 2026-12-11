// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/CoreItemData.h"
#include "ConsumableData.generated.h"

/**
 * Base data for heal items. Do not use directly: create a PInstantHealData or PSlowHealData asset.
 * The data class decides how the item heals (instant or step by step).
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UConsumableData : public UCoreItemData
{
	GENERATED_BODY()

public:
	/** Total health this item restores */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heal")
	float TotalHeal;

	/**
	 * Auto-pickup keeps picking this item up until the bag holds this many (0 = never auto-pick).
	 * More can still be picked up with F or from the nearby list.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup", meta = (ClampMin = "0"))
	int32 AutoPickupLimit = 5;

	virtual bool CanBeUsed() const override { return true; }

	/** Heals the player (not implemented yet: only prints a message and uses nothing) */
	virtual bool UseItem(UInventoryComponent* Inventory) const override;
};
