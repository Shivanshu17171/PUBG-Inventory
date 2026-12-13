// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CoreItemData.generated.h"

class AItemDefinition;
class UInventoryComponent;

/**
 * 
 */
UCLASS()
class PUBGINVENTORY_API UCoreItemData : public UPrimaryDataAsset
{
	GENERATED_BODY()


	// Item Common Data
public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText ItemName;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText ItemDescription;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	UTexture2D* ItemIcon = nullptr;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bItemIsStackable = false;

	/** Most per bag slot for stackable items (0 = no limit) */
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int32 ItemStackSize = 0;



	/** Weight of one item. Total weight = count x ItemWeight */
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float ItemWeight = 0.f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	UStaticMesh* ItemMesh = nullptr;

	/** Actor class spawned in the world when this item is dropped from the inventory */
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TSubclassOf<AItemDefinition> WorldItemClass;

	/** True if the bag menu shows "Use" for this item (consumables). Other items (ammo) only have "Drop". */
	virtual bool CanBeUsed() const { return false; }

	/**
	 * Uses one of this item. Each data class that can be used overrides this.
	 * Return true if one item was used up: the inventory then removes it from the bag.
	 */
	virtual bool UseItem(UInventoryComponent* Inventory) const { return false; }

	/** Seconds the player spends using one (0 = at once). The effect is applied when the time is up. */
	virtual float GetUseTime() const { return 0.f; }

	/**
	 * True if one can be used right now (e.g. a bandage is useless above 75 health).
	 * Checked when the use starts and again when it finishes. OutReason is shown to the player when false.
	 */
	virtual bool CanUseNow(UInventoryComponent* Inventory, FString& OutReason) const { return CanBeUsed(); }

	/**
	 * Lines shown in the item's hover details under its name and description (e.g. "Heals +10 HP, up to 75").
	 * Each data class adds its own; weight is added by the UI. Overrides call Super first.
	 */
	virtual void GetDetailLines(TArray<FText>& OutLines) const {}


	
};
