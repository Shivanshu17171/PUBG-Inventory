// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Sound/SoundBase.h"
#include "InventoryUISettings.generated.h"

/**
 * One theme for the whole inventory UI (dark panels, amber accent).
 * Edit in Project Settings > Game > PUBG Inventory UI. Every widget reads it when it is built,
 * so a change shows in the widget designer after a recompile of the widget (or a restart).
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "PUBG Inventory UI"))
class PUBGINVENTORY_API UInventoryUISettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Turn off to style every widget by hand in its Blueprint */
	UPROPERTY(Config, EditAnywhere, Category = "Theme")
	bool bApplyTheme = true;

	// Colors

	/** Dims the game behind the inventory screen */
	UPROPERTY(Config, EditAnywhere, Category = "Colors")
	FLinearColor ScreenDimColor = FLinearColor(0.f, 0.f, 0.f, 0.55f);

	/** Background of a panel (equipment, bag, weapons, nearby) */
	UPROPERTY(Config, EditAnywhere, Category = "Colors")
	FLinearColor PanelColor = FLinearColor(FColor(16, 18, 21, 225));

	/** Background of a slot with an item */
	UPROPERTY(Config, EditAnywhere, Category = "Colors")
	FLinearColor SlotColor = FLinearColor(FColor(34, 38, 43, 235));

	/** Background of an empty slot */
	UPROPERTY(Config, EditAnywhere, Category = "Colors")
	FLinearColor EmptySlotColor = FLinearColor(FColor(24, 27, 31, 190));

	UPROPERTY(Config, EditAnywhere, Category = "Colors")
	FLinearColor OutlineColor = FLinearColor(FColor(62, 67, 74));

	/** Highlights: hover outline, quantities, ammo counts, the F key hint, the weight bar */
	UPROPERTY(Config, EditAnywhere, Category = "Colors")
	FLinearColor AccentColor = FLinearColor(FColor(242, 169, 0));

	/** Warnings: bag almost full, low durability */
	UPROPERTY(Config, EditAnywhere, Category = "Colors")
	FLinearColor DangerColor = FLinearColor(FColor(222, 72, 60));

	UPROPERTY(Config, EditAnywhere, Category = "Colors")
	FLinearColor TextColor = FLinearColor(FColor(232, 232, 232));

	/** Health bar fill (turns Danger Color at low health) */
	UPROPERTY(Config, EditAnywhere, Category = "Colors")
	FLinearColor HealthColor = FLinearColor(FColor(236, 236, 236));

	/** Health bar turns red at or below this fraction of max health */
	UPROPERTY(Config, EditAnywhere, Category = "Colors", meta = (ClampMin = "0", ClampMax = "1"))
	float LowHealthFraction = 0.25f;

	/** Secondary text: slot labels, ammo type */
	UPROPERTY(Config, EditAnywhere, Category = "Colors")
	FLinearColor SubTextColor = FLinearColor(FColor(150, 156, 164));

	// Shape and fonts

	UPROPERTY(Config, EditAnywhere, Category = "Shape", meta = (ClampMin = "0"))
	float CornerRadius = 4.f;

	UPROPERTY(Config, EditAnywhere, Category = "Shape", meta = (ClampMin = "0"))
	float PanelPadding = 10.f;

	UPROPERTY(Config, EditAnywhere, Category = "Fonts", meta = (ClampMin = "6"))
	int32 TitleFontSize = 15;

	UPROPERTY(Config, EditAnywhere, Category = "Fonts", meta = (ClampMin = "6"))
	int32 BodyFontSize = 13;

	UPROPERTY(Config, EditAnywhere, Category = "Fonts", meta = (ClampMin = "6"))
	int32 SmallFontSize = 11;

	// Sounds (all optional: leave empty for silence). Played in 2D, only for the player.

	/** Any item picked up (bag, armor, weapon, heals, ammo) */
	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TSoftObjectPtr<USoundBase> PickupSound;

	/** Items dropped from the bag, or the bag dropped */
	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TSoftObjectPtr<USoundBase> DropSound;

	/** Plays while an item is being used (stops when the use ends). A heal item's own Use Sound replaces it. */
	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TSoftObjectPtr<USoundBase> UseStartSound;

	/** The use finished and the item worked */
	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TSoftObjectPtr<USoundBase> UseFinishSound;

	/** The use was cancelled (jump, another item, item dropped) */
	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TSoftObjectPtr<USoundBase> UseCancelSound;

	/** Something was refused: bag full, no bag, can't use the item now */
	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TSoftObjectPtr<USoundBase> ErrorSound;

	UPROPERTY(Config, EditAnywhere, Category = "Sounds", meta = (ClampMin = "0", ClampMax = "4"))
	float SoundVolume = 1.f;

	static const UInventoryUISettings* Get() { return GetDefault<UInventoryUISettings>(); }
};
