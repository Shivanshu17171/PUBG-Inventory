// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/ConsumableData.h"
#include "PInstantHealData.generated.h"

/** Heals TotalHeal at once (bandage, health kit, med kit) */
UCLASS()
class PUBGINVENTORY_API UPInstantHealData : public UConsumableData
{
	GENERATED_BODY()
};
