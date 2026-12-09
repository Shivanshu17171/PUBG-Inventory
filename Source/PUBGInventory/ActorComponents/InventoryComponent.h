// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Enums/ItemType.h"
#include "Enums/WeaponSlot.h"
#include "Enums/InventorySlotChange.h"
#include "Enums/AmmoType.h"
#include "InventoryComponent.generated.h"

class AItemDefinition;
class ABag;
class AProtection;
class ABaseWeapon;
class UCoreItemData;

/** One slot in the bag: which item and how many */
USTRUCT(BlueprintType)
struct FInventoryItem
{
	GENERATED_BODY()

	/** Unique for as long as the slot exists. Use it (not the array index) to find the slot's widget. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	int32 SlotId = INDEX_NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UCoreItemData* ItemData = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	int32 Count = 0;
};

// UI events. A null item means the slot is now empty.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnArmorChanged, AProtection*, NewArmor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBagChanged, ABag*, NewBag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWeaponChanged, EWeaponSlot, WeaponSlot, ABaseWeapon*, NewWeapon);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnBagItemChanged, int32, SlotId, EInventorySlotChange, Change, const FInventoryItem&, Item);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBagWeightChanged, float, CurrentWeight, float, MaxWeight);


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PUBGINVENTORY_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UInventoryComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	

	UPROPERTY()
	class APUBGInventoryCharacter* PUBGInventoryCharacter;


	UFUNCTION()
	void OnItemOverlap(AActor* OtherActor);

	
	// Bag Functions

	UFUNCTION()
	void OnPlayerOverlapBag(AItemDefinition* BagItem);

	UFUNCTION()
	void OnPlayerPickupBag(ABag* BagItem);

	UFUNCTION()
	void DropBag(ABag* BagItem);
		
	
	// Armor Functions
	UFUNCTION()
	void OnPlayerOverlapArmor(AItemDefinition* ArmorItem);

	UFUNCTION()
	void OnPlayerOverlapBodyArmor(AProtection* ArmorItem);

	UFUNCTION()
	void OnPlayerOverlapHeadArmor(AProtection* ArmorItem);

	UFUNCTION()
	void OnPickupVest(AProtection* ArmorItem);

	UFUNCTION()
	void OnPickupHelmet(AProtection* ArmorItem);

	UFUNCTION()
	void DropVest(AProtection* ArmorItem);

	UFUNCTION()
	void DropHelmet(AProtection* ArmorItem);

	// Weapon Functions

	/** Puts the weapon in a free slot that fits its category. Leaves it on the ground if there is none. */
	UFUNCTION()
	void OnPlayerOverlapWeapon(AItemDefinition* WeaponItem);

	/** Puts the weapon in the slot and attaches it to that slot's socket */
	UFUNCTION()
	void EquipWeapon(ABaseWeapon* Weapon, EWeaponSlot WeaponSlot);

	/** Drops the weapon in the slot on the ground (does nothing if the slot is empty) */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Weapons")
	void DropWeapon(EWeaponSlot WeaponSlot);

	/** Weapon in the slot, or null */
	UFUNCTION(BlueprintPure, Category = "Inventory|Weapons")
	ABaseWeapon* GetWeaponInSlot(EWeaponSlot WeaponSlot) const;

	/** First empty slot this weapon can go in (allowed slots come from its class). False if all are full. */
	UFUNCTION(BlueprintPure, Category = "Inventory|Weapons")
	bool FindFreeWeaponSlot(const ABaseWeapon* Weapon, EWeaponSlot& OutSlot) const;

	/** True if this weapon is in any slot */
	UFUNCTION(BlueprintPure, Category = "Inventory|Weapons")
	bool IsWeaponEquipped(const ABaseWeapon* Weapon) const;

	// Consumable Functions

	UFUNCTION()
	void OnPlayerOverlapConsumable(AItemDefinition* ConsumableItem);

	// Ammo Functions

	UFUNCTION()
	void OnPlayerOverlapAmmo(AItemDefinition* AmmoItem);

	// Bag Storage Functions

	/** Stores as many of the world item as fit in the bag. Destroys the actor if all fit, otherwise lowers its count. */
	UFUNCTION()
	void StoreItemInBag(AItemDefinition* WorldItem, UCoreItemData* ItemData);

