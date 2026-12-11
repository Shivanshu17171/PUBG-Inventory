// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/InventorySlotWidget.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "UIs/InventoryUIStyle.h"
#include "UIs/InventoryUISettings.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Blueprint/WidgetTree.h"
#include "ItemData/CoreItemData.h"

void UInventorySlotWidget::SetItemData(const UCoreItemData* ItemData)
{
	if (!ItemData || !ItemData->ItemIcon)
	{
		ClearSlot();
		return;
	}

	ItemImage->SetBrushFromTexture(ItemData->ItemIcon);
	ItemImage->SetVisibility(ESlateVisibility::HitTestInvisible);

	bHasItem = true;
	RefreshSlotBackground();
	SetDetails(ItemData);
}

void UInventorySlotWidget::ClearSlot()
{
	ItemImage->SetVisibility(ESlateVisibility::Collapsed);

	bHasItem = false;
	RefreshSlotBackground();
	SetDetails(nullptr);
}

void UInventorySlotWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// No "SlotBackground"? Use the first Border of the layout, so existing slots need no renaming
	if (!SlotBackground) SlotBackground = InventoryUIStyle::FindFirstBorder(this);

	RefreshSlotBackground();
}

void UInventorySlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	if (!ShouldHighlightOnHover()) return;
	bHovered = true;
	RefreshSlotBackground();
}

void UInventorySlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	if (!bHovered) return;
	bHovered = false;
	RefreshSlotBackground();
}

void UInventorySlotWidget::RefreshSlotBackground()
{
	InventoryUIStyle::StyleSlot(SlotBackground, bHasItem, bHovered && bHasItem);
}

void UInventorySlotWidget::SetDetails(const UCoreItemData* ItemData, int32 Count)
{
	if (!ItemData)
	{
		SetToolTip(nullptr);
		return;
	}

	BuildDetailsTooltip();
	if (!DetailsTooltip) return;

	DetailsName->SetText(ItemData->ItemName);

	DetailsDescription->SetText(ItemData->ItemDescription);
	DetailsDescription->SetVisibility(ItemData->ItemDescription.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);

	TArray<FText> Lines;
	ItemData->GetDetailLines(Lines);

	if (ItemData->ItemWeight > 0.f)
	{
		FNumberFormattingOptions OneDecimal;
		OneDecimal.MaximumFractionalDigits = 1;
		Lines.Add(Count > 1
			? FText::Format(NSLOCTEXT("PUBGInventory", "WeightStack", "Weight: {0} each, {1} total"),
				FText::AsNumber(ItemData->ItemWeight, &OneDecimal), FText::AsNumber(ItemData->ItemWeight * Count, &OneDecimal))
			: FText::Format(NSLOCTEXT("PUBGInventory", "WeightOne", "Weight: {0}"), FText::AsNumber(ItemData->ItemWeight, &OneDecimal)));
	}

	DetailsStats->SetText(FText::Join(FText::FromString(TEXT("\n")), Lines));
	DetailsStats->SetVisibility(Lines.Num() > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	SetToolTip(DetailsTooltip);
}

void UInventorySlotWidget::BuildDetailsTooltip()
{
	if (DetailsTooltip || !WidgetTree) return;

	DetailsTooltip = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	InventoryUIStyle::StylePanel(DetailsTooltip);
	if (!InventoryUIStyle::IsEnabled())
	{
		// Theme off: plain dark box so the text stays readable
		DetailsTooltip->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.85f));
		DetailsTooltip->SetPadding(FMargin(8.f));
	}

	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	DetailsTooltip->SetContent(Box);

	DetailsName = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	DetailsDescription = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	DetailsStats = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());

	InventoryUIStyle::StyleText(DetailsName, EInventoryTextStyle::Accent);
	// Description: body font in the grey sub-text color (the Sub style is uppercase, too loud for a sentence)
	InventoryUIStyle::StyleText(DetailsDescription, EInventoryTextStyle::Body);
	if (InventoryUIStyle::IsEnabled()) DetailsDescription->SetColorAndOpacity(FSlateColor(UInventoryUISettings::Get()->SubTextColor));
	InventoryUIStyle::StyleText(DetailsStats, EInventoryTextStyle::Body);

	DetailsDescription->SetAutoWrapText(true);
	DetailsDescription->SetWrapTextAt(260.f);
	DetailsStats->SetWrapTextAt(260.f);

	UVerticalBoxSlot* NameSlot = Box->AddChildToVerticalBox(DetailsName);
	UVerticalBoxSlot* DescriptionSlot = Box->AddChildToVerticalBox(DetailsDescription);
	UVerticalBoxSlot* StatsSlot = Box->AddChildToVerticalBox(DetailsStats);
	if (DescriptionSlot) DescriptionSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
	if (StatsSlot) StatsSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
}
