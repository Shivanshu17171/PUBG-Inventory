// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InventorySlotChange.generated.h"

/** What happened to a bag slot, sent with OnBagItemChanged */
UENUM(BlueprintType)
enum class EInventorySlotChange : uint8
{
	Added,
	Updated,
	Removed
};
