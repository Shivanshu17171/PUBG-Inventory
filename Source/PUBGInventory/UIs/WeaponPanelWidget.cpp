// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/WeaponPanelWidget.h"
#include "UIs/WeaponSlotWidget.h"
#include "Items/Weapon/BaseWeapon.h"
#include "Items/Weapon/GunWeapon.h"
#include "ItemData/GunData.h"
#include "ItemData/AmmoData.h"
#include "Blueprint/DragDropOperation.h"

void UWeaponPanelWidget::InitPanel(UInventoryComponent* InInventoryComponent)
{
	UnbindEvents();
	InventoryComponent = InInventoryComponent;

	if (InventoryComponent)
	{
		InventoryComponent->OnWeaponChanged.AddDynamic(this, &UWeaponPanelWidget::HandleWeaponChanged);
		InventoryComponent->OnBagItemChanged.AddDynamic(this, &UWeaponPanelWidget::HandleBagItemChanged);
	}

	// Drop from the inventory screen (right-click > Drop, or drag out of the panel)
	if (InventoryComponent)
	{
		TWeakObjectPtr<UInventoryComponent> WeakInventory = InventoryComponent;
		for (const EWeaponSlot WeaponSlot : { EWeaponSlot::Primary, EWeaponSlot::Secondary, EWeaponSlot::Pistol, EWeaponSlot::Melee })
		{
			if (UWeaponSlotWidget* SlotWidget = GetSlotWidget(WeaponSlot))
			{
				SlotWidget->SetDropAction(FSimpleDelegate::CreateWeakLambda(this, [WeakInventory, WeaponSlot]()
				{
					if (WeakInventory.IsValid()) WeakInventory->DropEquippedItem(WeakInventory->GetWeaponInSlot(WeaponSlot));
				}));
			}
		}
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

bool UWeaponPanelWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	if (InOperation && InOperation->Tag == UInventorySlotWidget::EquipmentDragTag.ToString())
	{
		if (UInventorySlotWidget* SlotWidget = Cast<UInventorySlotWidget>(InOperation->Payload)) SlotWidget->EndSlotDrag();
		return true;
	}
	return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
}
