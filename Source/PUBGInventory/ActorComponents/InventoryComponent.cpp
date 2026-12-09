// Fill out your copyright notice in the Description page of Project Settings.

#include "PUBGInventoryCharacter.h"
#include "ItemDefinition/ItemDefinition.h"
#include "Items/Bag.h"
#include "ItemData/PBagData.h"
#include "Items/Protection.h"
#include "ItemData/PProtectionItemData.h"
#include "Items/Consumable.h"
#include "ItemData/ConsumableData.h"
#include "Items/Ammo.h"
#include "ItemData/AmmoData.h"
#include "Items/Weapon/BaseWeapon.h"
#include "ActorComponents/InventoryComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "PUBGInventory.h"

namespace
{
	/** Armor swap rule: higher level wins; on equal level, higher durability wins. */
	bool ShouldReplaceArmor(const AProtection* EquippedArmor, const AProtection* NewArmor)
	{
		if (!IsValid(EquippedArmor) || !IsValid(EquippedArmor->ArmorData)) return true;

		const int32 EquippedLevel = EquippedArmor->ArmorData->Level;
		const int32 NewLevel = NewArmor->ArmorData->Level;
		if (NewLevel != EquippedLevel) return NewLevel > EquippedLevel;

		return NewArmor->ArmorUpdateData.CurrentShieldMultiplier > EquippedArmor->ArmorUpdateData.CurrentShieldMultiplier;
	}
}

UInventoryComponent::UInventoryComponent()
{	
	PrimaryComponentTick.bCanEverTick = false;
}

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	PUBGInventoryCharacter = Cast<APUBGInventoryCharacter>(GetOwner());

	if (PUBGInventoryCharacter)
	{
		PUBGInventoryCharacter->OnItemOverlap.AddDynamic(this, &UInventoryComponent::OnItemOverlap);
	}	
}

void UInventoryComponent::OnItemOverlap(AActor* OtherActor)
{
	AItemDefinition* OverlappedActor = Cast<AItemDefinition>(OtherActor);
	if (IsValid(OverlappedActor))
	{
		switch (GetItemType(OverlappedActor))
		{
		case EItemType::Bag:
			OnPlayerOverlapBag(OverlappedActor);
			break;
				
		case EItemType::Armor:
			OnPlayerOverlapArmor(OverlappedActor);
			break;

		
		case EItemType::Consumable:
			OnPlayerOverlapConsumable(OverlappedActor);
			break;

		case EItemType::Weapon:
			OnPlayerOverlapWeapon(OverlappedActor);
			break;

		case EItemType::Ammo:
			OnPlayerOverlapAmmo(OverlappedActor);
			break;

		default:
			PrintInventoryMessage(FString::Printf(TEXT("%s is not an inventory item type"), *OverlappedActor->GetName()), FColor::Yellow);
			break;
		}
	}
}

bool UInventoryComponent::HasBag() const
{
	return IsValid(EquippedBag);
}

bool UInventoryComponent::HasVest() const
{
	return IsValid(EquippedVest);
}

bool UInventoryComponent::HasHelmet() const
{
	return IsValid(EquippedHelmet);
}

EItemType UInventoryComponent::GetItemType(const AItemDefinition* Item) const
{
	if (Cast<ABag>(Item))         return EItemType::Bag;
	if (Cast<AProtection>(Item))  return EItemType::Armor;
	if (Cast<AConsumable>(Item))  return EItemType::Consumable;
	if (Cast<ABaseWeapon>(Item))  return EItemType::Weapon;
	if (Cast<AAmmo>(Item))        return EItemType::Ammo;
	return EItemType::None;
}

