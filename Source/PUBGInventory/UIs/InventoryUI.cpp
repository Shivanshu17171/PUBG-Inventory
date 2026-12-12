// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/InventoryUI.h"
#include "ActorComponents/InventoryComponent.h"
#include "GameFramework/Pawn.h"
#include "UIs/ArmorPanelWidget.h"
#include "UIs/BagItemPanelWidget.h"
#include "UIs/WeaponPanelWidget.h"
#include "UIs/NearbyItemsPanelWidget.h"
#include "UIs/InventoryUIStyle.h"
#include "UIs/BagItemSlotWidget.h"
#include "Blueprint/DragDropOperation.h"

void UInventoryUI::NativeConstruct()
{
	// Find the component before Super, so the Blueprint "Event Construct" can already use it
	if (!InventoryComponent)
	{
		if (APawn* Pawn = GetOwningPlayerPawn())
		{
			InventoryComponent = Pawn->FindComponentByClass<UInventoryComponent>();
		}
	}

	// Hand the inventory to each panel; they bind their own events and fill themselves
	if (ArmorPanel) ArmorPanel->InitPanel(InventoryComponent);
	if (BagItemPanel) BagItemPanel->InitPanel(InventoryComponent);
	if (WeaponPanel) WeaponPanel->InitPanel(InventoryComponent);
	if (NearbyItemsPanel) NearbyItemsPanel->InitPanel(InventoryComponent);

	Super::NativeConstruct();
}

void UInventoryUI::NativePreConstruct()
{
	Super::NativePreConstruct();
	InventoryUIStyle::StyleScreenDim(ScreenBackground);
}

void UInventoryUI::CloseMenus()
{
	if (BagItemPanel) BagItemPanel->CloseActionMenu();
}

FReply UInventoryUI::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Row right-clicks and the menu's own buttons handle their clicks first, so they never reach this
	CloseMenus();
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

bool UInventoryUI::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	// Drops on the bag panel are handled (ignored) there, so anything reaching here is outside the bag
	if (InOperation && InOperation->Tag == UBagItemSlotWidget::DragTag.ToString())
	{
		if (UBagItemSlotWidget* Row = Cast<UBagItemSlotWidget>(InOperation->Payload))
		{
			if (BagItemPanel) BagItemPanel->HandleRowDroppedOutside(Row);
			else Row->EndDrag();
		}
		return true;
	}

	// Equipment: drops on its own panel are handled (ignored) there, so this is outside it
	if (InOperation && InOperation->Tag == UInventorySlotWidget::EquipmentDragTag.ToString())
	{
		if (UInventorySlotWidget* SlotWidget = Cast<UInventorySlotWidget>(InOperation->Payload))
		{
			SlotWidget->EndSlotDrag();
			CloseMenus();
			SlotWidget->OnDropRequested.ExecuteIfBound();
		}
		return true;
	}
	return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
}

void UInventoryUI::OpenDropMenuForSlot(UInventorySlotWidget* SlotWidget)
{
	if (BagItemPanel && SlotWidget) BagItemPanel->OpenDropMenuForSlot(SlotWidget);
}
