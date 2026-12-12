// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/BagItemPanelWidget.h"
#include "UIs/BagItemSlotWidget.h"
#include "UIs/InventorySlotWidget.h"
#include "ActorComponents/InventoryComponent.h"
#include "UIs/BagItemActionMenu.h"
#include "Components/PanelWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "UIs/InventoryUIStyle.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Engine/Engine.h"
#include "PUBGInventory.h"
#include "Blueprint/DragDropOperation.h"

void UBagItemPanelWidget::InitPanel(UInventoryComponent* InInventoryComponent)
{
	UnbindEvents();
	InventoryComponent = InInventoryComponent;

	RebuildList();

	if (InventoryComponent)
	{
		InventoryComponent->OnBagItemChanged.AddDynamic(this, &UBagItemPanelWidget::HandleBagItemChanged);
		InventoryComponent->OnBagWeightChanged.AddDynamic(this, &UBagItemPanelWidget::HandleBagWeightChanged);
		InventoryComponent->OnBagChanged.AddDynamic(this, &UBagItemPanelWidget::HandleBagChanged);
	}

	RefreshSummary();
}

void UBagItemPanelWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	InventoryUIStyle::StyleText(WeightText, EInventoryTextStyle::Sub);
	InventoryUIStyle::StyleText(EmptyText, EInventoryTextStyle::Sub);
	InventoryUIStyle::StyleBar(WeightBar, WeightBar ? WeightBar->GetPercent() : 0.f);
}

void UBagItemPanelWidget::HandleBagWeightChanged(float CurrentWeight, float MaxWeight)
{
	RefreshSummary();
}

void UBagItemPanelWidget::HandleBagChanged(ABag* NewBag)
{
	RefreshSummary();
}

