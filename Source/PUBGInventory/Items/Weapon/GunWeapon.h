// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/Weapon/BaseWeapon.h"
#include "ItemData/GunData.h"
#include "GunWeapon.generated.h"

/** State of one gun (changes during play, unlike the data asset) */
USTRUCT(BlueprintType)
struct FWeaponReadWriteData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CurrentBulletsInMag = 0.f;
};

/** Shared gun logic: magazine, ammo, reload, fire rate (added with the fire step) */
UCLASS(Abstract)
class PUBGINVENTORY_API AGunWeapon : public ABaseWeapon
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FWeaponReadWriteData WeaponReadWriteData;

	/** Weapon Item Data as gun data (null if a wrong data type is assigned) */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	UGunData* GetGunData() const;

protected:
	/** Only accepts UGunData (or a child like UShotgunData) */
	virtual bool ApplyItemData(UCoreItemData* NewData) override;
};
