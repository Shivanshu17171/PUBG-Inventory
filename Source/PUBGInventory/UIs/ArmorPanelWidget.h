// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UIs/InventoryPanelWidget.h"
#include "ArmorPanelWidget.generated.h"

class UInventoryComponent;
class UInventorySlotWidget;
class UArmorSlotWidget;
class AProtection;
class ABag;

/**
 * Shows the equipped helmet, vest and bag and keeps them up to date through the inventory events.
 * Blueprint layout must contain "HelmetSlot" and "VestSlot" (ArmorSlotWidget) and "BagSlot" (InventorySlotWidget).
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UArmorPanelWidget : public UInventoryPanelWidget
{
	GENERATED_BODY()

public:
	/** Binds to the inventory's events and fills the slots once with what is equipped now */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void InitPanel(UInventoryComponent* InInventoryComponent);

protected:
	virtual FText GetDefaultTitle() const override { return INVTEXT("Equipment"); }

	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory UI")
	TObjectPtr<UInventoryComponent> InventoryComponent;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UArmorSlotWidget> HelmetSlot;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UArmorSlotWidget> VestSlot;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UInventorySlotWidget> BagSlot;

private:
	UFUNCTION()
	void HandleHelmetChanged(AProtection* NewArmor);

	UFUNCTION()
	void HandleVestChanged(AProtection* NewArmor);

	UFUNCTION()
	void HandleBagChanged(ABag* NewBag);

	void UnbindEvents();
};
