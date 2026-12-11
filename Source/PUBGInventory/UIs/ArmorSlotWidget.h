// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UIs/InventorySlotWidget.h"
#include "ArmorSlotWidget.generated.h"

class UTextBlock;
class AProtection;

/**
 * Helmet or vest slot: icon plus current shield durability.
 * Blueprint layout must contain "ItemImage" (Image) and "ShieldCurrentDurability" (Text).
 * Optional: "ShieldOverlay" (any widget), hidden together with the durability when the slot is empty.
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UArmorSlotWidget : public UInventorySlotWidget
{
	GENERATED_BODY()

public:
	/** Shows the armor, or clears the slot if Armor is null */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void SetArmor(const AProtection* Armor);

	virtual void ClearSlot() override;

protected:
	virtual void NativePreConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ShieldCurrentDurability;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ShieldOverlay;
};
