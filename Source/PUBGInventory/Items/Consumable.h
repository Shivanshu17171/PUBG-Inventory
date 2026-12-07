// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemDefinition/ItemDefinition.h"

#include "Consumable.generated.h"

/**
 * 
 */
UCLASS()
class PUBGINVENTORY_API AConsumable : public AItemDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UConsumableData* ConsumableData;

	virtual void BeginPlay() override;

	/** Uses the mesh from ConsumableData (same as bags and armor) */
	void SetItemMesh();
};
