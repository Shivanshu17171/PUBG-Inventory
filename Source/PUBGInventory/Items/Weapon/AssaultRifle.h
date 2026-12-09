// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/Weapon/GunWeapon.h"
#include "AssaultRifle.generated.h"

/** Full auto: fires while the button is held */
UCLASS()
class PUBGINVENTORY_API AAssaultRifle : public AGunWeapon
{
	GENERATED_BODY()

public:
	virtual void Fire() override;
};
