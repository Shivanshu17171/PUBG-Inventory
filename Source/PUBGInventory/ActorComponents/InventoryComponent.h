// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Enums/ItemType.h"
#include "Enums/WeaponSlot.h"
#include "Enums/InventorySlotChange.h"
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

USTRUCT(BlueprintType)
struct FInventoryUpdateData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxBagSpace;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float TotalWeightCarried;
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

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FInventoryUpdateData InventoryUpdateData;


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

	// Consumable Functions

	UFUNCTION()
	void OnPlayerOverlapConsumable(AItemDefinition* ConsumableItem);

	// Bag Storage Functions

	/** Stores as many of the world item as fit in the bag. Destroys the actor if all fit, otherwise lowers its count. */
	UFUNCTION()
	void StoreItemInBag(AItemDefinition* WorldItem, UCoreItemData* ItemData);

	/** How many of this item fit in the free bag weight (0 if no bag) */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetAmountThatFits(const UCoreItemData* ItemData, int32 Amount) const;

	/** Adds the amount to the slot of this item, or creates a new slot */
	UFUNCTION()
	void AddToItemArray(UCoreItemData* ItemData, int32 Amount);

	

	// Other Functions

	UFUNCTION(BlueprintCallable)
	void AttachItemToPlayer(AItemDefinition* Item);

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

	/** Not fired yet: weapon pickup does not exist yet */
	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnWeaponChanged OnWeaponChanged;

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnBagItemChanged OnBagItemChanged;

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnBagWeightChanged OnBagWeightChanged;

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

	/** Next SlotId to hand out; never reused */
	int32 NextSlotId = 0;
};
