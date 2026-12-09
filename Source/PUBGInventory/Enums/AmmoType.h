// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AmmoType.generated.h"

/** Ammo calibers. Each gun uses one type (UGunData::AmmoType). */
UENUM(BlueprintType)
enum class EAmmoType : uint8
{
	None,
	Ammo556		UMETA(DisplayName = "5.56mm"),
	Ammo762		UMETA(DisplayName = "7.62mm"),
	Ammo9mm		UMETA(DisplayName = "9mm"),
	Gauge12		UMETA(DisplayName = "12 Gauge")
};
