// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/WeaponPanelWidget.h"
#include "UIs/WeaponSlotWidget.h"
#include "Items/Weapon/BaseWeapon.h"
#include "Items/Weapon/GunWeapon.h"
#include "ItemData/GunData.h"
#include "ItemData/AmmoData.h"

void UWeaponPanelWidget::InitPanel(UInventoryComponent* InInventoryComponent)
{
	UnbindEvents();
	InventoryComponent = InInventoryComponent;

	if (InventoryComponent)
	{
		InventoryComponent->OnWeaponChanged.AddDynamic(this, &UWeaponPanelWidget::HandleWeaponChanged);
		InventoryComponent->OnBagItemChanged.AddDynamic(this, &UWeaponPanelWidget::HandleBagItemChanged);
	}

	// First fill: show what is already equipped (or empty slots if there is no inventory)
	RefreshAllSlots();
}

void UWeaponPanelWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (PrimarySlot)   PrimarySlot->SetSlotLabel(INVTEXT("1  Primary"));
	if (SecondarySlot) SecondarySlot->SetSlotLabel(INVTEXT("2  Secondary"));
	if (PistolSlot)    PistolSlot->SetSlotLabel(INVTEXT("3  Pistol"));
	if (MeleeSlot)     MeleeSlot->SetSlotLabel(INVTEXT("4  Melee"));
}

void UWeaponPanelWidget::NativeDestruct()
{
	UnbindEvents();
	Super::NativeDestruct();
}

void UWeaponPanelWidget::UnbindEvents()
{
	if (!InventoryComponent) return;

	InventoryComponent->OnWeaponChanged.RemoveDynamic(this, &UWeaponPanelWidget::HandleWeaponChanged);
	InventoryComponent->OnBagItemChanged.RemoveDynamic(this, &UWeaponPanelWidget::HandleBagItemChanged);
}

void UWeaponPanelWidget::HandleWeaponChanged(EWeaponSlot WeaponSlot, ABaseWeapon* NewWeapon)
{
	RefreshSlot(WeaponSlot);
}

void UWeaponPanelWidget::HandleBagItemChanged(int32 SlotId, EInventorySlotChange Change, const FInventoryItem& Item)
{
	// Only ammo changes the guns' "in bag" count
	if (Cast<UAmmoData>(Item.ItemData))
	{
		RefreshAllSlots();
	}
}

void UWeaponPanelWidget::RefreshAllSlots()
{
	RefreshSlot(EWeaponSlot::Primary);
	RefreshSlot(EWeaponSlot::Secondary);
	RefreshSlot(EWeaponSlot::Pistol);
	RefreshSlot(EWeaponSlot::Melee);
}

void UWeaponPanelWidget::RefreshSlot(EWeaponSlot WeaponSlot)
{
	UWeaponSlotWidget* SlotWidget = GetSlotWidget(WeaponSlot);
	if (!SlotWidget) return;

	const ABaseWeapon* Weapon = InventoryComponent ? InventoryComponent->GetWeaponInSlot(WeaponSlot) : nullptr;

	int32 AmmoInBag = 0;
	if (const AGunWeapon* Gun = Cast<AGunWeapon>(Weapon))
	{
		if (const UGunData* GunData = Gun->GetGunData())
		{
			AmmoInBag = InventoryComponent->GetAmmoCountInBag(GunData->AmmoType);
		}
	}

	SlotWidget->SetWeapon(Weapon, AmmoInBag);
}

UWeaponSlotWidget* UWeaponPanelWidget::GetSlotWidget(EWeaponSlot WeaponSlot) const
{
	switch (WeaponSlot)
	{
	case EWeaponSlot::Primary:   return PrimarySlot;
	case EWeaponSlot::Secondary: return SecondarySlot;
	case EWeaponSlot::Pistol:    return PistolSlot;
	case EWeaponSlot::Melee:     return MeleeSlot;
	default:                     return nullptr;
	}
}