void UInventoryComponent::OnPlayerOverlapBag(AItemDefinition* BagItem)
{
	ABag* Bag = Cast<ABag>(BagItem);

	if (!IsValid(Bag) || Bag == EquippedBag) return;
	if (!IsValid(Bag->BagData))
	{
		PrintInventoryMessage(FString::Printf(TEXT("%s has no Bag Data"), *Bag->GetName()), FColor::Red);
		return;
	}

	// Only a higher level bag replaces the equipped one
	if (IsValid(EquippedBag) && IsValid(EquippedBag->BagData) && Bag->BagData->Level <= EquippedBag->BagData->Level)
	{
		PrintInventoryMessage(FString::Printf(TEXT("Ignored %s: equipped %s is the same or a higher level"),
			*GetItemDisplayName(Bag), *GetItemDisplayName(EquippedBag)), FColor::Yellow);
		return;
	}

	if (IsValid(EquippedBag)) DropBag(EquippedBag);
	OnPlayerPickupBag(Bag);
}

void UInventoryComponent::OnPlayerPickupBag(ABag* BagItem)
{
	if (!IsValid(BagItem) || !IsValid(BagItem->BagData) || BagItem == EquippedBag) return;
	EquippedBag = BagItem;
	AttachItemToSocket(BagItem, BagSocket);
	OnItemPickedUp(BagItem);
	OnBagChanged.Broadcast(EquippedBag);
	BroadcastBagWeight();

}

void UInventoryComponent::AttachItemToSocket(AItemDefinition* Item, FName SocketName)
{
	if (IsValid(PUBGInventoryCharacter) && IsValid(Item) && IsValid(Item->Mesh))
	{
		if (IsValid(Item->CollisionBox)) Item->CollisionBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Item->AttachToComponent(PUBGInventoryCharacter->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
	}
}

void UInventoryComponent::DetachItemFromPlayer(AItemDefinition* Item)
{
	if (IsValid(PUBGInventoryCharacter) && IsValid(Item))
	{
		Item->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

		// Start in front of the player and trace down to find the ground
		const FVector TraceStart = PUBGInventoryCharacter->GetActorLocation() + PUBGInventoryCharacter->GetActorForwardVector() * DropDistance;
		const FVector TraceEnd = TraceStart - FVector(0.f, 0.f, DropTraceDepth);

		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ItemDropTrace), false);
		QueryParams.AddIgnoredActor(PUBGInventoryCharacter);
		QueryParams.AddIgnoredActor(Item);

		FHitResult Hit;
		const bool bFoundGround = GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams);

		// Keep only the player's facing direction so the item lies flat
		Item->SetActorRotation(FRotator(0.f, PUBGInventoryCharacter->GetActorRotation().Yaw, 0.f));
		Item->SetActorLocation(bFoundGround ? Hit.ImpactPoint : TraceStart);

		// Lift the item so the bottom of its mesh sits on the ground, whatever the mesh pivot is
		if (bFoundGround && IsValid(Item->Mesh))
		{
			const FVector::FReal MeshBottomZ = Item->Mesh->Bounds.GetBox().Min.Z;
			Item->AddActorWorldOffset(FVector(0.f, 0.f, Hit.ImpactPoint.Z - MeshBottomZ));
		}

		if (IsValid(Item->CollisionBox)) Item->CollisionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
}

void UInventoryComponent::DropBag(ABag* BagItem)
{
	if (!IsValid(BagItem) || BagItem != EquippedBag) return;
	EquippedBag = nullptr;
	DetachItemFromPlayer(BagItem);
	OnBagChanged.Broadcast(nullptr);
	BroadcastBagWeight();
	PrintInventoryMessage(FString::Printf(TEXT("Dropped: %s"), *GetItemDisplayName(BagItem)), FColor::Cyan);
}

void UInventoryComponent::OnPlayerOverlapArmor(AItemDefinition* ArmorItem)
{
	AProtection* ProtectionItem = Cast<AProtection>(ArmorItem);
	if (!IsValid(ProtectionItem)) return;
	if (!IsValid(ProtectionItem->ArmorData))
	{
		PrintInventoryMessage(FString::Printf(TEXT("%s has no Armor Data"), *ProtectionItem->GetName()), FColor::Red);
		return;
	}
	switch (ProtectionItem->ArmorData->ArmorType)
	{
	case EArmorType::Vest:
		OnPlayerOverlapBodyArmor(ProtectionItem);
		break;
	case EArmorType::Helmet:
		OnPlayerOverlapHeadArmor(ProtectionItem);
		break;
	default:
		break;
	}
	
	
}

