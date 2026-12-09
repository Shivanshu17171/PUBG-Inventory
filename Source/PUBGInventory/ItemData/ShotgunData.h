// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/GunData.h"
#include "ShotgunData.generated.h"

/** Extra data for shotguns */
UCLASS()
class PUBGINVENTORY_API UShotgunData : public UGunData
{
	GENERATED_BODY()

public:
	/** Pellets fired per shot */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shotgun")
	int32 PelletCount = 8;

	/** Spread cone half-angle in degrees */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shotgun")
	float PelletSpread = 5.f;
};
