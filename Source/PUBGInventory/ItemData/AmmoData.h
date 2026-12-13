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

	UAmmoData();

	/** PUBG-like weight per round for the Ammo Type (5.56: 0.5, 7.62: 0.7, 9mm: 0.375, 12 gauge: 1.25) */
	void ApplyTypeDefaults();

#if WITH_EDITOR
	/** Changing the type/level in the editor fills in its default values */
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	virtual void GetDetailLines(TArray<FText>& OutLines) const override;
};