void UInventoryComponent::OnPlayerOverlapBodyArmor(AProtection* ArmorItem)
{
	if (!IsValid(ArmorItem) || !IsValid(ArmorItem->ArmorData) || ArmorItem == EquippedVest) return;
	if (!ShouldReplaceArmor(EquippedVest, ArmorItem))
	{
		PrintInventoryMessage(FString::Printf(TEXT("Ignored %s: equipped %s is better"),
			*GetItemDisplayName(ArmorItem), *GetItemDisplayName(EquippedVest)), FColor::Yellow);
		return;
	}
	if (IsValid(EquippedVest)) DropVest(EquippedVest);
	OnPickupVest(ArmorItem);
}

void UInventoryComponent::OnPlayerOverlapHeadArmor(AProtection* ArmorItem)
{
	if (!IsValid(ArmorItem) || !IsValid(ArmorItem->ArmorData) || ArmorItem == EquippedHelmet) return;
	if (!ShouldReplaceArmor(EquippedHelmet, ArmorItem))
	{
		PrintInventoryMessage(FString::Printf(TEXT("Ignored %s: equipped %s is better"),
			*GetItemDisplayName(ArmorItem), *GetItemDisplayName(EquippedHelmet)), FColor::Yellow);
		return;
	}
	if (IsValid(EquippedHelmet)) DropHelmet(EquippedHelmet);
	OnPickupHelmet(ArmorItem);
}

void UInventoryComponent::OnItemPickedUp(AItemDefinition* Item)
{
	if (!IsValid(Item)) return;
	PrintInventoryMessage(FString::Printf(TEXT("Picked up: %s"), *GetItemDisplayName(Item)), FColor::Green);
}

FString UInventoryComponent::GetItemDisplayName(const AItemDefinition* Item) const
{
	if (!IsValid(Item)) return TEXT("None");

	// Use the name from the item's data asset; fall back to the actor name if it is empty
	const UCoreItemData* ItemData = Item->GetItemData();
	const FString ItemName = IsValid(ItemData) ? ItemData->ItemName.ToString() : FString();
	return ItemName.IsEmpty() ? Item->GetName() : ItemName;
}

void UInventoryComponent::PrintInventoryMessage(const FString& Message, const FColor& Color) const
{
	UE_LOG(LogPUBGInventory, Log, TEXT("%s"), *Message);
	if (bShowDebugMessages && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 4.f, Color, Message);
	}
}

void UInventoryComponent::OnPickupVest(AProtection* ArmorItem)
{
	if (!IsValid(ArmorItem) || !IsValid(ArmorItem->ArmorData) || !IsValid(PUBGInventoryCharacter)) return;
	EquippedVest = ArmorItem;
	AttachItemToSocket(ArmorItem, VestSocket);
	OnItemPickedUp(ArmorItem);
	OnVestChanged.Broadcast(EquippedVest);
}

void UInventoryComponent::OnPickupHelmet(AProtection* ArmorItem)
{
	if (!IsValid(ArmorItem) || !IsValid(ArmorItem->ArmorData) || !IsValid(PUBGInventoryCharacter)) return;
	EquippedHelmet = ArmorItem;
	AttachItemToSocket(ArmorItem, HelmetSocket);
	OnItemPickedUp(ArmorItem);
	OnHelmetChanged.Broadcast(EquippedHelmet);
}

void UInventoryComponent::DropVest(AProtection* ArmorItem)
{
	if (!IsValid(ArmorItem) || ArmorItem != EquippedVest) return;
	EquippedVest = nullptr;
	DetachItemFromPlayer(ArmorItem);
	OnVestChanged.Broadcast(nullptr);
	PrintInventoryMessage(FString::Printf(TEXT("Dropped: %s"), *GetItemDisplayName(ArmorItem)), FColor::Cyan);
}

