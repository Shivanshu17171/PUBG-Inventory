// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/InventorySlotWidget.h"
#include "Components/Image.h"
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
}

void UInventorySlotWidget::ClearSlot()
{
	ItemImage->SetVisibility(ESlateVisibility::Collapsed);
}