void UBagItemPanelWidget::RefreshSummary()
{
	const bool bHasBag = InventoryComponent && InventoryComponent->HasBag();
	const float Current = bHasBag ? InventoryComponent->GetCurrentBagWeight() : 0.f;
	const float Max = bHasBag ? InventoryComponent->GetMaxBagWeight() : 0.f;
	const float Percent = Max > 0.f ? FMath::Clamp(Current / Max, 0.f, 1.f) : 0.f;

	if (WeightBar)
	{
		WeightBar->SetPercent(Percent);
		InventoryUIStyle::StyleBar(WeightBar, Percent);
		WeightBar->SetVisibility(bHasBag ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (WeightText)
	{
		FNumberFormattingOptions OneDecimal;
		OneDecimal.MaximumFractionalDigits = 1;
		WeightText->SetText(FText::Format(INVTEXT("{0} / {1}"),
			FText::AsNumber(Current, &OneDecimal), FText::AsNumber(Max, &OneDecimal)));
		WeightText->SetVisibility(bHasBag ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (EmptyText)
	{
		const bool bEmpty = !bHasBag || InventoryComponent->ItemArray.Num() == 0;
		EmptyText->SetText(bHasBag ? INVTEXT("Backpack is empty") : INVTEXT("No backpack"));
		EmptyText->SetVisibility(bEmpty ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UBagItemPanelWidget::NativeDestruct()
{
	UnbindEvents();
	if (ActionMenu) ActionMenu->RemoveFromParent();
	Super::NativeDestruct();
}

void UBagItemPanelWidget::UnbindEvents()
{
	if (!InventoryComponent) return;
	InventoryComponent->OnBagItemChanged.RemoveDynamic(this, &UBagItemPanelWidget::HandleBagItemChanged);
	InventoryComponent->OnBagWeightChanged.RemoveDynamic(this, &UBagItemPanelWidget::HandleBagWeightChanged);
	InventoryComponent->OnBagChanged.RemoveDynamic(this, &UBagItemPanelWidget::HandleBagChanged);
}

void UBagItemPanelWidget::HandleBagItemChanged(int32 SlotId, EInventorySlotChange Change, const FInventoryItem& Item)
{
	switch (Change)
	{
	case EInventorySlotChange::Added:
	case EInventorySlotChange::Updated:
		AddOrUpdateRow(Item);
		// Keep an open menu's amount slider in step with the slot
		if (ActionMenu && ActionMenu->IsOpenForSlot(SlotId)) ActionMenu->RefreshSlot(Item);
		break;

	case EInventorySlotChange::Removed:
		RemoveRow(SlotId);
		if (ActionMenu && ActionMenu->IsOpenForSlot(SlotId)) ActionMenu->CloseMenu();
		break;
	}

	// Empty text follows the item count
	RefreshSummary();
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
	NewRow->OnRightClicked.BindUObject(this, &UBagItemPanelWidget::HandleRowRightClicked);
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

void UBagItemPanelWidget::HandleRowRightClicked(int32 SlotId)
{
	FInventoryItem BagSlot;
	if (!InventoryComponent || !InventoryComponent->GetBagSlot(SlotId, BagSlot)) return;

	if (!EnsureActionMenu()) return;

	ActionMenu->OpenForSlot(InventoryComponent, BagSlot);

	// Open the menu right under the clicked row, lined up with its left edge
	FVector2D MenuPosition = UWidgetLayoutLibrary::GetMousePositionOnViewport(this);
	if (const TObjectPtr<UBagItemSlotWidget>* Row = RowsBySlotId.Find(SlotId); Row && *Row)
	{
		const FGeometry& RowGeometry = (*Row)->GetCachedGeometry();
		const FVector2D RowBottomLeft = RowGeometry.LocalToAbsolute(FVector2D(0.f, RowGeometry.GetLocalSize().Y));
		FVector2D PixelPosition;
		USlateBlueprintLibrary::AbsoluteToViewport(this, RowBottomLeft, PixelPosition, MenuPosition);

		// Same width as the row, so the menu reads as part of it
		ActionMenu->SetMenuWidth(RowGeometry.GetLocalSize().X);
	}
	ActionMenu->SetPositionInViewport(MenuPosition, false);
}

void UBagItemPanelWidget::CloseActionMenu()
{
	if (ActionMenu) ActionMenu->CloseMenu();
}

bool UBagItemPanelWidget::EnsureActionMenu()
{
	if (ActionMenu) return true;

	if (!ActionMenuClass)
	{
		// Also on screen: this is a Blueprint setup mistake that is easy to miss in the Output Log
		UE_LOG(LogPUBGInventory, Error, TEXT("Action Menu Class is not set on %s"), *GetName());
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red,
			FString::Printf(TEXT("Action Menu Class is not set on %s (set it in WBP_BagItemPanel Class Defaults)"), *GetName()));
		return false;
	}
	ActionMenu = CreateWidget<UBagItemActionMenu>(GetOwningPlayer(), ActionMenuClass);
	if (!ActionMenu) return false;

	// Added once, above the inventory; afterwards it is only shown and hidden
	ActionMenu->AddToViewport(100);
	return true;
}

bool UBagItemPanelWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	if (InOperation && InOperation->Tag == UBagItemSlotWidget::DragTag.ToString())
	{
		if (UBagItemSlotWidget* Row = Cast<UBagItemSlotWidget>(InOperation->Payload)) Row->EndDrag();
		return true;
	}
	return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
}

void UBagItemPanelWidget::HandleRowDroppedOutside(UBagItemSlotWidget* Row)
{
	if (!Row) return;
	Row->EndDrag();

	FInventoryItem BagSlot;
	if (!InventoryComponent || !InventoryComponent->GetBagSlot(Row->GetSlotId(), BagSlot)) return;

	// Dragging drops the whole slot (a stack too); to drop part of a stack use right-click > Drop and the slider
	CloseActionMenu();
	InventoryComponent->DropItemFromBag(BagSlot.SlotId, BagSlot.Count);
}

void UBagItemPanelWidget::OpenDropMenuForSlot(UInventorySlotWidget* SlotWidget)
{
	if (!SlotWidget || !SlotWidget->CanDropFromSlot() || !EnsureActionMenu()) return;

	TWeakObjectPtr<UInventorySlotWidget> WeakSlot = SlotWidget;
	ActionMenu->OpenForDropAction(FSimpleDelegate::CreateWeakLambda(SlotWidget, [WeakSlot]()
	{
		if (WeakSlot.IsValid()) WeakSlot->OnDropRequested.ExecuteIfBound();
	}));

	// Under the slot, lined up with its left edge, at least 140 wide so the button label fits
	const FGeometry& SlotGeometry = SlotWidget->GetCachedGeometry();
	const FVector2D SlotBottomLeft = SlotGeometry.LocalToAbsolute(FVector2D(0.f, SlotGeometry.GetLocalSize().Y));
	FVector2D PixelPosition, ViewportPosition;
	USlateBlueprintLibrary::AbsoluteToViewport(this, SlotBottomLeft, PixelPosition, ViewportPosition);
	ActionMenu->SetMenuWidth(FMath::Max(140.f, SlotGeometry.GetLocalSize().X));
	ActionMenu->SetPositionInViewport(ViewportPosition, false);
}
