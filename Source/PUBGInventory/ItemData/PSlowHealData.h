// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/ConsumableData.h"
#include "Enums/DurationHealType.h"
#include "PSlowHealData.generated.h"

/**
 * 
 */
UCLASS()
class PUBGINVENTORY_API UPSlowHealData : public UConsumableData
{
	GENERATED_BODY()
public:

	UPROPERTY(EditAnywhere)
	float HealDuration;

	UPROPERTY(EditAnywhere)
	float HealAmountPerDuration;

	UPROPERTY(EditAnywhere)	
	EDurationHealType DurationHealType;
	
};
