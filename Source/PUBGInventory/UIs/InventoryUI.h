// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryUI.generated.h"

class UArmorPanelWidget;
class UBagItemPanelWidget;
class UWeaponPanelWidget;
class UNearbyItemsPanelWidget;
class UBorder;
class UInventorySlotWidget;

/**
 * 
 */
UCLASS()
class PUBGINVENTORY_API UInventoryUI : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Found automatically on the owning player's pawn when the widget is shown */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	class UInventoryComponent* InventoryComponent = nullptr;

	/** Closes open popups (the bag item menu). Called when the inventory is hidden. */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void CloseMenus();

	/** Opens the item menu (with only "Drop") under an equipment slot: helmet, vest, bag or a weapon */
	void OpenDropMenuForSlot(UInventorySlotWidget* SlotWidget);

protected:
	virtual void NativeConstruct() override;

	/** Dims the game behind the inventory (runs in the designer too) */
	virtual void NativePreConstruct() override;

	/** A click anywhere on the inventory screen that nothing else handled closes the open menus */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/**
	 * Drag and drop on the inventory screen: a bag row let go outside the bag drops the whole slot;
	 * an equipment slot (helmet, vest, bag, weapon) let go outside its panel drops that item.
	 */
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	/** Panels in the layout (names must match in the Widget Blueprint) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UArmorPanelWidget> ArmorPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBagItemPanelWidget> BagItemPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWeaponPanelWidget> WeaponPanel;

	/** Optional: items on the ground around the player; click one to pick it up */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNearbyItemsPanelWidget> NearbyItemsPanel;

	/** Optional: full-screen Border behind the panels, tinted with the theme's Screen Dim Color */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> ScreenBackground;

};
