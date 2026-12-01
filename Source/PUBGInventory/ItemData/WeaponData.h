// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/CoreItemData.h"
#include "WeaponData.generated.h"

/**
 * 
 */
UCLASS()
class PUBGINVENTORY_API UWeaponData : public UCoreItemData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	float WeaponFireRate;

	UPROPERTY(EditAnywhere)
	float WeaponDamage;

	UPROPERTY(EditAnywhere)
	float WeaponRange;

	UPROPERTY(EditAnywhere)
	float WeaponRecoil;

	UPROPERTY(EditAnywhere)
	float WeaponReloadTime;

	UPROPERTY(EditAnywhere)
	float WeaponMagazineSize;
		
};
