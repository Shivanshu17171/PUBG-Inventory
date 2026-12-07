// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/CoreItemData.h"
#include "Enums/ConsumableType.h"
#include "ConsumableData.generated.h"

/**
 * 
 */
UCLASS()
class PUBGINVENTORY_API UConsumableData : public UCoreItemData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere)
	EConsumableType ConsumableType;

	UPROPERTY(EditAnywhere)
	float TotalHeal;
	
};
