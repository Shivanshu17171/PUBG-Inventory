// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/Weapon/GunWeapon.h"
#include "SniperRifle.generated.h"

/** Single shot with a bolt delay between shots */
UCLASS()
class PUBGINVENTORY_API ASniperRifle : public AGunWeapon
{
	GENERATED_BODY()

public:
	virtual void Fire() override;
};
