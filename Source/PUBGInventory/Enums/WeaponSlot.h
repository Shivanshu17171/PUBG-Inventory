// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "WeaponSlot.generated.h"

/** Weapon slots in the inventory. Add Pistol, Melee, ... here later. */
UENUM(BlueprintType)
enum class EWeaponSlot : uint8
{
	Primary,
	Secondary
};
