// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/BagItemSlotWidget.h"
#include "Components/TextBlock.h"
#include "ActorComponents/InventoryComponent.h"
#include "ItemData/CoreItemData.h"

void UBagItemSlotWidget::SetBagItem(const FInventoryItem& Item)
{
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
