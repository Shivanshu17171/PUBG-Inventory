// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/CoreItemData.h"
#include "Enums/ThrowableType.h"
#include "ThrowableData.generated.h"

/**
 * Throwable stored in the bag (frag, smoke, stun, molotov). Stacks and weighs like heals and ammo.
 * Can't be used yet: the bag menu only offers Drop. Throwing comes with the weapon work later.
 */
UCLASS()
class PUBGINVENTORY_API UThrowableData : public UCoreItemData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Throwable")
	EThrowableType ThrowableType = EThrowableType::Frag;

	/**
	 * Auto-pickup keeps picking this throwable up until the bag holds this many (0 = never auto-pick).
	 * More can still be picked up with F or from the nearby list.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup", meta = (ClampMin = "0"))
	int32 AutoPickupLimit = 3;

	virtual void GetDetailLines(TArray<FText>& OutLines) const override;
};
