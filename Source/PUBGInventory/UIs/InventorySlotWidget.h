// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventorySlotWidget.generated.h"

class UImage;
class UCoreItemData;

/**
 * A slot that shows one item's icon. Empty slots hide the icon.
 * Blueprint layout must contain an Image named "ItemImage".
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UInventorySlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Shows the item's icon, or clears the slot if ItemData is null */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void SetItemData(const UCoreItemData* ItemData);

	/** Hides everything the slot shows */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	virtual void ClearSlot();

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ItemImage;
};
