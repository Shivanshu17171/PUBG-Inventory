// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UIs/InventorySlotWidget.h"
#include "WeaponSlotWidget.generated.h"

class UTextBlock;
class ABaseWeapon;

/**
 * One weapon slot: icon, name, ammo type and "bullets in mag / ammo of that type in the bag".
 * Blueprint layout must contain "ItemImage" (Image), "WeaponName", "AmmoTypeText" and "AmmoCountText" (Text).
 * When empty, only the weapon content is hidden; keep the slot's background (e.g. a grey Border) in the layout.
 * Melee weapons hide the ammo texts.
 * Optional: "SlotLabel" (Text), always shown, e.g. "1  Primary" (set by the weapon panel).
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UWeaponSlotWidget : public UInventorySlotWidget
{
	GENERATED_BODY()

public:
	/** Shows the weapon, or clears the slot if Weapon is null. AmmoInBag is the bag's count of this gun's ammo type. */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void SetWeapon(const ABaseWeapon* Weapon, int32 AmmoInBag);

	virtual void ClearSlot() override;

	/** Text of the optional "SlotLabel" */
	void SetSlotLabel(const FText& Label);

protected:
	virtual void NativePreConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SlotLabel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> WeaponName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> AmmoTypeText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> AmmoCountText;

private:
	void SetAmmoVisible(bool bVisible);
};
