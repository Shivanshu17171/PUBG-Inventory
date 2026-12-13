// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/ConsumableData.h"
#include "PSlowHealData.generated.h"

/**
 * Adds boost at the end of the use time (energy drink, painkiller). Boost then heals a little at a time
 * while it drains (see UHealthComponent). Energy Drink: BoostAmount 40, UseTime 4. Painkiller: 60, UseTime 6.
 */
UCLASS()
class PUBGINVENTORY_API UPSlowHealData : public UConsumableData
{
	GENERATED_BODY()

public:
	/** Boost added when the use finishes (the boost bar is 0 to 100) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost", meta = (ClampMin = "0"))
	float BoostAmount = 40.f;

	/** Starts as an energy drink: +40 boost in 4 s, weight 4, stacks without limit */
	UPSlowHealData();

	virtual void GetDetailLines(TArray<FText>& OutLines) const override;

protected:
	virtual bool ApplyEffect(UHealthComponent* Health) const override;
	virtual bool CanApplyEffect(const UHealthComponent* Health, FString& OutReason) const override;
};
