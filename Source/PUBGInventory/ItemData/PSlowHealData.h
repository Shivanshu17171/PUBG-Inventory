// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/ConsumableData.h"
#include "PSlowHealData.generated.h"

/** Heals TotalHeal step by step over HealDuration seconds (energy drink, painkiller) */
UCLASS()
class PUBGINVENTORY_API UPSlowHealData : public UConsumableData
{
	GENERATED_BODY()

public:
	/** Seconds to give the full TotalHeal (the rate per second is TotalHeal / HealDuration) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heal", meta = (ClampMin = "0.1"))
	float HealDuration;
};
