// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/CoreItemData.h"
#include "ConsumableData.generated.h"

class UHealthComponent;
class USoundBase;

/**
 * Base data for heal and boost items. Do not use directly: create a PInstantHealData (bandage, first aid,
 * med kit) or PSlowHealData (energy drink, painkiller) asset.
 * Using one takes UseTime seconds; the effect is applied at the end (see UInventoryComponent::StartItemUse).
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UConsumableData : public UCoreItemData
{
	GENERATED_BODY()

public:
	/** Seconds it takes to use one */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Use", meta = (ClampMin = "0"))
	float UseTime = 4.f;

	/**
	 * Auto-pickup keeps picking this item up until the bag holds this many (0 = never auto-pick).
	 * More can still be picked up with F or from the nearby list.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup", meta = (ClampMin = "0"))
	int32 AutoPickupLimit = 5;

	/** Optional sound while this item is used (e.g. bandage wrap, drink). Empty: the Use Start Sound from Project Settings. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Use")
	TObjectPtr<USoundBase> UseSound;

	virtual bool CanBeUsed() const override { return true; }
	virtual float GetUseTime() const override { return UseTime; }
	virtual bool CanUseNow(UInventoryComponent* Inventory, FString& OutReason) const override;
	virtual void GetDetailLines(TArray<FText>& OutLines) const override;

	/** Applies the effect to the owner's Health Component. Returns true if one item was used up. */
	virtual bool UseItem(UInventoryComponent* Inventory) const override;

protected:
	/** The effect itself (heal or boost). Return true if it did something. */
	virtual bool ApplyEffect(UHealthComponent* Health) const { return false; }

	/** Extra rule for this item type (e.g. heal cap). Fill OutReason when returning false. */
	virtual bool CanApplyEffect(const UHealthComponent* Health, FString& OutReason) const { return true; }

	/** The Health Component of the inventory's owner, or null */
	static UHealthComponent* GetHealth(const UInventoryComponent* Inventory);
};
