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
#include "Items/Weapon/GunWeapon.h"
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
		PUBGInventoryCharacter->OnItemEndOverlap.AddDynamic(this, &UInventoryComponent::OnItemEndOverlap);
	}	
}

void UInventoryComponent::OnItemOverlap(AActor* OtherActor)
{
	AItemDefinition* Item = Cast<AItemDefinition>(OtherActor);
	if (!IsValid(Item) || Item->GetAttachParentActor() == GetOwner()) return;

	NearbyItems.AddUnique(Item);

	// An item the player just dropped lands next to them: list it, but never auto-pick it straight back up
	if (bAutoPickup && !WasJustDropped(Item) && ShouldAutoPickup(Item))
	{
		AutoPickupItem(Item); // refreshes the nearby list itself
		return;
	}
	RefreshNearbyItems();
}

void UInventoryComponent::OnItemEndOverlap(AActor* OtherActor)
{
	NearbyItems.Remove(Cast<AItemDefinition>(OtherActor));
	RefreshNearbyItems();
}

void UInventoryComponent::PickupItem(AItemDefinition* Item)
{
	if (!IsValid(Item) || Item->GetAttachParentActor() == GetOwner()) return;

	switch (GetItemType(Item))
	{
	case EItemType::Bag:
		OnPlayerOverlapBag(Item);
		break;

	case EItemType::Armor:
		OnPlayerOverlapArmor(Item);
		break;

	case EItemType::Consumable:
		OnPlayerOverlapConsumable(Item);
		break;

	case EItemType::Weapon:
		OnPlayerOverlapWeapon(Item);
		break;

	case EItemType::Ammo:
		OnPlayerOverlapAmmo(Item);
		break;

	default:
		PrintInventoryMessage(FString::Printf(TEXT("%s is not an inventory item type"), *Item->GetName()), FColor::Yellow);
		break;
	}

	// The item is now equipped, destroyed, or left with a lower count
	RefreshNearbyItems();
}

void UInventoryComponent::AutoPickupItem(AItemDefinition* Item)
{
	// Heals: only top the bag up to the item's limit; the rest stays on the ground
	if (const AConsumable* Consumable = Cast<AConsumable>(Item))
	{
		if (UConsumableData* Data = Consumable->ConsumableData)
		{
			const int32 AmountWanted = Data->AutoPickupLimit - GetItemCountInBag(Data);
			if (AmountWanted > 0) StoreItemInBag(Item, Data, AmountWanted);
			RefreshNearbyItems();
			return;
		}
	}
	PickupItem(Item);
}

void UInventoryComponent::PickupClosestItem()
{
	const TArray<AItemDefinition*> Items = GetNearbyItems();
	if (Items.Num() == 0)
	{
		PrintInventoryMessage(TEXT("Nothing to pick up nearby"), FColor::Yellow);
		return;
	}
	PickupItem(Items[0]);
}

bool UInventoryComponent::ShouldAutoPickup(const AItemDefinition* Item) const
{
	if (!IsValid(Item)) return false;

	switch (GetItemType(Item))
	{
	case EItemType::Bag:
		return !HasBag();

	case EItemType::Armor:
	{
		const AProtection* Armor = Cast<AProtection>(Item);
		if (!IsValid(Armor) || !IsValid(Armor->ArmorData)) return false;
		return Armor->ArmorData->ArmorType == EArmorType::Vest ? !HasVest() : !HasHelmet();
	}

	case EItemType::Weapon:
	{
		// Only if the player has nothing in any slot this weapon can use (e.g. no main gun at all)
		const ABaseWeapon* Weapon = Cast<ABaseWeapon>(Item);
		if (!IsValid(Weapon)) return false;
		for (const EWeaponSlot WeaponSlot : Weapon->GetAllowedSlots())
		{
			if (IsValid(GetWeaponInSlot(WeaponSlot))) return false;
		}
		return true;
	}

	case EItemType::Ammo:
	{
		// Ammo for a gun the player has, while the bag has none of it
		const AAmmo* Ammo = Cast<AAmmo>(Item);
		if (!IsValid(Ammo) || !IsValid(Ammo->AmmoData) || !HasBag()) return false;
		const EAmmoType AmmoType = Ammo->AmmoData->AmmoType;
		return HasGunForAmmo(AmmoType) && GetAmmoCountInBag(AmmoType) == 0;
	}

	case EItemType::Consumable:
	{
		// Heals until the bag holds the item's auto-pickup limit (default 5)
		const AConsumable* Consumable = Cast<AConsumable>(Item);
		if (!IsValid(Consumable) || !IsValid(Consumable->ConsumableData) || !HasBag()) return false;
		return GetItemCountInBag(Consumable->ConsumableData) < Consumable->ConsumableData->AutoPickupLimit;
	}

	default:
		return false; // anything else: pick from the list
	}
}

