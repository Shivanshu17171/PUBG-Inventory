// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PlayerStatusWidget.generated.h"

class UHealthComponent;
class UProgressBar;
class UTextBlock;
class UBorder;

/**
 * Health and boost bars for the HUD, kept up to date by the Health Component's events.
 * Blueprint layout must contain a Progress Bar named "HealthBar".
 * Optional: "HealthText" (Text, e.g. "75"), "BoostBar" (Progress Bar), "StatusBackground" (Border).
 * Colors come from the theme: health light grey (red when low), boost amber.
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UPlayerStatusWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Binds to the health component and shows its current values */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void InitWidget(UHealthComponent* InHealthComponent);

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HealthText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> BoostBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> StatusBackground;

private:
	UFUNCTION()
	void HandleHealthChanged(float CurrentHealth, float MaxHealth);

	UFUNCTION()
	void HandleBoostChanged(float CurrentBoost, float MaxBoost);

	void UnbindEvents();

	UPROPERTY(Transient)
	TObjectPtr<UHealthComponent> HealthComponent;
};
