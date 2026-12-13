// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ActorComponents/InventoryComponent.h"
#include "PlayerHUDWidget.generated.h"

class UInventoryComponent;
class UNearbyItemsPanelWidget;
class UInventoryNotificationWidget;
class UHealthComponent;
class UPlayerStatusWidget;
class UItemUseWidget;
class UCoreItemData;
class AItemDefinition;
class UImage;
class UTextBlock;
class UBorder;

/**
 * Always-on HUD: the nearby items list and the pickup / drop notifications.
 * Blueprint layout can contain "NearbyItemsPanel" (NearbyItemsPanelWidget) and "NotificationPanel"
 * (InventoryNotificationWidget); both are optional. Created by the player controller (HUD Widget Class).
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UPlayerHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Hands the inventory to the panels */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void InitHUD(UInventoryComponent* InInventoryComponent);

	/** Hands the health component to the health / boost bars */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void InitHealth(UHealthComponent* InHealthComponent);

	/** Item use bar (null if the HUD has no "ItemUsePanel") */
	UFUNCTION(BlueprintPure, Category = "Inventory UI")
	UItemUseWidget* GetItemUsePanel() const { return ItemUsePanel; }

	/** The inventory screen has its own nearby list, so the HUD one hides while it is open */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void SetInventoryOpen(bool bOpen);

protected:
	/** The HUD never takes clicks: it sits above the inventory screen and lets every click through */
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Finds the panels by class when they are not named as below (e.g. still called "WBP_PlayerStatus") */
	virtual void NativeOnInitialized() override;

	/** Styles the crosshair and prompt from the theme (runs in the designer too) */
	virtual void NativePreConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNearbyItemsPanelWidget> NearbyItemsPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UInventoryNotificationWidget> NotificationPanel;

	/** Health and boost bars (WBP_PlayerStatus) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPlayerStatusWidget> StatusPanel;

	/** "Using Bandage" progress bar (WBP_ItemUse) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UItemUseWidget> ItemUsePanel;

	/** Center dot (an Image). Turns amber while aiming at an item. Hidden while the inventory is open. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Crosshair;

	/** "F  Pick up AK-47", shown while aiming at an item. Optional box around it: "InteractPrompt" (e.g. a Border). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> InteractPromptText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> InteractPrompt;

	/** Makes the prompt box size itself to the text (no clipping or overflow for long item names) */
	void FitPromptToText();

	/**
	 * Quick-use bar, bottom right: the quick heal ([4] use, [5] next) and the ready throwable ([G] throw, [6] next).
	 * Built in code, so the Widget Blueprint needs nothing for it.
	 */
	UPROPERTY(EditAnywhere, Category = "Inventory UI|Quick Use")
	bool bShowQuickUseBar = true;

	/** Distance of the quick-use bar from the bottom right corner of the screen */
	UPROPERTY(EditAnywhere, Category = "Inventory UI|Quick Use")
	FVector2D QuickUseBarMargin = FVector2D(24.f, 24.f);

	/** Size of the item icons in the quick-use bar */
	UPROPERTY(EditAnywhere, Category = "Inventory UI|Quick Use", meta = (ClampMin = "16"))
	float QuickUseIconSize = 48.f;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Size of the crosshair dot when the theme draws it */
	UPROPERTY(EditAnywhere, Category = "Inventory UI", meta = (ClampMin = "1"))
	float CrosshairSize = 6.f;

private:
	UFUNCTION()
	void HandleTargetedItemChanged(AItemDefinition* TargetedItem);

	/** Shows or hides the prompt for the aimed item and tints the crosshair */
	void RefreshAimUI();

	bool bInventoryOpen = false;

	/** The use bar follows the inventory's item use */
	UFUNCTION()
	void HandleItemUseStarted(UCoreItemData* ItemData, float Duration);

	UFUNCTION()
	void HandleItemUseEnded(UCoreItemData* ItemData, bool bCompleted);

	void UnbindInventory();

	// Quick-use bar
	struct FQuickSlotWidgets
	{
		UBorder* Box = nullptr;
		UImage* Icon = nullptr;
		UTextBlock* Name = nullptr;
		UTextBlock* Keys = nullptr;
	};

	/** Builds the bar on the HUD's Canvas Panel (once) */
	void BuildQuickUseBar();

	/** One slot: icon on the left, item name + count and key hints on the right */
	FQuickSlotWidgets BuildQuickSlot(const FText& KeyHints);

	/** Shows the current quick heal and ready throwable */
	UFUNCTION()
	void RefreshQuickUse();

	void ShowQuickSlot(FQuickSlotWidgets& QuickSlot, const UCoreItemData* ItemData, const FText& EmptyText);

	UFUNCTION()
	void HandleBagItemChanged(int32 SlotId, EInventorySlotChange Change, const FInventoryItem& Item);

	UPROPERTY(Transient)
	TObjectPtr<UWidget> QuickUseBar;

	FQuickSlotWidgets QuickHealSlot;
	FQuickSlotWidgets QuickThrowSlot;

	/** Seconds until the next quick-use refresh (health changes can change the automatic heal) */
	float QuickUseRefreshTimer = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UInventoryComponent> InventoryComponent;
};
