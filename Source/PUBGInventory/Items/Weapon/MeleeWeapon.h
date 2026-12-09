// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/Weapon/BaseWeapon.h"
#include "MeleeWeapon.generated.h"

/** Knife: no ammo, swings. Goes in the Melee slot only. */
UCLASS()
class PUBGINVENTORY_API AMeleeWeapon : public ABaseWeapon
{
	GENERATED_BODY()

public:
	virtual TArray<EWeaponSlot> GetAllowedSlots() const override;

	/** Weapon Item Data as melee data (null if a wrong data type is assigned) */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	class UMeleeData* GetMeleeData() const;

	virtual void Fire() override;

protected:
	/** Only accepts UMeleeData */
	virtual bool ApplyItemData(UCoreItemData* NewData) override;
};
