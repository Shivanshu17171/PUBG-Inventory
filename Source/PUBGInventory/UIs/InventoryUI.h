// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryUI.generated.h"

class UArmorPanelWidget;
class UBagItemPanelWidget;
class UWeaponPanelWidget;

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

protected:
	virtual void NativeConstruct() override;

	/** Panels in the layout (names must match in the Widget Blueprint) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UArmorPanelWidget> ArmorPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBagItemPanelWidget> BagItemPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWeaponPanelWidget> WeaponPanel;

};