void UInventoryComponent::DropHelmet(AProtection* ArmorItem)
{
	if (!IsValid(ArmorItem) || ArmorItem != EquippedHelmet) return;
	EquippedHelmet = nullptr;
	DetachItemFromPlayer(ArmorItem);
	OnHelmetChanged.Broadcast(nullptr);
	PrintInventoryMessage(FString::Printf(TEXT("Dropped: %s"), *GetItemDisplayName(ArmorItem)), FColor::Cyan);
}

void UInventoryComponent::OnPlayerOverlapWeapon(AItemDefinition* WeaponItem)
{
	ABaseWeapon* Weapon = Cast<ABaseWeapon>(WeaponItem);
	if (!IsValid(Weapon) || IsWeaponEquipped(Weapon)) return;
	if (!IsValid(Weapon->WeaponItemData))
	{
		PrintInventoryMessage(FString::Printf(TEXT("%s has no Weapon Data"), *Weapon->GetName()), FColor::Red);
		return;
	}

	// No auto-swap on overlap: if every fitting slot is full, the weapon stays on the ground
	EWeaponSlot FreeSlot;
	if (!FindFreeWeaponSlot(Weapon, FreeSlot))
	{
		PrintInventoryMessage(FString::Printf(TEXT("Ignored %s: no free weapon slot"), *GetItemDisplayName(Weapon)), FColor::Yellow);
		return;
	}
	EquipWeapon(Weapon, FreeSlot);
}

void UInventoryComponent::EquipWeapon(ABaseWeapon* Weapon, EWeaponSlot WeaponSlot)
{
	if (!IsValid(Weapon) || !IsValid(Weapon->WeaponItemData) || !IsValid(PUBGInventoryCharacter)) return;

	ABaseWeapon*& SlotWeapon = GetWeaponSlotRef(WeaponSlot);
	if (IsValid(SlotWeapon)) return; // slot is taken; drop it first

	SlotWeapon = Weapon;
	AttachItemToSocket(Weapon, GetWeaponSocket(WeaponSlot));
	OnItemPickedUp(Weapon);
	PrintInventoryMessage(FString::Printf(TEXT("%s -> %s slot"), *GetItemDisplayName(Weapon),
		*StaticEnum<EWeaponSlot>()->GetNameStringByValue(static_cast<int64>(WeaponSlot))), FColor::Green);
	OnWeaponChanged.Broadcast(WeaponSlot, Weapon);
}

void UInventoryComponent::DropWeapon(EWeaponSlot WeaponSlot)
{
	ABaseWeapon*& SlotWeapon = GetWeaponSlotRef(WeaponSlot);
	ABaseWeapon* Weapon = SlotWeapon;
	if (!IsValid(Weapon)) return;

	SlotWeapon = nullptr;
	DetachItemFromPlayer(Weapon);
	OnWeaponChanged.Broadcast(WeaponSlot, nullptr);
	PrintInventoryMessage(FString::Printf(TEXT("Dropped: %s"), *GetItemDisplayName(Weapon)), FColor::Cyan);
}

ABaseWeapon* UInventoryComponent::GetWeaponInSlot(EWeaponSlot WeaponSlot) const
{
	switch (WeaponSlot)
	{
	case EWeaponSlot::Primary:   return EquippedPrimary;
	case EWeaponSlot::Secondary: return EquippedSecondary;
	case EWeaponSlot::Pistol:    return EquippedPistol;
	case EWeaponSlot::Melee:     return EquippedMelee;
	default:                     return nullptr;
	}
}

ABaseWeapon*& UInventoryComponent::GetWeaponSlotRef(EWeaponSlot WeaponSlot)
{
	switch (WeaponSlot)
	{
	case EWeaponSlot::Secondary: return EquippedSecondary;
	case EWeaponSlot::Pistol:    return EquippedPistol;
	case EWeaponSlot::Melee:     return EquippedMelee;
	case EWeaponSlot::Primary:
	default:                     return EquippedPrimary;
	}
}

