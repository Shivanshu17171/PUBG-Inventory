// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/PlayerHUDWidget.h"
#include "UIs/NearbyItemsPanelWidget.h"
#include "UIs/InventoryNotificationWidget.h"

void UPlayerHUDWidget::InitHUD(UInventoryComponent* InInventoryComponent)
{
	if (NearbyItemsPanel) NearbyItemsPanel->InitPanel(InInventoryComponent);
	if (NotificationPanel) NotificationPanel->InitWidget(InInventoryComponent);
}

void UPlayerHUDWidget::SetInventoryOpen(bool bOpen)
{
	if (!NearbyItemsPanel) return;

	if (bOpen)
	{
		NearbyItemsPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		// Let the panel decide again (it hides itself when nothing is in range)
		NearbyItemsPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		NearbyItemsPanel->RefreshList();
	}
}

void UPlayerHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
}
