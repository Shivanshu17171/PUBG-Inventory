// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ActorComponents/InventoryComponent.h"
#include "BagItemActionMenu.generated.h"

class UButton;
class USlider;
class UTextBlock;
class UWidget;
class UBorder;

/**
 * Right-click menu for one bag slot.
 * - "Use" is shown only if the item's data can be used (consumables). Ammo only has "Drop".
 * - "Drop" on a single item drops it at once. On a stack it opens the amount slider (1 .. count), then "Confirm" drops.
 *
 * Blueprint layout must contain:
 *   "ActionPanel" (any panel) with the buttons "UseButton" and "DropButton",
 *   "AmountPanel" (any panel) with "AmountSlider" (Slider), "AmountText" (Text),
 *   "ConfirmDropButton" and "CancelDropButton" (Buttons).
 * Optional: wrap the content in a Border named "MenuBackground" to get the dark rounded background.
 * Button labels are set in the Blueprint. Colors come from the shared theme (Project Settings > PUBG Inventory UI),
 * also in the designer; untick "Apply Menu Style" to style it by hand in the Blueprint instead.
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UBagItemActionMenu : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Shows the menu's actions for this slot */
	void OpenForSlot(UInventoryComponent* InInventoryComponent, const FInventoryItem& BagSlot);

	/** Opens with only "Drop", which calls DropAction (equipment: helmet, vest, bag, weapons) */
	void OpenForDropAction(FSimpleDelegate DropAction);

	/** Opens straight on the amount slider to drop part of this stack (used when a stack is dragged out of the bag) */
	void OpenDropAmountForSlot(UInventoryComponent* InInventoryComponent, const FInventoryItem& BagSlot);

	/** The slot changed while the menu is open: keep the slider's maximum in step */
	void RefreshSlot(const FInventoryItem& BagSlot);

	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void CloseMenu();

	bool IsOpenForSlot(int32 InSlotId) const { return SlotId != INDEX_NONE && SlotId == InSlotId; }

	/** Makes the menu this wide (the row's width). Needs a Size Box as the Blueprint's root widget. */
	void SetMenuWidth(float Width);

protected:
	virtual void NativeOnInitialized() override;

	/** Applies the menu style (runs in the designer too, so the look shows while editing) */
	virtual void NativePreConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> MenuBackground;

	// Menu Style: colors and corner radius come from Project Settings > PUBG Inventory UI

	/** Turn off to style the menu by hand in the Blueprint */
	UPROPERTY(EditAnywhere, Category = "Menu Style")
	bool bApplyMenuStyle = true;

	UPROPERTY(EditAnywhere, Category = "Menu Style", meta = (ClampMin = "6"))
	int32 FontSize = 12;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ActionPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> UseButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> DropButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> AmountPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> AmountSlider;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> AmountText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ConfirmDropButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> CancelDropButton;

private:
	UFUNCTION()
	void HandleUseClicked();

	UFUNCTION()
	void HandleDropClicked();

	UFUNCTION()
	void HandleAmountChanged(float Value);

	UFUNCTION()
	void HandleConfirmDropClicked();

	UFUNCTION()
	void HandleCancelDropClicked();

	/** Switches between the Use / Drop buttons and the amount slider */
	void ShowAmountPanel(bool bShow);

	void ApplyStyle();
	void StyleButton(UButton* Button, bool bAccentLabel) const;
	void StyleText(UTextBlock* Text, const FLinearColor& Color, int32 Size) const;

	/** Amount picked on the slider, as a whole number */
	int32 GetSelectedAmount() const;

	UPROPERTY(Transient)
	TObjectPtr<UInventoryComponent> InventoryComponent;

	/** Bag slot the menu is open for (INDEX_NONE when closed) */
	int32 SlotId = INDEX_NONE;

	/** Set when the menu is open for an equipment slot instead of a bag slot */
	FSimpleDelegate EquipmentDropAction;
};
