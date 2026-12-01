// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/Consumable.h"
#include "ItemData/PInstantHealData.h"
#include "InstantHeal.generated.h"

/**
 * 
 */
UCLASS()
class PUBGINVENTORY_API AInstantHeal : public AConsumable
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	class UPInstantHealData* IntantHealData;
	
};
