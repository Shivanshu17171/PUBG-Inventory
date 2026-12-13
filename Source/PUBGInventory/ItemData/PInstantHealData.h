// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/ConsumableData.h"
#include "PInstantHealData.generated.h"

/**
 * Heals at the end of the use time, up to a cap (bandage, first aid kit, med kit).
 * Bandage: TotalHeal 10, HealthCap 75, UseTime 4. First Aid: TotalHeal 100, HealthCap 75, UseTime 6.
 * Med Kit: TotalHeal 100, HealthCap 100, UseTime 8. Can't be used at or above the cap.
 */
UCLASS()
class PUBGINVENTORY_API UPInstantHealData : public UConsumableData
{
	GENERATED_BODY()

public:
	/** Health added when the use finishes */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heal", meta = (ClampMin = "0"))
	float TotalHeal = 10.f;

	/** Never heals above this (75 for bandage and first aid, 100 for med kit) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heal", meta = (ClampMin = "1"))
	float HealthCap = 75.f;

	/** Starts as a bandage: 10 HP up to 75 in 4 s, weight 2, stacks without limit */
	UPInstantHealData();

	virtual void GetDetailLines(TArray<FText>& OutLines) const override;

protected:
	virtual bool ApplyEffect(UHealthComponent* Health) const override;
	virtual bool CanApplyEffect(const UHealthComponent* Health, FString& OutReason) const override;
};
