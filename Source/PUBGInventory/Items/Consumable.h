// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemDefinition/ItemDefinition.h"
#include "Consumable.generated.h"

/** Consumable pile in the world. The pile size is CurrentItemCount. */
UCLASS()
class PUBGINVENTORY_API AConsumable : public AItemDefinition
{
	GENERATED_BODY()

public:
	/** Assign a PInstantHealData or PSlowHealData asset */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UConsumableData* ConsumableData;

	virtual UCoreItemData* GetItemData() const override;

protected:
	virtual bool ApplyItemData(UCoreItemData* NewData) override;
};
