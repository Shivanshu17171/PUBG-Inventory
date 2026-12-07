// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/ConsumableData.h"
#include "Enums/InstantHealType.h"
#include "PInstantHealData.generated.h"

/**
 * 
 */
UCLASS()
class PUBGINVENTORY_API UPInstantHealData : public UConsumableData
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere)
	EInstantHealType HealType;
	
	
};
