// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UIs/InventorySlotWidget.h"
#include "ActorComponents/InventoryComponent.h"
#include "BagItemSlotWidget.generated.h"

class UTextBlock;

/**
 * One row in the bag: icon, name and quantity.
 * Blueprint layout must contain "ItemImage" (Image), "ItemName" (Text) and "ItemQuantity" (Text).
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UBagItemSlotWidget : public UInventorySlotWidget
{
	GENERATED_BODY()

public:
	/** Shows the slot's item and count */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void SetBagItem(const FInventoryItem& Item);

	virtual void ClearSlot() override;

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemQuantity;
};
