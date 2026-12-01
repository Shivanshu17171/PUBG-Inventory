// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Enums/ConsumableType.h"
#include "ConsumableData.generated.h"

/**
 * 
 */
UCLASS()
class PUBGINVENTORY_API UConsumableData : public UPrimaryDataAsset
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	EConsumableType ConsumableType;

	UPROPERTY(EditAnywhere)
	float TotalHeal;
	
};
