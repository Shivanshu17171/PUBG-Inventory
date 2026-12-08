// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/ArmorPanelWidget.h"
#include "UIs/ArmorSlotWidget.h"
#include "UIs/InventorySlotWidget.h"
#include "ActorComponents/InventoryComponent.h"
#include "Items/Protection.h"
#include "Items/Bag.h"
#include "ItemData/PBagData.h"

void UArmorPanelWidget::InitPanel(UInventoryComponent* InInventoryComponent)
{
	UnbindEvents();
	InventoryComponent = InInventoryComponent;

	if (!InventoryComponent)
	{
		HelmetSlot->ClearSlot();
		VestSlot->ClearSlot();
		BagSlot->ClearSlot();
		return;
	}

	InventoryComponent->OnHelmetChanged.AddDynamic(this, &UArmorPanelWidget::HandleHelmetChanged);
	InventoryComponent->OnVestChanged.AddDynamic(this, &UArmorPanelWidget::HandleVestChanged);
	InventoryComponent->OnBagChanged.AddDynamic(this, &UArmorPanelWidget::HandleBagChanged);

	// First fill: show what is already equipped
	HandleHelmetChanged(InventoryComponent->EquippedHelmet);
	HandleVestChanged(InventoryComponent->EquippedVest);
	HandleBagChanged(InventoryComponent->EquippedBag);
}

void UArmorPanelWidget::NativeDestruct()
{
	UnbindEvents();
	Super::NativeDestruct();
}

void UArmorPanelWidget::UnbindEvents()
{
	if (!InventoryComponent) return;

	InventoryComponent->OnHelmetChanged.RemoveDynamic(this, &UArmorPanelWidget::HandleHelmetChanged);
	InventoryComponent->OnVestChanged.RemoveDynamic(this, &UArmorPanelWidget::HandleVestChanged);
	InventoryComponent->OnBagChanged.RemoveDynamic(this, &UArmorPanelWidget::HandleBagChanged);
}

void UArmorPanelWidget::HandleHelmetChanged(AProtection* NewArmor)
{
	HelmetSlot->SetArmor(NewArmor);
}

void UArmorPanelWidget::HandleVestChanged(AProtection* NewArmor)
{
	VestSlot->SetArmor(NewArmor);
}

void UArmorPanelWidget::HandleBagChanged(ABag* NewBag)
{
	BagSlot->SetItemData(IsValid(NewBag) ? NewBag->BagData : nullptr);
}
