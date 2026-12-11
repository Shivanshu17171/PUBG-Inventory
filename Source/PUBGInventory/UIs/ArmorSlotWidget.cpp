// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/ArmorSlotWidget.h"
#include "Components/TextBlock.h"
#include "UIs/InventoryUIStyle.h"
#include "Items/Protection.h"
#include "ItemData/PProtectionItemData.h"

void UArmorSlotWidget::SetArmor(const AProtection* Armor)
{
	if (!IsValid(Armor) || !Armor->ArmorData)
	{
		ClearSlot();
		return;
	}

	SetItemData(Armor->ArmorData);

	ShieldCurrentDurability->SetText(FText::AsNumber(Armor->ArmorUpdateData.CurrentShieldMultiplier));
	ShieldCurrentDurability->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (ShieldOverlay) ShieldOverlay->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UArmorSlotWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	InventoryUIStyle::StyleText(ShieldCurrentDurability, EInventoryTextStyle::Accent);
}

void UArmorSlotWidget::ClearSlot()
{
	Super::ClearSlot();

	ShieldCurrentDurability->SetVisibility(ESlateVisibility::Collapsed);
	if (ShieldOverlay) ShieldOverlay->SetVisibility(ESlateVisibility::Collapsed);
}
