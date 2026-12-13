// Fill out your copyright notice in the Description page of Project Settings.

#include "PUBGInventoryCharacter.h"
#include "ItemDefinition/ItemDefinition.h"
#include "Items/Bag.h"
#include "ItemData/PBagData.h"
#include "Items/Protection.h"
#include "ItemData/PProtectionItemData.h"
#include "Items/Consumable.h"
#include "ItemData/ConsumableData.h"
#include "ItemData/PInstantHealData.h"
#include "ItemData/PSlowHealData.h"
#include "Items/Ammo.h"
#include "ItemData/AmmoData.h"
#include "Items/Throwable.h"
#include "ItemData/ThrowableData.h"
#include "Items/ThrownProjectile.h"
#include "ItemData/PProtectionItemData.h"
#include "Items/Weapon/BaseWeapon.h"
#include "Items/Weapon/GunWeapon.h"
#include "ActorComponents/InventoryComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "GameFramework/Controller.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "PUBGInventory.h"
#include "UIs/InventoryUISettings.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"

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

	// Crosshair targeting (a timer, not a tick: a few checks a second are enough)
	GetWorld()->GetTimerManager().SetTimer(AimTimer, this, &UInventoryComponent::UpdateTargetedItem, AimUpdateInterval, true);
}

void UInventoryComponent::UpdateTargetedItem()
{
	AItemDefinition* NewTarget = nullptr;

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	AController* Controller = OwnerPawn ? OwnerPawn->GetController() : nullptr;
	if (Controller && Controller->IsLocalPlayerController())
	{
		// From the camera along the crosshair, far enough to pass the player (third person camera behind them)
		FVector ViewLocation;
		FRotator ViewRotation;
		Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
		const FVector OwnerLocation = OwnerPawn->GetActorLocation();
		const float TraceLength = FVector::Dist(ViewLocation, OwnerLocation) + AimPickupReach;
		const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * TraceLength;

		FCollisionQueryParams Params(SCENE_QUERY_STAT(ItemAimTrace), false, OwnerPawn);
		TArray<FHitResult> Hits;
		GetWorld()->SweepMultiByChannel(Hits, ViewLocation, TraceEnd, FQuat::Identity, ECC_Visibility,
			FCollisionShape::MakeSphere(AimTraceRadius), Params);

		// Hits come nearest first; items only overlap, walls and floors block (the last hit)
		for (const FHitResult& Hit : Hits)
		{
			AItemDefinition* Item = Cast<AItemDefinition>(Hit.GetActor());
			if (IsValid(Item) && !Item->IsActorBeingDestroyed() && !Item->GetAttachParentActor()
				&& FVector::Dist(Item->GetActorLocation(), OwnerLocation) <= AimPickupReach)
			{
				NewTarget = Item;
				break;
			}
			if (Hit.bBlockingHit) break;
		}
	}

	if (NewTarget != TargetedItem.Get())
	{
		TargetedItem = NewTarget;
		OnTargetedItemChanged.Broadcast(NewTarget);
		OnNearbyItemsChanged.Broadcast(); // the aimed item is shown (and highlighted) in the nearby list
	}
}

void UInventoryComponent::PickupItemManually(AItemDefinition* Item)
{
	bManualPickup = true;
	PickupItem(Item);
	bManualPickup = false;
}

