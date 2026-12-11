// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryPanelWidget.generated.h"

class UBorder;
class UTextBlock;

/**
 * Base of the inventory panels (equipment, bag, weapons, nearby). Gives every panel the same look:
 * a dark rounded background and an amber title, both from Project Settings > PUBG Inventory UI.
 * Optional in the Blueprint layout: a Border named "PanelBackground" (wraps the panel) and a Text named "PanelTitle".
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UInventoryPanelWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	/** Applies the theme (runs in the designer too) */
	virtual void NativePreConstruct() override;

	/** Title used when "Panel Title Text" is empty (each panel names itself, e.g. "Backpack") */
	virtual FText GetDefaultTitle() const { return FText::GetEmpty(); }

	/** Title shown in "PanelTitle". Empty: the panel's own default title, or the Blueprint's text if it has none. */
	UPROPERTY(EditAnywhere, Category = "Inventory UI")
	FText PanelTitleText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> PanelBackground;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PanelTitle;
};