bool UInventoryComponent::HasGunForAmmo(EAmmoType AmmoType) const
{
	if (AmmoType == EAmmoType::None) return false;
	for (const ABaseWeapon* Weapon : { EquippedPrimary, EquippedSecondary, EquippedPistol })
	{
		const AGunWeapon* Gun = Cast<AGunWeapon>(Weapon);
		const UGunData* GunData = Gun ? Gun->GetGunData() : nullptr;
		if (GunData && GunData->AmmoType == AmmoType) return true;
	}
	return false;
}

TArray<AItemDefinition*> UInventoryComponent::GetNearbyItems() const
{
	TArray<AItemDefinition*> Items;
	const AActor* Owner = GetOwner();
	for (const TWeakObjectPtr<AItemDefinition>& WeakItem : NearbyItems)
	{
		AItemDefinition* Item = WeakItem.Get();
		if (IsValid(Item) && !Item->IsActorBeingDestroyed() && Item->GetAttachParentActor() != Owner)
		{
			Items.Add(Item);
		}
	}

	// Closest first
	if (Owner)
	{
		const FVector OwnerLocation = Owner->GetActorLocation();
		Items.Sort([&OwnerLocation](const AItemDefinition& A, const AItemDefinition& B)
		{
			return FVector::DistSquared(A.GetActorLocation(), OwnerLocation) < FVector::DistSquared(B.GetActorLocation(), OwnerLocation);
		});
	}
	return Items;
}

