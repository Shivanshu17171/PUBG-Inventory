// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/BagItemSlotWidget.h"
#include "Components/TextBlock.h"
#include "UIs/InventoryUIStyle.h"
#include "InputCoreTypes.h"
#include "ActorComponents/InventoryComponent.h"
#include "ItemData/CoreItemData.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/DragDropOperation.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"

const FName UBagItemSlotWidget::DragTag(TEXT("BagItem"));

void UBagItemSlotWidget::SetBagItem(const FInventoryItem& Item)
{
	SlotId = Item.SlotId;

	if (!Item.ItemData)
	{
		ClearSlot();
		return;
	}

	SetItemData(Item.ItemData);
	SetDetails(Item.ItemData, Item.Count);

	ItemName->SetText(Item.ItemData->ItemName);
	ItemName->SetVisibility(ESlateVisibility::HitTestInvisible);

	ItemQuantity->SetText(FText::AsNumber(Item.Count));
	DragLabel = Item.Count > 1
		? FText::Format(INVTEXT("{0}  x{1}"), Item.ItemData->ItemName, FText::AsNumber(Item.Count))
		: Item.ItemData->ItemName;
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

	// Left press on an item: start watching for a drag (a plain click still reaches the inventory screen)
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && SlotId != INDEX_NONE)
	{
		return UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton).NativeReply;
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UBagItemSlotWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	if (SlotId == INDEX_NONE) return;

	UDragDropOperation* Operation = NewObject<UDragDropOperation>(this);
	Operation->Tag = DragTag.ToString();
	Operation->Payload = this;
	Operation->Pivot = EDragPivot::MouseDown;

	// Drag visual: a small panel with the item name and count, built here so no extra widget is needed
	if (WidgetTree)
	{
		UBorder* Visual = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		InventoryUIStyle::StylePanel(Visual);
		if (!InventoryUIStyle::IsEnabled()) Visual->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.8f));
		Visual->SetPadding(FMargin(10.f, 6.f));

		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(DragLabel);
		InventoryUIStyle::StyleText(Label, EInventoryTextStyle::Accent);
		Visual->SetContent(Label);
		Operation->DefaultDragVisual = Visual;
	}

	SetRenderOpacity(0.4f);
	OutOperation = Operation;
}

void UBagItemSlotWidget::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragCancelled(InDragDropEvent, InOperation);
	EndDrag();
}

void UBagItemSlotWidget::EndDrag()
{
	SetRenderOpacity(1.f);
}
