// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/BagItemPanelWidget.h"
#include "UIs/BagItemSlotWidget.h"
#include "ActorComponents/InventoryComponent.h"
#include "Components/PanelWidget.h"
#include "PUBGInventory.h"

void UBagItemPanelWidget::InitPanel(UInventoryComponent* InInventoryComponent)
{
	UnbindEvents();
	InventoryComponent = InInventoryComponent;

	RebuildList();

	if (InventoryComponent)
	{
		InventoryComponent->OnBagItemChanged.AddDynamic(this, &UBagItemPanelWidget::HandleBagItemChanged);
	}
}

void UBagItemPanelWidget::NativeDestruct()
{
	UnbindEvents();
	Super::NativeDestruct();
}

void UBagItemPanelWidget::UnbindEvents()
{
	if (!InventoryComponent) return;
	InventoryComponent->OnBagItemChanged.RemoveDynamic(this, &UBagItemPanelWidget::HandleBagItemChanged);
}

void UBagItemPanelWidget::HandleBagItemChanged(int32 SlotId, EInventorySlotChange Change, const FInventoryItem& Item)
{
	switch (Change)
	{
	case EInventorySlotChange::Added:
	case EInventorySlotChange::Updated:
		AddOrUpdateRow(Item);
		break;

	case EInventorySlotChange::Removed:
		RemoveRow(SlotId);
		break;
	}
}

void UBagItemPanelWidget::RebuildList()
{
	BagItemContainer->ClearChildren();
	RowsBySlotId.Reset();

	if (!InventoryComponent) return;

	for (const FInventoryItem& Item : InventoryComponent->ItemArray)
	{
		AddOrUpdateRow(Item);
	}
}

void UBagItemPanelWidget::AddOrUpdateRow(const FInventoryItem& Item)
{
	if (TObjectPtr<UBagItemSlotWidget>* ExistingRow = RowsBySlotId.Find(Item.SlotId))
	{
		(*ExistingRow)->SetBagItem(Item);
		return;
	}

	if (!SlotWidgetClass)
	{
		UE_LOG(LogPUBGInventory, Error, TEXT("Slot Widget Class is not set on %s"), *GetName());
		return;
	}

	UBagItemSlotWidget* NewRow = CreateWidget<UBagItemSlotWidget>(this, SlotWidgetClass);
	if (!NewRow) return;

	NewRow->SetBagItem(Item);
	BagItemContainer->AddChild(NewRow);
	RowsBySlotId.Add(Item.SlotId, NewRow);
}

void UBagItemPanelWidget::RemoveRow(int32 SlotId)
{
	TObjectPtr<UBagItemSlotWidget> Row;
	if (RowsBySlotId.RemoveAndCopyValue(SlotId, Row) && Row)
	{
		Row->RemoveFromParent();
	}
}
