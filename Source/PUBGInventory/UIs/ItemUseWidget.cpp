// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/ItemUseWidget.h"
#include "UIs/InventoryUISettings.h"
#include "UIs/InventoryUIStyle.h"
#include "Components/Border.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UItemUseWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::Collapsed);
}

void UItemUseWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	InventoryUIStyle::StylePanel(UseBackground);
	InventoryUIStyle::StyleBarFill(UseBar, UInventoryUISettings::Get()->AccentColor);
	InventoryUIStyle::StyleText(ItemNameText, EInventoryTextStyle::Sub);
	InventoryUIStyle::StyleText(TimeText, EInventoryTextStyle::Accent);
}

void UItemUseWidget::ShowUse(const FText& ItemName, float Duration)
{
	bShowingUse = true;
	UseDuration = FMath::Max(Duration, KINDA_SMALL_NUMBER);
	UseElapsed = 0.f;

	if (ItemNameText) ItemNameText->SetText(FText::Format(INVTEXT("Using {0}"), ItemName));
	if (UseBar) UseBar->SetPercent(0.f);
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UItemUseWidget::HideUse()
{
	bShowingUse = false;
	SetVisibility(ESlateVisibility::Collapsed);
}

void UItemUseWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bShowingUse) return;

	// The bar only shows progress; the use system decides when the use ends (and calls HideUse)
	UseElapsed = FMath::Min(UseElapsed + InDeltaTime, UseDuration);
	if (UseBar) UseBar->SetPercent(UseElapsed / UseDuration);

	if (TimeText)
	{
		FNumberFormattingOptions OneDecimal;
		OneDecimal.MinimumFractionalDigits = 1;
		OneDecimal.MaximumFractionalDigits = 1;
		TimeText->SetText(FText::Format(INVTEXT("{0}s"), FText::AsNumber(UseDuration - UseElapsed, &OneDecimal)));
	}
}
