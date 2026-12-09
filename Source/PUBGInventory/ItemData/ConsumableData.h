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
};