FName UInventoryComponent::GetWeaponSocket(EWeaponSlot WeaponSlot) const
{
	switch (WeaponSlot)
	{
	case EWeaponSlot::Primary:   return PrimaryWeaponSocket;
	case EWeaponSlot::Secondary: return SecondaryWeaponSocket;
	case EWeaponSlot::Pistol:    return PistolSocket;
	case EWeaponSlot::Melee:     return MeleeSocket;
	default:                     return NAME_None;
	}
}

bool UInventoryComponent::FindFreeWeaponSlot(const ABaseWeapon* Weapon, EWeaponSlot& OutSlot) const
{
	if (!IsValid(Weapon)) return false;

	// The weapon's class decides which slots it can use (e.g. pistol -> Pistol slot only)
	for (const EWeaponSlot WeaponSlot : Weapon->GetAllowedSlots())
	{
		if (!IsValid(GetWeaponInSlot(WeaponSlot)))
		{
			OutSlot = WeaponSlot;
			return true;
		}
	}
	return false;
}

bool UInventoryComponent::IsWeaponEquipped(const ABaseWeapon* Weapon) const
{
	return IsValid(Weapon) && (Weapon == EquippedPrimary || Weapon == EquippedSecondary
		|| Weapon == EquippedPistol || Weapon == EquippedMelee);
}

void UInventoryComponent::OnPlayerOverlapConsumable(AItemDefinition* ConsumableItem)
{
	AConsumable* Consumable = Cast<AConsumable>(ConsumableItem);
	if (!IsValid(Consumable)) return;
	if (!IsValid(Consumable->ConsumableData))
	{
		PrintInventoryMessage(FString::Printf(TEXT("%s has no Consumable Data"), *Consumable->GetName()), FColor::Red);
		return;
	}

	// All consumables are stored the same way; each item type gets its own slot
	StoreItemInBag(Consumable, Consumable->ConsumableData);
}

void UInventoryComponent::OnPlayerOverlapAmmo(AItemDefinition* AmmoItem)
{
	AAmmo* Ammo = Cast<AAmmo>(AmmoItem);
	if (!IsValid(Ammo)) return;
	if (!IsValid(Ammo->AmmoData))
	{
		PrintInventoryMessage(FString::Printf(TEXT("%s has no Ammo Data"), *Ammo->GetName()), FColor::Red);
		return;
	}

	// Ammo is stored like consumables: needs a bag, takes what fits, leaves the rest
	StoreItemInBag(Ammo, Ammo->AmmoData);
}

void UInventoryComponent::StoreItemInBag(AItemDefinition* WorldItem, UCoreItemData* ItemData)
{
	if (!IsValid(WorldItem) || !IsValid(ItemData)) return;
	const FString ItemName = GetItemDisplayName(WorldItem);

	if (!HasBag())
	{
		PrintInventoryMessage(FString::Printf(TEXT("No bag: can't pick up %s"), *ItemName), FColor::Red);
		return;
	}

	const int32 AmountOnGround = WorldItem->CurrentItemCount;
	if (AmountOnGround <= 0)
	{
		PrintInventoryMessage(FString::Printf(TEXT("%s is empty (Current Item Count is %d)"), *ItemName, AmountOnGround), FColor::Red);
		return;
	}

	const int32 AmountToStore = GetAmountThatFits(ItemData, AmountOnGround);
	if (AmountToStore <= 0)
	{
		PrintInventoryMessage(FString::Printf(TEXT("Bag full: no space for %s (needs %.2f, free %.2f)"), *ItemName,
			ItemData->ItemWeight, GetMaxBagWeight() - GetCurrentBagWeight()), FColor::Red);
		return;
	}

	AddToItemArray(ItemData, AmountToStore);
	BroadcastBagWeight();

	const float CurrentWeight = GetCurrentBagWeight();
	const float MaxWeight = GetMaxBagWeight();

	// Leave what did not fit on the ground, otherwise remove the world actor
	const int32 AmountLeft = AmountOnGround - AmountToStore;
	if (AmountLeft > 0)
	{
		PrintInventoryMessage(FString::Printf(TEXT("Picked up %d of %d %s, %d left on the ground (bag %.2f / %.2f)"),
			AmountToStore, AmountOnGround, *ItemName, AmountLeft, CurrentWeight, MaxWeight), FColor::Orange);
		WorldItem->CurrentItemCount = AmountLeft;
	}
	else
	{
		PrintInventoryMessage(FString::Printf(TEXT("Stored %s x%d (bag %.2f / %.2f)"),
			*ItemName, AmountToStore, CurrentWeight, MaxWeight), FColor::Green);
		WorldItem->Destroy();
	}
}

