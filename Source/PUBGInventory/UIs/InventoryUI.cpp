// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/InventoryUI.h"
#include "ActorComponents/InventoryComponent.h"
#include "GameFramework/Pawn.h"
#include "UIs/ArmorPanelWidget.h"
#include "UIs/BagItemPanelWidget.h"
#include "UIs/WeaponPanelWidget.h"
#include "UIs/NearbyItemsPanelWidget.h"
#include "UIs/InventoryUIStyle.h"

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
