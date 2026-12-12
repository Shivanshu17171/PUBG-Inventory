// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/BagItemActionMenu.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/SlateTypes.h"
#include "ItemData/CoreItemData.h"
#include "UIs/InventoryUISettings.h"
#include "UIs/InventoryUIStyle.h"

void UBagItemActionMenu::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UseButton->OnClicked.AddDynamic(this, &UBagItemActionMenu::HandleUseClicked);
	DropButton->OnClicked.AddDynamic(this, &UBagItemActionMenu::HandleDropClicked);
	AmountSlider->OnValueChanged.AddDynamic(this, &UBagItemActionMenu::HandleAmountChanged);
	ConfirmDropButton->OnClicked.AddDynamic(this, &UBagItemActionMenu::HandleConfirmDropClicked);
	CancelDropButton->OnClicked.AddDynamic(this, &UBagItemActionMenu::HandleCancelDropClicked);

	AmountSlider->SetStepSize(1.f);
	SetVisibility(ESlateVisibility::Collapsed);
}

void UBagItemActionMenu::OpenForSlot(UInventoryComponent* InInventoryComponent, const FInventoryItem& BagSlot)
{
	if (!InInventoryComponent || !IsValid(BagSlot.ItemData))
	{
		CloseMenu();
		return;
	}

	InventoryComponent = InInventoryComponent;
	SlotId = BagSlot.SlotId;
	EquipmentDropAction.Unbind();

	// The item's data decides if it can be used; every bag item can be dropped
	UseButton->SetVisibility(BagSlot.ItemData->CanBeUsed() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	ShowAmountPanel(false);
	SetVisibility(ESlateVisibility::Visible);
}

void UBagItemActionMenu::OpenForDropAction(FSimpleDelegate DropAction)
{
	SlotId = INDEX_NONE;
	EquipmentDropAction = DropAction;

	UseButton->SetVisibility(ESlateVisibility::Collapsed);
	ShowAmountPanel(false);
	SetVisibility(ESlateVisibility::Visible);
}

void UBagItemActionMenu::OpenDropAmountForSlot(UInventoryComponent* InInventoryComponent, const FInventoryItem& BagSlot)
{
	OpenForSlot(InInventoryComponent, BagSlot);
	if (SlotId != INDEX_NONE) HandleDropClicked();
}

void UBagItemActionMenu::RefreshSlot(const FInventoryItem& BagSlot)
{
	if (!IsOpenForSlot(BagSlot.SlotId)) return;

	const float NewMax = FMath::Max(1, BagSlot.Count);
	AmountSlider->SetMaxValue(NewMax);
	if (AmountSlider->GetValue() > NewMax)
	{
		AmountSlider->SetValue(NewMax);
		HandleAmountChanged(NewMax);
	}
}

void UBagItemActionMenu::CloseMenu()
{
	SlotId = INDEX_NONE;
	EquipmentDropAction.Unbind();
	SetVisibility(ESlateVisibility::Collapsed);
}

void UBagItemActionMenu::HandleUseClicked()
{
	if (InventoryComponent) InventoryComponent->UseItemFromBag(SlotId);
	CloseMenu();
}

void UBagItemActionMenu::HandleDropClicked()
{
	// Equipment slot: drop it at once
	if (EquipmentDropAction.IsBound())
	{
		const FSimpleDelegate DropAction = EquipmentDropAction;
		CloseMenu();
		DropAction.ExecuteIfBound();
		return;
	}

	FInventoryItem BagSlot;
	if (!InventoryComponent || !InventoryComponent->GetBagSlot(SlotId, BagSlot))
	{
		CloseMenu();
		return;
	}

	// A single item (every non-stackable item is one per slot) drops at once
	if (BagSlot.Count <= 1)
	{
		InventoryComponent->DropItemFromBag(SlotId, 1);
		CloseMenu();
		return;
	}

	// A stack: pick the amount first. Starts at the whole stack.
	AmountSlider->SetMinValue(1.f);
	AmountSlider->SetMaxValue(BagSlot.Count);
	AmountSlider->SetValue(BagSlot.Count);
	HandleAmountChanged(BagSlot.Count);
	ShowAmountPanel(true);
}

void UBagItemActionMenu::HandleAmountChanged(float Value)
{
	AmountText->SetText(FText::AsNumber(GetSelectedAmount()));
}

void UBagItemActionMenu::HandleConfirmDropClicked()
{
	if (InventoryComponent) InventoryComponent->DropItemFromBag(SlotId, GetSelectedAmount());
	CloseMenu();
}

void UBagItemActionMenu::HandleCancelDropClicked()
{
	CloseMenu();
}

void UBagItemActionMenu::ShowAmountPanel(bool bShow)
{
	ActionPanel->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	AmountPanel->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

int32 UBagItemActionMenu::GetSelectedAmount() const
{
	return FMath::Max(1, FMath::RoundToInt32(AmountSlider->GetValue()));
}

void UBagItemActionMenu::SetMenuWidth(float Width)
{
	if (USizeBox* RootBox = Cast<USizeBox>(GetRootWidget()))
	{
		RootBox->SetWidthOverride(Width);
	}
}

void UBagItemActionMenu::NativePreConstruct()
{
	Super::NativePreConstruct();
	if (bApplyMenuStyle && InventoryUIStyle::IsEnabled()) ApplyStyle();
}

void UBagItemActionMenu::ApplyStyle()
{
	const UInventoryUISettings* Theme = UInventoryUISettings::Get();

	if (MenuBackground)
	{
		MenuBackground->SetBrush(FSlateRoundedBoxBrush(Theme->PanelColor, Theme->CornerRadius + 2.f, Theme->OutlineColor, 1.f));
		MenuBackground->SetBrushColor(FLinearColor::White);
		MenuBackground->SetPadding(FMargin(6.f));
	}

	// Main actions in plain labels; Confirm gets the accent so the final step stands out
	StyleButton(UseButton, false);
	StyleButton(DropButton, false);
	StyleButton(ConfirmDropButton, true);
	StyleButton(CancelDropButton, false);

	if (AmountText)
	{
		StyleText(AmountText, Theme->AccentColor, FontSize + 4);
	}

	if (AmountSlider)
	{
		AmountSlider->SetSliderBarColor(Theme->OutlineColor);
		AmountSlider->SetSliderHandleColor(Theme->AccentColor);
	}
}

void UBagItemActionMenu::StyleButton(UButton* Button, bool bAccentLabel) const
{
	if (!Button) return;

	// Same buttons as the rest of the inventory
	InventoryUIStyle::StyleButton(Button);
	const UInventoryUISettings* Theme = UInventoryUISettings::Get();

	// The label is the Text placed directly inside the button
	if (UTextBlock* Label = Cast<UTextBlock>(Button->GetContent()))
	{
		StyleText(Label, bAccentLabel ? Theme->AccentColor : Theme->TextColor, FontSize);
	}
}

void UBagItemActionMenu::StyleText(UTextBlock* Text, const FLinearColor& Color, int32 Size) const
{
	if (!Text) return;

	FSlateFontInfo Font = Text->GetFont();
	Font.Size = Size;
	Font.TypefaceFontName = TEXT("Bold");
	Font.LetterSpacing = 60;
	Text->SetFont(Font);
	Text->SetColorAndOpacity(FSlateColor(Color));
	Text->SetShadowOffset(FVector2D(1.f, 1.f));
	Text->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	Text->SetTextTransformPolicy(ETextTransformPolicy::ToUpper);
	Text->SetJustification(ETextJustify::Center);
}
