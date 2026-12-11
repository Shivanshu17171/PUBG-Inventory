// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/WeaponData.h"
#include "Enums/AmmoType.h"
#include "GunData.generated.h"

/** Data shared by all guns (AR, pistol, sniper, shotgun) */
UCLASS()
class PUBGINVENTORY_API UGunData : public UWeaponData
{
	GENERATED_BODY()

public:
	/** Ammo this gun uses from the bag */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gun")
	EAmmoType AmmoType = EAmmoType::None;

	/** Shots per second */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gun")
	float WeaponFireRate;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gun")
	float WeaponRecoil;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gun")
	float WeaponReloadTime;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gun")
	float WeaponMagazineSize;

	virtual void GetDetailLines(TArray<FText>& OutLines) const override;
};
