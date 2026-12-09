// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/Weapon/GunWeapon.h"
#include "Pistol.generated.h"

/** Single shot. Goes in the Pistol slot only. */
UCLASS()
class PUBGINVENTORY_API APistol : public AGunWeapon
{
	GENERATED_BODY()

public:
	virtual TArray<EWeaponSlot> GetAllowedSlots() const override;
	virtual void Fire() override;
};
