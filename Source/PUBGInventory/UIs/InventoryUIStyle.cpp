// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/InventoryUIStyle.h"
#include "UIs/InventoryUISettings.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/SlateTypes.h"

namespace InventoryUIStyle
{
	bool IsEnabled()
	{
		return UInventoryUISettings::Get()->bApplyTheme;
	}

	void StyleText(UTextBlock* Text, EInventoryTextStyle Style)
	{
		if (!Text || !IsEnabled()) return;
		const UInventoryUISettings* Theme = UInventoryUISettings::Get();

		FSlateFontInfo Font = Text->GetFont();
		FLinearColor Color = Theme->TextColor;
		bool bUpper = false;

		switch (Style)
		{
		case EInventoryTextStyle::Title:
			Font.Size = Theme->TitleFontSize;
			Font.TypefaceFontName = TEXT("Bold");
			Font.LetterSpacing = 120;
			Color = Theme->AccentColor;
			bUpper = true;
			break;
		case EInventoryTextStyle::Body:
			Font.Size = Theme->BodyFontSize;
			Font.TypefaceFontName = TEXT("Regular");
			Font.LetterSpacing = 0;
			break;
		case EInventoryTextStyle::Sub:
			Font.Size = Theme->SmallFontSize;
			Font.TypefaceFontName = TEXT("Regular");
			Font.LetterSpacing = 80;
			Color = Theme->SubTextColor;
			bUpper = true;
			break;
		case EInventoryTextStyle::Accent:
			Font.Size = Theme->BodyFontSize;
			Font.TypefaceFontName = TEXT("Bold");
			Font.LetterSpacing = 0;
			Color = Theme->AccentColor;
			break;
		case EInventoryTextStyle::Danger:
			Font.Size = Theme->BodyFontSize;
			Font.TypefaceFontName = TEXT("Bold");
			Font.LetterSpacing = 0;
			Color = Theme->DangerColor;
			break;
		}

		Text->SetFont(Font);
		Text->SetColorAndOpacity(FSlateColor(Color));
		Text->SetShadowOffset(FVector2D(1.f, 1.f));
		Text->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.6f));
		Text->SetTextTransformPolicy(bUpper ? ETextTransformPolicy::ToUpper : ETextTransformPolicy::None);
	}

	void StylePanel(UBorder* Border)
	{
		if (!Border || !IsEnabled()) return;
		const UInventoryUISettings* Theme = UInventoryUISettings::Get();

		Border->SetBrush(FSlateRoundedBoxBrush(Theme->PanelColor, Theme->CornerRadius + 2.f, Theme->OutlineColor, 1.f));
		Border->SetBrushColor(FLinearColor::White);
		Border->SetPadding(FMargin(Theme->PanelPadding));
	}

	void StyleSlot(UBorder* Border, bool bHasItem, bool bHovered)
	{
		if (!Border || !IsEnabled()) return;
		const UInventoryUISettings* Theme = UInventoryUISettings::Get();

		// Filled slots get a solid outline, empty ones fade back, a hovered one lights up in the accent
		FLinearColor Outline = bHasItem ? Theme->OutlineColor : Theme->OutlineColor * FLinearColor(1.f, 1.f, 1.f, 0.4f);
		FLinearColor Fill = bHasItem ? Theme->SlotColor : Theme->EmptySlotColor;
		if (bHovered)
		{
			Outline = Theme->AccentColor;
			Fill = Theme->SlotColor * FLinearColor(1.25f, 1.25f, 1.25f, 1.f);
		}
		Border->SetBrush(FSlateRoundedBoxBrush(Fill, Theme->CornerRadius, Outline, 1.f));
		Border->SetBrushColor(FLinearColor::White);
	}

	void StyleScreenDim(UBorder* Border)
	{
		if (!Border || !IsEnabled()) return;

		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::Box;
		Brush.TintColor = FSlateColor(FLinearColor::White);
		Border->SetBrush(Brush);
		Border->SetBrushColor(UInventoryUISettings::Get()->ScreenDimColor);
	}

	void StyleButton(UButton* Button, bool bHighlighted)
	{
		if (!Button || !IsEnabled()) return;
		const UInventoryUISettings* Theme = UInventoryUISettings::Get();

		FButtonStyle Style = Button->GetStyle();
		Style.SetNormal(bHighlighted
			? FSlateRoundedBoxBrush(Theme->SlotColor * 1.2f, Theme->CornerRadius, Theme->AccentColor, 1.5f)
			: FSlateRoundedBoxBrush(Theme->SlotColor, Theme->CornerRadius, Theme->OutlineColor, 1.f));
		Style.SetHovered(FSlateRoundedBoxBrush(Theme->SlotColor * 1.35f, Theme->CornerRadius, Theme->AccentColor, 1.f));
		Style.SetPressed(FSlateRoundedBoxBrush(Theme->AccentColor * 0.8f, Theme->CornerRadius, Theme->AccentColor, 1.f));
		Style.SetNormalPadding(FMargin(10.f, 6.f));
		Style.SetPressedPadding(FMargin(10.f, 7.f, 10.f, 5.f));
		Button->SetStyle(Style);
		Button->SetBackgroundColor(FLinearColor::White);
	}

	void StyleBar(UProgressBar* Bar, float Percent)
	{
		if (!Bar || !IsEnabled()) return;
		const UInventoryUISettings* Theme = UInventoryUISettings::Get();
		StyleBarFill(Bar, Percent >= 0.9f ? Theme->DangerColor : Theme->AccentColor);
	}

	void StyleBarFill(UProgressBar* Bar, const FLinearColor& FillColor)
	{
		if (!Bar || !IsEnabled()) return;
		const UInventoryUISettings* Theme = UInventoryUISettings::Get();

		FProgressBarStyle Style = Bar->GetWidgetStyle();
		Style.SetBackgroundImage(FSlateRoundedBoxBrush(Theme->EmptySlotColor, 3.f, Theme->OutlineColor, 1.f));
		Style.SetFillImage(FSlateRoundedBoxBrush(FLinearColor::White, 3.f));
		Bar->SetWidgetStyle(Style);
		Bar->SetFillColorAndOpacity(FillColor);
	}

	UBorder* FindFirstBorder(UUserWidget* Widget)
	{
		if (!Widget || !Widget->WidgetTree) return nullptr;

		UBorder* Found = nullptr;
		Widget->WidgetTree->ForEachWidget([&Found](UWidget* Child)
		{
			if (!Found) Found = Cast<UBorder>(Child);
		});
		return Found;
	}
}
