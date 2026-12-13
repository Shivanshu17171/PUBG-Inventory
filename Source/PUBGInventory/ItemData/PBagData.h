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

		
	/** Capacity (level 1: 150, level 2: 200, level 3: 250, filled in when Level changes) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float WeightThisBagCanCarry = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Level = 1;

	virtual void GetDetailLines(TArray<FText>& OutLines) const override;

	/** Sets the capacity for the Level */
	void ApplyLevelDefaults();

#if WITH_EDITOR
	/** Changing the type/level in the editor fills in its default values */
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif






};
