// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "InventoryData.generated.h"

/**
 * 
 */
UCLASS()
class PUBGINVENTORY_API UInventoryData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere)
	float MaxBagCount;

	UPROPERTY(EditAnywhere)
	float MaxPrimaryGunCount;

	UPROPERTY(EditAnywhere)
	float MaxSecondaryGunCount;

	
	
};