int32 UInventoryComponent::GetAmountThatFits(const UCoreItemData* ItemData, int32 Amount) const
{
	if (!IsValid(ItemData) || !HasBag() || Amount <= 0) return 0;

	// Weightless items always fit
	if (ItemData->ItemWeight <= 0.f) return Amount;

	const float FreeSpace = GetMaxBagWeight() - GetCurrentBagWeight();
	if (FreeSpace <= 0.f) return 0;

	// Small tolerance so decimal weights like 0.1 x 10 still fit exactly
	const int32 AmountThatFits = FMath::FloorToInt32((FreeSpace + KINDA_SMALL_NUMBER) / ItemData->ItemWeight);
	return FMath::Clamp(AmountThatFits, 0, Amount);
}

float UInventoryComponent::GetMaxBagWeight() const
{
	return (IsValid(EquippedBag) && IsValid(EquippedBag->BagData)) ? EquippedBag->BagData->WeightThisBagCanCarry : 0.f;
}

float UInventoryComponent::GetCurrentBagWeight() const
{
	float TotalWeight = 0.f;
	for (const FInventoryItem& Slot : ItemArray)
	{
		if (IsValid(Slot.ItemData)) TotalWeight += Slot.ItemData->ItemWeight * Slot.Count;
	}
	return TotalWeight;
}

int32 UInventoryComponent::GetAmmoCountInBag(EAmmoType AmmoType) const
{
	if (AmmoType == EAmmoType::None) return 0;

	int32 Total = 0;
	for (const FInventoryItem& Slot : ItemArray)
	{
		const UAmmoData* AmmoData = Cast<UAmmoData>(Slot.ItemData);
		if (AmmoData && AmmoData->AmmoType == AmmoType) Total += Slot.Count;
	}
	return Total;
}

void UInventoryComponent::AddToItemArray(UCoreItemData* ItemData, int32 Amount)
{
	if (!IsValid(ItemData) || Amount <= 0) return;

	// Non-stackable items always take one slot each. Stackable: 0 stack size = no limit.
	const int32 MaxPerSlot = !ItemData->bItemIsStackable ? 1
		: (ItemData->ItemStackSize > 0 ? ItemData->ItemStackSize : MAX_int32);

	int32 AmountLeft = Amount;

	// First fill existing slots of this item up to the stack size
	if (ItemData->bItemIsStackable)
	{
		for (FInventoryItem& Slot : ItemArray)
		{
			if (AmountLeft <= 0) break;
			if (Slot.ItemData != ItemData || Slot.Count >= MaxPerSlot) continue;

			const int32 AmountToAdd = FMath::Min(AmountLeft, MaxPerSlot - Slot.Count);
			Slot.Count += AmountToAdd;
			AmountLeft -= AmountToAdd;
			OnBagItemChanged.Broadcast(Slot.SlotId, EInventorySlotChange::Updated, Slot);
		}
	}

	// Put the rest into new slots
	while (AmountLeft > 0)
	{
		FInventoryItem NewSlot;
		NewSlot.SlotId = NextSlotId++;
		NewSlot.ItemData = ItemData;
		NewSlot.Count = FMath::Min(AmountLeft, MaxPerSlot);
		ItemArray.Add(NewSlot);
		AmountLeft -= NewSlot.Count;
		OnBagItemChanged.Broadcast(NewSlot.SlotId, EInventorySlotChange::Added, NewSlot);
	}
}

void UInventoryComponent::BroadcastBagWeight()
{
	OnBagWeightChanged.Broadcast(GetCurrentBagWeight(), GetMaxBagWeight());
}