void UInventoryComponent::RefreshNearbyItems()
{
	const AActor* Owner = GetOwner();
	NearbyItems.RemoveAll([Owner](const TWeakObjectPtr<AItemDefinition>& WeakItem)
	{
		const AItemDefinition* Item = WeakItem.Get();
		return !IsValid(Item) || Item->IsActorBeingDestroyed() || Item->GetAttachParentActor() == Owner;
	});
	OnNearbyItemsChanged.Broadcast();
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

	// Bag swap: the contents stay and move into the new bag
	if (IsValid(EquippedBag) && !DropBag(EquippedBag, true)) return;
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

	// If the new bag can carry less than what is inside, the extra items go on the ground
	DropOverflowItems();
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
		MarkAsDropped(Item);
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

bool UInventoryComponent::DropBag(ABag* BagItem, bool bIsSwap)
{
	if (!IsValid(BagItem) || BagItem != EquippedBag) return false;

	// For now the bag can only be dropped when it is empty (a swap moves the items into the new bag)
	if (!bIsSwap && ItemArray.Num() > 0)
	{
		PrintInventoryMessage(FString::Printf(TEXT("Can't drop %s: empty the bag first"), *GetItemDisplayName(BagItem)), FColor::Red);
		return false;
	}

	EquippedBag = nullptr;
	DetachItemFromPlayer(BagItem);
	OnBagChanged.Broadcast(nullptr);
	BroadcastBagWeight();
	PrintInventoryMessage(FString::Printf(TEXT("Dropped: %s"), *GetItemDisplayName(BagItem)), FColor::Cyan);
	return true;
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
	OnInventoryMessage.Broadcast(Message, Color);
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

	EWeaponSlot TargetSlot;
	if (FindFreeWeaponSlot(Weapon, TargetSlot))
	{
		EquipWeapon(Weapon, TargetSlot);
		return;
	}

	// Every fitting slot is full: swap. The old weapon drops, the new one takes its slot (and its place in hand).
	if (!ChooseWeaponSlotToReplace(Weapon, TargetSlot))
	{
		PrintInventoryMessage(FString::Printf(TEXT("Ignored %s: it fits no weapon slot"), *GetItemDisplayName(Weapon)), FColor::Yellow);
		return;
	}

	const bool bWasInHand = bHasWeaponInHand && WeaponInHandSlot == TargetSlot;
	DropWeapon(TargetSlot);
	EquipWeapon(Weapon, TargetSlot);
	if (bWasInHand) SetWeaponInHand(TargetSlot);
}

bool UInventoryComponent::ChooseWeaponSlotToReplace(const ABaseWeapon* Weapon, EWeaponSlot& OutSlot) const
{
	if (!IsValid(Weapon)) return false;

	const TArray<EWeaponSlot> AllowedSlots = Weapon->GetAllowedSlots();
	if (AllowedSlots.Num() == 0) return false;

	if (bHasWeaponInHand && AllowedSlots.Contains(WeaponInHandSlot))
	{
		OutSlot = WeaponInHandSlot;
		return true;
	}

	OutSlot = AllowedSlots.Contains(EWeaponSlot::Primary) ? EWeaponSlot::Primary : AllowedSlots[0];
	return true;
}

void UInventoryComponent::SetWeaponInHand(EWeaponSlot WeaponSlot)
{
	bHasWeaponInHand = IsValid(GetWeaponInSlot(WeaponSlot));
	WeaponInHandSlot = WeaponSlot;
}

void UInventoryComponent::HolsterWeapon()
{
	bHasWeaponInHand = false;
}

ABaseWeapon* UInventoryComponent::GetWeaponInHand() const
{
	return bHasWeaponInHand ? GetWeaponInSlot(WeaponInHandSlot) : nullptr;
}

bool UInventoryComponent::GetWeaponInHandSlot(EWeaponSlot& OutSlot) const
{
	OutSlot = WeaponInHandSlot;
	return bHasWeaponInHand;
}

void UInventoryComponent::EquipWeapon(ABaseWeapon* Weapon, EWeaponSlot WeaponSlot)
{
	if (!IsValid(Weapon) || !IsValid(Weapon->WeaponItemData) || !IsValid(PUBGInventoryCharacter)) return;

	ABaseWeapon*& SlotWeapon = GetWeaponSlotRef(WeaponSlot);
	if (IsValid(SlotWeapon)) return; // slot is taken; drop it first

	SlotWeapon = Weapon;
	AttachItemToSocket(Weapon, GetWeaponSocket(WeaponSlot));
	OnItemPickedUp(Weapon);
	UE_LOG(LogPUBGInventory, Log, TEXT("%s -> %s slot"), *GetItemDisplayName(Weapon),
		*StaticEnum<EWeaponSlot>()->GetNameStringByValue(static_cast<int64>(WeaponSlot)));
	OnWeaponChanged.Broadcast(WeaponSlot, Weapon);
}

void UInventoryComponent::DropWeapon(EWeaponSlot WeaponSlot)
{
	ABaseWeapon*& SlotWeapon = GetWeaponSlotRef(WeaponSlot);
	ABaseWeapon* Weapon = SlotWeapon;
	if (!IsValid(Weapon)) return;

	SlotWeapon = nullptr;
	if (bHasWeaponInHand && WeaponInHandSlot == WeaponSlot) bHasWeaponInHand = false;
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

int32 UInventoryComponent::GetItemCountInBag(const UCoreItemData* ItemData) const
{
	int32 Total = 0;
	for (const FInventoryItem& BagSlot : ItemArray)
	{
		if (BagSlot.ItemData == ItemData) Total += BagSlot.Count;
	}
	return Total;
}

void UInventoryComponent::StoreItemInBag(AItemDefinition* WorldItem, UCoreItemData* ItemData, int32 MaxAmount)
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

	// MaxAmount > 0 limits how many are taken (auto-pickup of heals); the rest stays on the ground
	const int32 AmountWanted = MaxAmount > 0 ? FMath::Min(MaxAmount, AmountOnGround) : AmountOnGround;
	const int32 AmountToStore = GetAmountThatFits(ItemData, AmountWanted);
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

int32 UInventoryComponent::FindBagSlotIndex(int32 SlotId) const
{
	return ItemArray.IndexOfByPredicate([SlotId](const FInventoryItem& Slot) { return Slot.SlotId == SlotId; });
}

int32 UInventoryComponent::RemoveFromBagSlot(int32 SlotId, int32 Amount)
{
	const int32 SlotIndex = FindBagSlotIndex(SlotId);
	if (SlotIndex == INDEX_NONE || Amount <= 0) return 0;

	FInventoryItem& Slot = ItemArray[SlotIndex];
	const int32 AmountRemoved = FMath::Min(Amount, Slot.Count);
	Slot.Count -= AmountRemoved;

	if (Slot.Count > 0)
	{
		OnBagItemChanged.Broadcast(SlotId, EInventorySlotChange::Updated, Slot);
	}
	else
	{
		// Copy before removing: the event gets the slot as it was, with Count 0
		const FInventoryItem RemovedSlot = Slot;
		ItemArray.RemoveAt(SlotIndex);
		OnBagItemChanged.Broadcast(SlotId, EInventorySlotChange::Removed, RemovedSlot);
	}

	BroadcastBagWeight();
	return AmountRemoved;
}

int32 UInventoryComponent::RemoveItemFromBag(UCoreItemData* ItemData, int32 Amount)
{
	if (!IsValid(ItemData) || Amount <= 0) return 0;

	// Take from the last slot first, so the fuller (older) stacks stay
	int32 AmountLeft = Amount;
	for (int32 Index = ItemArray.Num() - 1; Index >= 0 && AmountLeft > 0; --Index)
	{
		if (ItemArray[Index].ItemData != ItemData) continue;
		AmountLeft -= RemoveFromBagSlot(ItemArray[Index].SlotId, AmountLeft);
	}
	return Amount - AmountLeft;
}

bool UInventoryComponent::DropItemFromBag(int32 SlotId, int32 Amount)
{
	const int32 SlotIndex = FindBagSlotIndex(SlotId);
	if (SlotIndex == INDEX_NONE) return false;

	// Copy: the slot may be removed from the array below
	const FInventoryItem Slot = ItemArray[SlotIndex];
	const int32 AmountToDrop = (Amount <= 0) ? Slot.Count : FMath::Min(Amount, Slot.Count);
	if (AmountToDrop <= 0) return false;

	// Spawn first: if that fails the items stay in the bag
	AItemDefinition* DroppedItem = SpawnDroppedItem(Slot.ItemData, AmountToDrop);
	if (!IsValid(DroppedItem)) return false;

	RemoveFromBagSlot(SlotId, AmountToDrop);
	PrintInventoryMessage(FString::Printf(TEXT("Dropped: %s x%d (bag %.2f / %.2f)"), *GetItemDisplayName(DroppedItem),
		AmountToDrop, GetCurrentBagWeight(), GetMaxBagWeight()), FColor::Cyan);
	return true;
}

bool UInventoryComponent::UseItemFromBag(int32 SlotId)
{
	const int32 SlotIndex = FindBagSlotIndex(SlotId);
	if (SlotIndex == INDEX_NONE) return false;

	UCoreItemData* ItemData = ItemArray[SlotIndex].ItemData;
	if (!IsValid(ItemData) || !ItemData->CanBeUsed()) return false;

	// The data class does the work; one item is removed only if it was used up
	if (!ItemData->UseItem(this)) return false;
	RemoveFromBagSlot(SlotId, 1);
	return true;
}

bool UInventoryComponent::GetBagSlot(int32 SlotId, FInventoryItem& OutSlot) const
{
	const int32 SlotIndex = FindBagSlotIndex(SlotId);
	if (SlotIndex == INDEX_NONE) return false;
	OutSlot = ItemArray[SlotIndex];
	return true;
}

void UInventoryComponent::DropOverflowItems()
{
	// Last slot first: the items picked up most recently are dropped first
	for (int32 Index = ItemArray.Num() - 1; Index >= 0; --Index)
	{
		const float Overweight = GetCurrentBagWeight() - GetMaxBagWeight();
		if (Overweight <= KINDA_SMALL_NUMBER) return;

		const FInventoryItem& Slot = ItemArray[Index];
		if (!IsValid(Slot.ItemData) || Slot.ItemData->ItemWeight <= 0.f) continue; // weightless items always fit

		// Drop only as many as needed to get back under the limit
		const int32 AmountNeeded = FMath::CeilToInt32((Overweight - KINDA_SMALL_NUMBER) / Slot.ItemData->ItemWeight);
		DropItemFromBag(Slot.SlotId, FMath::Min(AmountNeeded, Slot.Count));
	}

	if (GetCurrentBagWeight() - GetMaxBagWeight() > KINDA_SMALL_NUMBER)
	{
		PrintInventoryMessage(FString::Printf(TEXT("Bag is still over capacity (%.2f / %.2f): some items could not be dropped"),
			GetCurrentBagWeight(), GetMaxBagWeight()), FColor::Red);
	}
}

AItemDefinition* UInventoryComponent::SpawnDroppedItem(UCoreItemData* ItemData, int32 Count)
{
	if (!IsValid(ItemData) || Count <= 0 || !IsValid(PUBGInventoryCharacter) || !GetWorld()) return nullptr;

	const FString ItemName = ItemData->ItemName.IsEmpty() ? ItemData->GetName() : ItemData->ItemName.ToString();
	if (!ItemData->WorldItemClass)
	{
		PrintInventoryMessage(FString::Printf(TEXT("Can't drop %s: its data asset has no World Item Class"), *ItemName), FColor::Red);
		return nullptr;
	}

	// Spawn in front of the player; DetachItemFromPlayer then puts it on the ground
	const FTransform SpawnTransform(FRotator(0.f, PUBGInventoryCharacter->GetActorRotation().Yaw, 0.f),
		PUBGInventoryCharacter->GetActorLocation() + PUBGInventoryCharacter->GetActorForwardVector() * DropDistance);

	// Deferred: data, count and the "just dropped" mark are set before the item can overlap the player
	AItemDefinition* Item = GetWorld()->SpawnActorDeferred<AItemDefinition>(ItemData->WorldItemClass, SpawnTransform,
		nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!IsValid(Item)) return nullptr;

	if (!Item->SetItemData(ItemData))
	{
		PrintInventoryMessage(FString::Printf(TEXT("Can't drop %s: World Item Class %s does not accept this data"),
			*ItemName, *ItemData->WorldItemClass->GetName()), FColor::Red);
		Item->Destroy();
		return nullptr;
	}
	Item->CurrentItemCount = Count;
	MarkAsDropped(Item);
	Item->FinishSpawning(SpawnTransform);

	DetachItemFromPlayer(Item);
	return Item;
}

void UInventoryComponent::MarkAsDropped(AItemDefinition* Item)
{
	if (!IsValid(Item) || !GetWorld()) return;

	// Forget items that are gone or whose delay is over
	const double Now = GetWorld()->GetTimeSeconds();
	for (auto It = RecentlyDroppedItems.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || Now - It.Value() > PickupDelayAfterDrop) It.RemoveCurrent();
	}
	RecentlyDroppedItems.Add(Item, Now);
}

bool UInventoryComponent::WasJustDropped(const AItemDefinition* Item) const
{
	if (!IsValid(Item) || !GetWorld()) return false;
	const double* DropTime = RecentlyDroppedItems.Find(const_cast<AItemDefinition*>(Item));
	return DropTime && GetWorld()->GetTimeSeconds() - *DropTime <= PickupDelayAfterDrop;
}
