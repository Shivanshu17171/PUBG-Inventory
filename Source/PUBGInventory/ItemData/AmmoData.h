// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/CoreItemData.h"
#include "Enums/AmmoType.h"
#include "AmmoData.generated.h"

/** Ammo stored in the bag. Stack size and weight come from UCoreItemData. */
UCLASS()
class PUBGINVENTORY_API UAmmoData : public UCoreItemData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo")
	EAmmoType AmmoType = EAmmoType::None;

	virtual void GetDetailLines(TArray<FText>& OutLines) const override;
};
