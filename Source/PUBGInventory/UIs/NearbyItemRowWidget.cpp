// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/NearbyItemRowWidget.h"
#include "ActorComponents/InventoryComponent.h"
#include "ItemDefinition/ItemDefinition.h"
#include "ItemData/CoreItemData.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "UIs/InventoryUIStyle.h"

void UNearbyItemRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	PickupButton->OnClicked.AddDynamic(this, &UNearbyItemRowWidget::HandlePickupClicked);
}

void UNearbyItemRowWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	InventoryUIStyle::StyleButton(PickupButton);
	InventoryUIStyle::StyleText(ItemName, EInventoryTextStyle::Body);
	InventoryUIStyle::StyleText(ItemQuantity, EInventoryTextStyle::Accent);
	// "KeyHint" as a Text (e.g. "F") gets the accent; any other widget is left as designed
	InventoryUIStyle::StyleText(Cast<UTextBlock>(KeyHint), EInventoryTextStyle::Accent);
}

void UNearbyItemRowWidget::SetItem(AItemDefinition* InItem, UInventoryComponent* InInventoryComponent, bool bIsFKeyTarget, bool bIsAimed)
{
	InventoryUIStyle::StyleButton(PickupButton, bIsAimed);

	Item = InItem;
	InventoryComponent = InInventoryComponent;

	const UCoreItemData* ItemData = IsValid(InItem) ? InItem->GetItemData() : nullptr;
	SetItemData(ItemData);
	SetDetails(ItemData, IsValid(InItem) ? InItem->CurrentItemCount : 1);

	const FText Name = (ItemData && !ItemData->ItemName.IsEmpty()) ? ItemData->ItemName
		: FText::FromString(IsValid(InItem) ? InItem->GetName() : FString());
	ItemName->SetText(Name);

	// Piles (heals, ammo) show how many are on the ground; single items don't
	if (ItemQuantity)
	{
		const int32 Count = IsValid(InItem) ? InItem->CurrentItemCount : 0;
		ItemQuantity->SetText(FText::AsNumber(Count));
		ItemQuantity->SetVisibility(Count > 1 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (KeyHint)
	{
		KeyHint->SetVisibility(bIsFKeyTarget ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UNearbyItemRowWidget::HandlePickupClicked()
{
	if (InventoryComponent && Item.IsValid())
	{
		InventoryComponent->PickupItemManually(Item.Get());
	}
}
