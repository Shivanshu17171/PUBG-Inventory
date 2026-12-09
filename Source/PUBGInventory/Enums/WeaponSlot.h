// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "WeaponSlot.generated.h"

/** Weapon slots in the inventory. Each slot has its own socket on the character. */
UENUM(BlueprintType)
enum class EWeaponSlot : uint8
{
	Primary,
	Secondary,
	Pistol,
	Melee
};
