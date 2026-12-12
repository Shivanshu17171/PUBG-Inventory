// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UIs/InventoryPanelWidget.h"
#include "ActorComponents/InventoryComponent.h"
#include "WeaponPanelWidget.generated.h"

class UWeaponSlotWidget;
class ABaseWeapon;

/**
 * Shows the four weapon slots and keeps them up to date through the inventory events.
 * Blueprint layout must contain "PrimarySlot", "SecondarySlot", "PistolSlot" and "MeleeSlot" (WeaponSlotWidget).
 * Each weapon can be dropped: right-click > Drop, or drag it out of the panel.
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UWeaponPanelWidget : public UInventoryPanelWidget
{
	GENERATED_BODY()

public:
	/** Binds to the inventory's events and fills the slots once with what is equipped now */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void InitPanel(UInventoryComponent* InInventoryComponent);

protected:
	virtual FText GetDefaultTitle() const override { return INVTEXT("Weapons"); }

	virtual void NativeDestruct() override;

	/** An equipment slot dragged and let go back on this panel: nothing happens */
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	/** Names the slots ("1  Primary"...) in their optional "SlotLabel" */
	virtual void NativePreConstruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory UI")
	TObjectPtr<UInventoryComponent> InventoryComponent;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWeaponSlotWidget> PrimarySlot;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWeaponSlotWidget> SecondarySlot;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWeaponSlotWidget> PistolSlot;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWeaponSlotWidget> MeleeSlot;

private:
	UFUNCTION()
	void HandleWeaponChanged(EWeaponSlot WeaponSlot, ABaseWeapon* NewWeapon);

	/** Ammo picked up changes the "in bag" count on the guns */
	UFUNCTION()
	void HandleBagItemChanged(int32 SlotId, EInventorySlotChange Change, const FInventoryItem& Item);

	/** Shows what the inventory has in this slot now */
	void RefreshSlot(EWeaponSlot WeaponSlot);

	void RefreshAllSlots();

	UWeaponSlotWidget* GetSlotWidget(EWeaponSlot WeaponSlot) const;

	void UnbindEvents();
};
