// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PlayerHUDWidget.generated.h"

class UInventoryComponent;
class UNearbyItemsPanelWidget;
class UInventoryNotificationWidget;

/**
 * Always-on HUD: the nearby items list and the pickup / drop notifications.
 * Blueprint layout can contain "NearbyItemsPanel" (NearbyItemsPanelWidget) and "NotificationPanel"
 * (InventoryNotificationWidget); both are optional. Created by the player controller (HUD Widget Class).
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UPlayerHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Hands the inventory to the panels */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void InitHUD(UInventoryComponent* InInventoryComponent);

	/** The inventory screen has its own nearby list, so the HUD one hides while it is open */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void SetInventoryOpen(bool bOpen);

protected:
	/** The HUD never takes clicks: it sits above the inventory screen and lets every click through */
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNearbyItemsPanelWidget> NearbyItemsPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UInventoryNotificationWidget> NotificationPanel;
};
