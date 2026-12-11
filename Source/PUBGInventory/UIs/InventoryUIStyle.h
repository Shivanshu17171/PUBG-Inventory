// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

class UBorder;
class UButton;
class UTextBlock;
class UProgressBar;
class UUserWidget;

/** Text roles of the theme */
enum class EInventoryTextStyle : uint8
{
	Title,		// panel titles: bold, uppercase, accent
	Body,		// item names
	Sub,		// labels, ammo type: small, grey, uppercase
	Accent,		// quantities, ammo counts, durability: bold, accent
	Danger		// warnings
};

/**
 * Applies the theme from UInventoryUISettings. Every function accepts null and does nothing then,
 * so widgets can pass optional bindings straight in.
 */
namespace InventoryUIStyle
{
	/** True if the theme should be applied (Project Settings > PUBG Inventory UI > Apply Theme) */
	PUBGINVENTORY_API bool IsEnabled();

	PUBGINVENTORY_API void StyleText(UTextBlock* Text, EInventoryTextStyle Style);

	/** Dark rounded panel background with padding */
	PUBGINVENTORY_API void StylePanel(UBorder* Border);

	/** Slot background: lighter when it holds an item, darker when empty, accent outline when hovered */
	PUBGINVENTORY_API void StyleSlot(UBorder* Border, bool bHasItem, bool bHovered = false);

	/** Full-screen dim behind the inventory */
	PUBGINVENTORY_API void StyleScreenDim(UBorder* Border);

	/** Dark button with an accent outline on hover and an accent fill when pressed. Highlighted: accent outline always. */
	PUBGINVENTORY_API void StyleButton(UButton* Button, bool bHighlighted = false);

	/** Weight bar: accent fill, red when almost full */
	PUBGINVENTORY_API void StyleBar(UProgressBar* Bar, float Percent);

	/** Any bar in the theme's shape (dark rounded track) with this fill color */
	PUBGINVENTORY_API void StyleBarFill(UProgressBar* Bar, const FLinearColor& FillColor);

	/** First Border in the widget's own tree (used as the slot / row background), or null */
	PUBGINVENTORY_API UBorder* FindFirstBorder(UUserWidget* Widget);
}
