// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/BagItemSlotWidget.h"
#include "Components/TextBlock.h"
#include "UIs/InventoryUIStyle.h"
#include "InputCoreTypes.h"
#include "ActorComponents/InventoryComponent.h"
#include "ItemData/CoreItemData.h"

void UBagItemSlotWidget::SetBagItem(const FInventoryItem& Item)
{
	SlotId = Item.SlotId;

	if (!Item.ItemData)
	{
		ClearSlot();
		return;
	}

	SetItemData(Item.ItemData);

	ItemName->SetText(Item.ItemData->ItemName);
	ItemName->SetVisibility(ESlateVisibility::HitTestInvisible);

	ItemQuantity->SetText(FText::AsNumber(Item.Count));
	ItemQuantity->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UBagItemSlotWidget::ClearSlot()
{
	Super::ClearSlot();

	ItemName->SetVisibility(ESlateVisibility::Collapsed);
	ItemQuantity->SetVisibility(ESlateVisibility::Collapsed);
}

void UBagItemSlotWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	InventoryUIStyle::StyleText(ItemName, EInventoryTextStyle::Body);
	InventoryUIStyle::StyleText(ItemQuantity, EInventoryTextStyle::Accent);
}

void UBagItemSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// The row has to be hit-testable to receive right-clicks (its texts and icon are not)
	SetVisibility(ESlateVisibility::Visible);
}

FReply UBagItemSlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton && SlotId != INDEX_NONE)
	{
		OnRightClicked.ExecuteIfBound(SlotId);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}
