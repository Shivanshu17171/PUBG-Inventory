// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/CoreItemData.h"
#include "Enums/ArmorType.h"
#include "PProtectionItemData.generated.h"


/**
 * 
 */
UCLASS()
class PUBGINVENTORY_API UPProtectionItemData : public UCoreItemData
{
	GENERATED_BODY()
public:
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TotalShieldMultiplier;

	

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EArmorType ArmorType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Level = 1;

	virtual void GetDetailLines(TArray<FText>& OutLines) const override;





	


};
