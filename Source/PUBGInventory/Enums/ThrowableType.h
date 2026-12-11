// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ThrowableType.generated.h"

/** Kinds of throwables. Only stored in the bag for now; throwing them is not part of this project yet. */
UENUM(BlueprintType)
enum class EThrowableType : uint8
{
	Frag		UMETA(DisplayName = "Frag Grenade"),
	Smoke		UMETA(DisplayName = "Smoke Grenade"),
	Stun		UMETA(DisplayName = "Stun Grenade"),
	Molotov		UMETA(DisplayName = "Molotov Cocktail")
};