	/** How many of this item fit in the free bag weight (0 if no bag) */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetAmountThatFits(const UCoreItemData* ItemData, int32 Amount) const;

	/** Weight the equipped bag can carry (0 if no bag). Read from the bag's data, never stored. */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	float GetMaxBagWeight() const;

	/** Weight of everything in the bag (count x item weight, summed over ItemArray). Calculated, never stored. */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	float GetCurrentBagWeight() const;

	/** Total rounds of this ammo type in the bag (summed over all its slots) */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetAmmoCountInBag(EAmmoType AmmoType) const;

	/** Adds the amount to the slot of this item, or creates a new slot */
	UFUNCTION()
	void AddToItemArray(UCoreItemData* ItemData, int32 Amount);

	

	// Other Functions

	UFUNCTION(BlueprintCallable)
	void DetachItemFromPlayer(AItemDefinition* Item);

	/** Item category, taken from the item's class (Bag, Protection, Consumable, BaseWeapon) */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	EItemType GetItemType(const AItemDefinition* Item) const;

	/** Called every time any item is picked up. Prints the item's name. */
	UFUNCTION()
	void OnItemPickedUp(AItemDefinition* Item);

	// Debug Messages

	/** Show inventory events on screen (they are always written to the Output Log) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Debug")
	bool bShowDebugMessages = true;

	/** Prints an inventory event on screen and in the Output Log */
	void PrintInventoryMessage(const FString& Message, const FColor& Color) const;

	/** Name from the item's data asset, or the actor name if it has none */
	FString GetItemDisplayName(const AItemDefinition* Item) const;

	/** Items stored in the bag, one slot per item type */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory")
	TArray<FInventoryItem> ItemArray;

	// Equipped Items

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory|Equipment")
	ABag* EquippedBag = nullptr;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory|Equipment")
	AProtection* EquippedVest = nullptr;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory|Equipment")
	AProtection* EquippedHelmet = nullptr;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory|Equipment")
	ABaseWeapon* EquippedPrimary = nullptr;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory|Equipment")
	ABaseWeapon* EquippedSecondary = nullptr;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory|Equipment")
	ABaseWeapon* EquippedPistol = nullptr;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory|Equipment")
	ABaseWeapon* EquippedMelee = nullptr;

	UFUNCTION(BlueprintPure, Category = "Inventory|Equipment")
	bool HasBag() const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Equipment")
	bool HasVest() const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Equipment")
	bool HasHelmet() const;

	// UI Events

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnArmorChanged OnHelmetChanged;

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnArmorChanged OnVestChanged;

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnBagChanged OnBagChanged;

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnWeaponChanged OnWeaponChanged;

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnBagItemChanged OnBagItemChanged;

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnBagWeightChanged OnBagWeightChanged;

	// Equipment Sockets (add these sockets to the character's skeleton)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Equipment")
	FName BagSocket = TEXT("Spine");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Equipment")
	FName VestSocket = TEXT("VestSocket");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Equipment")
	FName HelmetSocket = TEXT("HelmetSocket");

	// Weapon Sockets (add these sockets to the character's skeleton)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Weapons")
	FName PrimaryWeaponSocket = TEXT("PrimaryWeaponSocket");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Weapons")
	FName SecondaryWeaponSocket = TEXT("SecondaryWeaponSocket");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Weapons")
	FName PistolSocket = TEXT("PistolSocket");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Weapons")
	FName MeleeSocket = TEXT("MeleeSocket");

	// Drop Settings

	/** How far in front of the player a dropped item is placed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Drop")
	float DropDistance = 100.f;

	/** How far down to look for the ground when dropping an item */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Drop")
	float DropTraceDepth = 500.f;

private:
	/** Sends the current weight and capacity to OnBagWeightChanged */
	void BroadcastBagWeight();

	/** The equipped-weapon variable that belongs to the slot */
	ABaseWeapon*& GetWeaponSlotRef(EWeaponSlot WeaponSlot);

	/** Socket name for the slot */
	FName GetWeaponSocket(EWeaponSlot WeaponSlot) const;

	/** Attaches the item to a socket on the character's mesh and turns off its pickup collision */
	void AttachItemToSocket(AItemDefinition* Item, FName SocketName);

	/** Next SlotId to hand out; never reused */
	int32 NextSlotId = 0;
};
