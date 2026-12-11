// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/NearbyItemsPanelWidget.h"
#include "UIs/NearbyItemRowWidget.h"
#include "ActorComponents/InventoryComponent.h"
#include "ItemDefinition/ItemDefinition.h"
#include "Components/PanelWidget.h"
#include "PUBGInventory.h"

void UNearbyItemsPanelWidget::InitPanel(UInventoryComponent* InInventoryComponent)
{
	UnbindEvents();
	InventoryComponent = InInventoryComponent;
	if (InventoryComponent)
	{
		InventoryComponent->OnNearbyItemsChanged.AddDynamic(this, &UNearbyItemsPanelWidget::RefreshList);
	}
	RefreshList();
}

void UNearbyItemsPanelWidget::NativeDestruct()
{
	UnbindEvents();
	Super::NativeDestruct();
}

void UNearbyItemsPanelWidget::UnbindEvents()
{
	if (!InventoryComponent) return;
	InventoryComponent->OnNearbyItemsChanged.RemoveDynamic(this, &UNearbyItemsPanelWidget::RefreshList);
}

void UNearbyItemsPanelWidget::RefreshList()
{
	const TArray<AItemDefinition*> Items = InventoryComponent ? InventoryComponent->GetNearbyItems() : TArray<AItemDefinition*>();

	// F picks up only the aimed item: that row gets the outline and the F hint
	const AItemDefinition* Aimed = InventoryComponent ? InventoryComponent->GetTargetedItem() : nullptr;
	const AItemDefinition* FKeyTarget = Aimed;

	if (Items.Num() > 0 && !RowWidgetClass)
	{
		UE_LOG(LogPUBGInventory, Error, TEXT("Row Widget Class is not set on %s"), *GetName());
	}

	// Make sure there is a row for every item (rows are kept and reused)
	while (RowWidgetClass && Rows.Num() < Items.Num())
	{
		UNearbyItemRowWidget* NewRow = CreateWidget<UNearbyItemRowWidget>(this, RowWidgetClass);
		if (!NewRow) break;
		NearbyItemList->AddChild(NewRow);
		Rows.Add(NewRow);
	}

	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		UNearbyItemRowWidget* Row = Rows[Index];
		if (!Row) continue;

		if (Items.IsValidIndex(Index))
		{
			Row->SetItem(Items[Index], InventoryComponent, Items[Index] == FKeyTarget, Items[Index] == Aimed);
			Row->SetVisibility(ESlateVisibility::Visible);
		}
		else
		{
			Row->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (bHideWhenEmpty)
	{
		SetVisibility(Items.Num() > 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}
