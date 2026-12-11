// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/WeaponSlotWidget.h"
#include "Components/TextBlock.h"
#include "UIs/InventoryUIStyle.h"
#include "Items/Weapon/BaseWeapon.h"
#include "Items/Weapon/GunWeapon.h"
#include "ItemData/GunData.h"

void UWeaponSlotWidget::SetWeapon(const ABaseWeapon* Weapon, int32 AmmoInBag)
{
	if (!IsValid(Weapon) || !Weapon->WeaponItemData)
	{
		ClearSlot();
		return;
	}

	SetItemData(Weapon->WeaponItemData);

	WeaponName->SetText(Weapon->WeaponItemData->ItemName);
	WeaponName->SetVisibility(ESlateVisibility::HitTestInvisible);

	// Guns show ammo; melee weapons (and guns without gun data) do not
	const AGunWeapon* Gun = Cast<AGunWeapon>(Weapon);
	const UGunData* GunData = Gun ? Gun->GetGunData() : nullptr;
	if (!GunData)
	{
		SetAmmoVisible(false);
		return;
	}

	AmmoTypeText->SetText(GunData->AmmoType == EAmmoType::None
		? FText::FromString(TEXT("-"))
		: StaticEnum<EAmmoType>()->GetDisplayNameTextByValue(static_cast<int64>(GunData->AmmoType)));

	const int32 BulletsInMag = FMath::RoundToInt32(Gun->WeaponReadWriteData.CurrentBulletsInMag);
	AmmoCountText->SetText(FText::Format(FText::FromString(TEXT("{0} / {1}")),
		FText::AsNumber(BulletsInMag), FText::AsNumber(AmmoInBag)));

	SetAmmoVisible(true);
}

void UWeaponSlotWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	InventoryUIStyle::StyleText(SlotLabel, EInventoryTextStyle::Sub);
	InventoryUIStyle::StyleText(WeaponName, EInventoryTextStyle::Body);
	InventoryUIStyle::StyleText(AmmoTypeText, EInventoryTextStyle::Sub);
	InventoryUIStyle::StyleText(AmmoCountText, EInventoryTextStyle::Accent);
}

void UWeaponSlotWidget::SetSlotLabel(const FText& Label)
{
	if (SlotLabel) SlotLabel->SetText(Label);
}

void UWeaponSlotWidget::ClearSlot()
{
	Super::ClearSlot();

	WeaponName->SetVisibility(ESlateVisibility::Collapsed);
	SetAmmoVisible(false);
}

void UWeaponSlotWidget::SetAmmoVisible(bool bVisible)
{
	const ESlateVisibility NewVisibility = bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	AmmoTypeText->SetVisibility(NewVisibility);
	AmmoCountText->SetVisibility(NewVisibility);
}
