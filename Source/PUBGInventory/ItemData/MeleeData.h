// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/WeaponData.h"
#include "MeleeData.generated.h"

/** Extra data for melee weapons (knife) */
UCLASS()
class PUBGINVENTORY_API UMeleeData : public UWeaponData
{
	GENERATED_BODY()

public:
	/** Swings per second */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee")
	float SwingRate;
};
