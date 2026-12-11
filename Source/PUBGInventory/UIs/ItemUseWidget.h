// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ItemUseWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UBorder;

/**
 * "Using Bandage  2.4s" bar shown while an item is being used. Hidden otherwise.
 * Blueprint layout must contain a Progress Bar named "UseBar".
 * Optional: "ItemNameText" (Text), "TimeText" (Text, seconds left), "UseBackground" (Border).
 * The item use system calls ShowUse / HideUse; for now the console command PUBGTestUseBar shows it.
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UItemUseWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Shows the bar filling up over Duration seconds */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void ShowUse(const FText& ItemName, float Duration);

	/** Hides the bar (use finished or cancelled) */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void HideUse();

	UFUNCTION(BlueprintPure, Category = "Inventory UI")
	bool IsShowingUse() const { return bShowingUse; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativePreConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> UseBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TimeText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> UseBackground;

private:
	bool bShowingUse = false;
	float UseDuration = 0.f;
	float UseElapsed = 0.f;
};