void UInventoryComponent::PickupAimedItem()
{
	// F only takes what the crosshair is on; the nearby list is for everything else
	if (AItemDefinition* Aimed = GetTargetedItem())
	{
		PickupItemManually(Aimed);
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

	case EItemType::Throwable:
		OnPlayerOverlapThrowable(Item);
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
	// Throwables: same, up to their own limit (default 3)
	if (const AThrowable* Throwable = Cast<AThrowable>(Item))
	{
		if (UThrowableData* Data = Throwable->ThrowableData)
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

	case EItemType::Throwable:
	{
		// Throwables until the bag holds the item's auto-pickup limit (default 3)
		const AThrowable* Throwable = Cast<AThrowable>(Item);
		if (!IsValid(Throwable) || !IsValid(Throwable->ThrowableData) || !HasBag()) return false;
		return GetItemCountInBag(Throwable->ThrowableData) < Throwable->ThrowableData->AutoPickupLimit;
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

	// The aimed item can be just outside the overlap range: list it too
	AItemDefinition* Aimed = TargetedItem.Get();
	if (IsValid(Aimed) && !Aimed->IsActorBeingDestroyed() && Aimed->GetAttachParentActor() != Owner) Items.AddUnique(Aimed);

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
	if (Cast<AThrowable>(Item))   return EItemType::Throwable;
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

		// Start at a random spot in a box in front of the player (so drops don't stack up) and trace down to find the ground
		const float ForwardOffset = DropDistance + FMath::FRandRange(-DropScatterExtent.X, DropScatterExtent.X);
		const float SideOffset = FMath::FRandRange(-DropScatterExtent.Y, DropScatterExtent.Y);
		const FVector TraceStart = PUBGInventoryCharacter->GetActorLocation()
			+ PUBGInventoryCharacter->GetActorForwardVector() * ForwardOffset
			+ PUBGInventoryCharacter->GetActorRightVector() * SideOffset;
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
		PlayInventorySound(EInventorySound::Error);
		return false;
	}

	EquippedBag = nullptr;
	DetachItemFromPlayer(BagItem);
	OnBagChanged.Broadcast(nullptr);
	BroadcastBagWeight();
	PrintInventoryMessage(FString::Printf(TEXT("Dropped: %s"), *GetItemDisplayName(BagItem)), FColor::Cyan);
	if (!bIsSwap) PlayInventorySound(EInventorySound::Drop); // a swap already plays the pickup sound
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
	// Auto pickup only takes better armor; the player can still swap to any piece by hand
	if (!bManualPickup && !ShouldReplaceArmor(EquippedVest, ArmorItem))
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
	// Auto pickup only takes better armor; the player can still swap to any piece by hand
	if (!bManualPickup && !ShouldReplaceArmor(EquippedHelmet, ArmorItem))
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
	PlayInventorySound(EInventorySound::Pickup);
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

void UInventoryComponent::OnPlayerOverlapThrowable(AItemDefinition* ThrowableItem)
{
	AThrowable* Throwable = Cast<AThrowable>(ThrowableItem);
	if (!IsValid(Throwable)) return;
	if (!IsValid(Throwable->ThrowableData))
	{
		PrintInventoryMessage(FString::Printf(TEXT("%s has no Throwable Data"), *Throwable->GetName()), FColor::Red);
		return;
	}

	// Stored like heals and ammo: needs a bag, takes what fits, leaves the rest
	StoreItemInBag(Throwable, Throwable->ThrowableData);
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
		PlayInventorySound(EInventorySound::Error);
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
		PlayInventorySound(EInventorySound::Error);
		return;
	}

	AddToItemArray(ItemData, AmountToStore);
	BroadcastBagWeight();
	PlayInventorySound(EInventorySound::Pickup);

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

		// The last one of the item being used is gone (dropped): stop the use
		if (ItemBeingUsed && RemovedSlot.ItemData == ItemBeingUsed && GetItemCountInBag(ItemBeingUsed) <= 0)
		{
			CancelItemUse();
		}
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
	PlayInventorySound(EInventorySound::Drop);
	return true;
}

bool UInventoryComponent::UseItemFromBag(int32 SlotId)
{
	const int32 SlotIndex = FindBagSlotIndex(SlotId);
	if (SlotIndex == INDEX_NONE) return false;

	// "Use" on a throwable makes it the one G throws
	if (UThrowableData* Throwable = Cast<UThrowableData>(ItemArray[SlotIndex].ItemData))
	{
		SetReadyThrowable(Throwable);
		return true;
	}
	return StartItemUse(ItemArray[SlotIndex].ItemData);
}

bool UInventoryComponent::StartItemUse(UCoreItemData* ItemData)
{
	if (!IsValid(ItemData) || !ItemData->CanBeUsed() || GetItemCountInBag(ItemData) <= 0) return false;

	// Using another item replaces the current use (like PUBG)
	if (IsUsingItem()) CancelItemUse();

	FString Reason;
	if (!ItemData->CanUseNow(this, Reason))
	{
		PrintInventoryMessage(Reason, FColor::Yellow);
		PlayInventorySound(EInventorySound::Error);
		return false;
	}

	ItemBeingUsed = ItemData;

	// Slow walk while using
	if (IsValid(PUBGInventoryCharacter) && PUBGInventoryCharacter->GetCharacterMovement())
	{
		UCharacterMovementComponent* Movement = PUBGInventoryCharacter->GetCharacterMovement();
		WalkSpeedBeforeUse = Movement->MaxWalkSpeed;
		Movement->MaxWalkSpeed = WalkSpeedBeforeUse * UseMoveSpeedMultiplier;
	}

	const float UseTime = ItemData->GetUseTime();
	if (UseTime > 0.f) StartUseSound(ItemData);
	OnItemUseStarted.Broadcast(ItemData, UseTime);

	if (UseTime <= 0.f)
	{
		FinishItemUse();
	}
	else
	{
		GetWorld()->GetTimerManager().SetTimer(ItemUseTimer, this, &UInventoryComponent::FinishItemUse, UseTime, false);
	}
	return true;
}

void UInventoryComponent::FinishItemUse()
{
	UCoreItemData* ItemData = ItemBeingUsed;
	EndItemUseState();
	if (!IsValid(ItemData)) return;

	const FString ItemName = ItemData->ItemName.IsEmpty() ? ItemData->GetName() : ItemData->ItemName.ToString();

	// Health or the bag may have changed during the use time (boost healing, the item dropped)
	FString Reason;
	bool bCompleted = false;
	if (GetItemCountInBag(ItemData) <= 0)
	{
		PrintInventoryMessage(FString::Printf(TEXT("No %s left"), *ItemName), FColor::Yellow);
	}
	else if (!ItemData->CanUseNow(this, Reason))
	{
		PrintInventoryMessage(Reason, FColor::Yellow);
	}
	else if (ItemData->UseItem(this))
	{
		RemoveItemFromBag(ItemData, 1);
		PrintInventoryMessage(FString::Printf(TEXT("Used: %s"), *ItemName), FColor::Green);
		bCompleted = true;
	}

	PlayInventorySound(bCompleted ? EInventorySound::UseFinish : EInventorySound::Error);
	OnItemUseEnded.Broadcast(ItemData, bCompleted);
}

void UInventoryComponent::CancelItemUse()
{
	UCoreItemData* ItemData = ItemBeingUsed;
	if (!ItemData) return;

	EndItemUseState();
	PrintInventoryMessage(FString::Printf(TEXT("Cancelled: %s"), *ItemData->ItemName.ToString()), FColor::Yellow);
	PlayInventorySound(EInventorySound::UseCancel);
	OnItemUseEnded.Broadcast(ItemData, false);
}

void UInventoryComponent::EndItemUseState()
{
	ItemBeingUsed = nullptr;
	if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(ItemUseTimer);
	StopUseSound();

	if (WalkSpeedBeforeUse > 0.f && IsValid(PUBGInventoryCharacter) && PUBGInventoryCharacter->GetCharacterMovement())
	{
		PUBGInventoryCharacter->GetCharacterMovement()->MaxWalkSpeed = WalkSpeedBeforeUse;
	}
	WalkSpeedBeforeUse = 0.f;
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

void UInventoryComponent::PlayInventorySound(EInventorySound Sound) const
{
	const UInventoryUISettings* Settings = UInventoryUISettings::Get();
	const TSoftObjectPtr<USoundBase>* SoundRef = nullptr;
	switch (Sound)
	{
	case EInventorySound::Pickup:		SoundRef = &Settings->PickupSound; break;
	case EInventorySound::Drop:			SoundRef = &Settings->DropSound; break;
	case EInventorySound::UseFinish:	SoundRef = &Settings->UseFinishSound; break;
	case EInventorySound::UseCancel:	SoundRef = &Settings->UseCancelSound; break;
	case EInventorySound::Error:		SoundRef = &Settings->ErrorSound; break;
	}
	if (!SoundRef || SoundRef->IsNull()) return;

	if (USoundBase* SoundAsset = SoundRef->LoadSynchronous())
	{
		UGameplayStatics::PlaySound2D(this, SoundAsset, Settings->SoundVolume);
	}
}

void UInventoryComponent::StartUseSound(const UCoreItemData* ItemData)
{
	StopUseSound();

	// The item's own Use Sound first, else the one from Project Settings
	const UInventoryUISettings* Settings = UInventoryUISettings::Get();
	USoundBase* SoundAsset = nullptr;
	if (const UConsumableData* Consumable = Cast<UConsumableData>(ItemData)) SoundAsset = Consumable->UseSound;
	if (!SoundAsset && !Settings->UseStartSound.IsNull()) SoundAsset = Settings->UseStartSound.LoadSynchronous();
	if (!SoundAsset) return;

	UseSoundComponent = UGameplayStatics::SpawnSound2D(this, SoundAsset, Settings->SoundVolume);
}

void UInventoryComponent::StopUseSound()
{
	if (IsValid(UseSoundComponent)) UseSoundComponent->Stop();
	UseSoundComponent = nullptr;
}

bool UInventoryComponent::DropEquippedItem(AItemDefinition* Item)
{
	if (!IsValid(Item)) return false;

	// The bag has its own rule (must be empty) and plays its own sounds
	if (Item == EquippedBag) return DropBag(EquippedBag, false);

	if (Item == EquippedHelmet)
	{
		DropHelmet(EquippedHelmet);
	}
	else if (Item == EquippedVest)
	{
		DropVest(EquippedVest);
	}
	else
	{
		bool bFound = false;
		for (const EWeaponSlot WeaponSlot : { EWeaponSlot::Primary, EWeaponSlot::Secondary, EWeaponSlot::Pistol, EWeaponSlot::Melee })
		{
			if (GetWeaponInSlot(WeaponSlot) == Item)
			{
				DropWeapon(WeaponSlot);
				bFound = true;
				break;
			}
		}
		if (!bFound) return false;
	}

	PlayInventorySound(EInventorySound::Drop);
	RefreshNearbyItems();
	return true;
}

void UInventoryComponent::SetReadyThrowable(UThrowableData* ThrowableData)
{
	if (!IsValid(ThrowableData) || GetItemCountInBag(ThrowableData) <= 0) return;
	ReadyThrowable = ThrowableData;
	PrintInventoryMessage(FString::Printf(TEXT("%s ready: press G to throw"), *ThrowableData->ItemName.ToString()), FColor::Green);
	OnQuickSlotsChanged.Broadcast();
}

UThrowableData* UInventoryComponent::GetReadyThrowable() const
{
	if (IsValid(ReadyThrowable) && GetItemCountInBag(ReadyThrowable) > 0) return ReadyThrowable;

	for (const FInventoryItem& BagSlot : ItemArray)
	{
		if (UThrowableData* Throwable = Cast<UThrowableData>(BagSlot.ItemData)) return Throwable;
	}
	return nullptr;
}

bool UInventoryComponent::ThrowReadyThrowable()
{
	UThrowableData* Throwable = GetReadyThrowable();
	if (!Throwable)
	{
		PrintInventoryMessage(TEXT("No throwables in the bag"), FColor::Yellow);
		PlayInventorySound(EInventorySound::Error);
		return false;
	}

	const UHealthComponent* Health = GetOwner() ? GetOwner()->FindComponentByClass<UHealthComponent>() : nullptr;
	if (Health && Health->IsDead()) return false;
	if (!IsValid(PUBGInventoryCharacter)) return false;

	// Throwing stops a heal in progress
	if (IsUsingItem()) CancelItemUse();

	// Aim where the camera looks, a little upward so it arcs
	FVector ViewLocation;
	FRotator ViewRotation;
	if (AController* Controller = PUBGInventoryCharacter->GetController())
	{
		Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	else
	{
		ViewRotation = PUBGInventoryCharacter->GetActorRotation();
	}
	ViewRotation.Pitch = FMath::Clamp(ViewRotation.Pitch + ThrowUpAngle, -80.f, 80.f);
	const FVector Direction = ViewRotation.Vector();

	// From in front of the chest, so it clears the character
	const FVector SpawnLocation = PUBGInventoryCharacter->GetActorLocation()
		+ PUBGInventoryCharacter->GetActorForwardVector() * 40.f + FVector(0.f, 0.f, 50.f);

	TSubclassOf<AThrownProjectile> ThrownClass = Throwable->ThrownClass
		? Throwable->ThrownClass : AThrownProjectile::GetDefaultClassFor(Throwable->ThrowableType);

	const FTransform SpawnTransform(ViewRotation, SpawnLocation);
	AThrownProjectile* Thrown = GetWorld()->SpawnActorDeferred<AThrownProjectile>(ThrownClass, SpawnTransform, GetOwner(),
		PUBGInventoryCharacter, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Thrown) return false;

	Thrown->InitThrow(Throwable, Direction * Throwable->GetThrowSpeed() + PUBGInventoryCharacter->GetVelocity());
	Thrown->FinishSpawning(SpawnTransform);

	RemoveItemFromBag(Throwable, 1);
	PrintInventoryMessage(FString::Printf(TEXT("Threw: %s (%d left)"), *Throwable->ItemName.ToString(), GetItemCountInBag(Throwable)), FColor::Cyan);
	return true;
}

float UInventoryComponent::AbsorbDamage(float Amount, EPUBGDamageType DamageType)
{
	AProtection* Armor = nullptr;
	switch (DamageType)
	{
	case EPUBGDamageType::Body:
	case EPUBGDamageType::Explosion: Armor = EquippedVest; break;
	case EPUBGDamageType::Head:      Armor = EquippedHelmet; break;
	default:                         return Amount; // fire: no armor helps
	}

	if (!IsValid(Armor) || !IsValid(Armor->ArmorData)) return Amount;
	int32& Durability = Armor->ArmorUpdateData.CurrentShieldMultiplier;
	if (Durability <= 0) return Amount; // broken

	const float Absorbed = Amount * Armor->ArmorData->GetDamageReduction();

	// Durability goes down by the hit's damage (PUBG style); at 0 the armor is broken
	const int32 OldDurability = Durability;
	Durability = FMath::Max(0, Durability - FMath::CeilToInt32(Amount));
	if (Durability == 0 && OldDurability > 0)
	{
		PrintInventoryMessage(FString::Printf(TEXT("%s is broken"), *GetItemDisplayName(Armor)), FColor::Red);
	}

	// The armor slot shows durability: refresh it
	if (Armor == EquippedVest) OnVestChanged.Broadcast(EquippedVest);
	else OnHelmetChanged.Broadcast(EquippedHelmet);

	return Amount - Absorbed;
}

// ---------------------------------------------------------------- Quick use

TArray<UThrowableData*> UInventoryComponent::GetThrowablesInBag() const
{
	TArray<UThrowableData*> Result;
	for (const FInventoryItem& BagSlot : ItemArray)
	{
		if (UThrowableData* Throwable = Cast<UThrowableData>(BagSlot.ItemData))
		{
			if (BagSlot.Count > 0) Result.AddUnique(Throwable);
		}
	}
	return Result;
}

void UInventoryComponent::CycleReadyThrowable(int32 Direction)
{
	const TArray<UThrowableData*> Throwables = GetThrowablesInBag();
	if (Throwables.Num() == 0)
	{
		PrintInventoryMessage(TEXT("No throwables in the bag"), FColor::Yellow);
		PlayInventorySound(EInventorySound::Error);
		return;
	}

	const int32 Current = Throwables.IndexOfByKey(GetReadyThrowable());
	const int32 Step = Direction < 0 ? -1 : 1;
	const int32 Next = Current == INDEX_NONE ? 0 : (Current + Step + Throwables.Num()) % Throwables.Num();
	SetReadyThrowable(Throwables[Next]);
}

namespace
{
	/** Heals before boosts; inside each group, the smaller one first */
	float HealSortKey(const UConsumableData* Data)
	{
		if (const UPInstantHealData* Heal = Cast<UPInstantHealData>(Data)) return Heal->TotalHeal;
		if (const UPSlowHealData* Boost = Cast<UPSlowHealData>(Data)) return 1000.f + Boost->BoostAmount;
		return 2000.f;
	}
}

TArray<UConsumableData*> UInventoryComponent::GetHealsInBag() const
{
	TArray<UConsumableData*> Result;
	for (const FInventoryItem& BagSlot : ItemArray)
	{
		if (UConsumableData* Consumable = Cast<UConsumableData>(BagSlot.ItemData))
		{
			if (BagSlot.Count > 0) Result.AddUnique(Consumable);
		}
	}
	Result.Sort([](const UConsumableData& A, const UConsumableData& B) { return HealSortKey(&A) < HealSortKey(&B); });
	return Result;
}

UConsumableData* UInventoryComponent::GetQuickHeal() const
{
	if (IsValid(QuickHeal) && GetItemCountInBag(QuickHeal) > 0) return QuickHeal;

	const TArray<UConsumableData*> Heals = GetHealsInBag();
	if (Heals.Num() == 0) return nullptr;

	const UHealthComponent* Health = GetOwner() ? GetOwner()->FindComponentByClass<UHealthComponent>() : nullptr;
	if (!Health) return Heals[0];

	// Instant heals that can be used now: the smallest one that reaches its cap, else the biggest
	UConsumableData* Biggest = nullptr;
	for (UConsumableData* Data : Heals)
	{
		const UPInstantHealData* Heal = Cast<UPInstantHealData>(Data);
		if (!Heal) continue;
		const float Cap = FMath::Min(Heal->HealthCap, Health->GetMaxHealth());
		if (Health->GetHealth() >= Cap) continue;
		if (Health->GetHealth() + Heal->TotalHeal >= Cap) return Data;
		Biggest = Data;
	}
	if (Biggest) return Biggest;

	// No heal helps: the first boost that is not wasted
	for (UConsumableData* Data : Heals)
	{
		if (Cast<UPSlowHealData>(Data) && Health->GetBoost() < Health->GetMaxBoost()) return Data;
	}
	return Heals[0];
}

void UInventoryComponent::CycleQuickHeal(int32 Direction)
{
	const TArray<UConsumableData*> Heals = GetHealsInBag();
	if (Heals.Num() == 0)
	{
		PrintInventoryMessage(TEXT("No heals in the bag"), FColor::Yellow);
		PlayInventorySound(EInventorySound::Error);
		return;
	}

	const int32 Current = Heals.IndexOfByKey(GetQuickHeal());
	const int32 Step = Direction < 0 ? -1 : 1;
	const int32 Next = Current == INDEX_NONE ? 0 : (Current + Step + Heals.Num()) % Heals.Num();
	QuickHeal = Heals[Next];
	OnQuickSlotsChanged.Broadcast();
}

bool UInventoryComponent::UseQuickHeal()
{
	UConsumableData* Heal = GetQuickHeal();
	if (!Heal)
	{
		PrintInventoryMessage(TEXT("No heals in the bag"), FColor::Yellow);
		PlayInventorySound(EInventorySound::Error);
		return false;
	}
	return StartItemUse(Heal);
}
