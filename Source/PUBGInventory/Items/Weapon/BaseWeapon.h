// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemDefinition/ItemDefinition.h"
#include "ItemData/WeaponData.h"
#include "BaseWeapon.generated.h"

/**
 * 
 */
USTRUCT(BlueprintType)

struct FWeaponReadWriteData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	float CurrentBulletsInMag;

};
UCLASS()
class PUBGINVENTORY_API ABaseWeapon : public AItemDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	class UWeaponData* WeaponItemData;

	
};
