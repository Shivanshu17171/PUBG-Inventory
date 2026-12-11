// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/CoreItemData.h"
#include "PBagData.generated.h"

/**
 * 
 */
UCLASS(BlueprintType)
class PUBGINVENTORY_API UPBagData : public UCoreItemData
{
	GENERATED_BODY()

public:

		
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float WeightThisBagCanCarry = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Level = 1;

	virtual void GetDetailLines(TArray<FText>& OutLines) const override;





};
