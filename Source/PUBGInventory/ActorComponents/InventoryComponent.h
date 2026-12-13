// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Enums/ItemType.h"
#include "Enums/WeaponSlot.h"
#include "Enums/InventorySlotChange.h"
#include "Enums/AmmoType.h"
#include "Engine/TimerHandle.h"
#include "ActorComponents/HealthComponent.h"
#include "InventoryComponent.generated.h"

class AItemDefinition;
class ABag;
class AProtection;
class ABaseWeapon;
class UCoreItemData;
class UAudioComponent;
class USoundBase;
class UThrowableData;
class UConsumableData;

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
/** The list of items around the player changed (item came in range, left, was picked up, or its count changed) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnNearbyItemsChanged);

/** The item under the crosshair changed (null = nothing aimed at) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTargetedItemChanged, AItemDefinition*, TargetedItem);
/** Every inventory event message (picked up, dropped, bag full...), for on-screen notifications */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInventoryMessage, const FString&, Message, FColor, Color);

/** An item started being used (the HUD shows the use bar for Duration seconds) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemUseStarted, UCoreItemData*, ItemData, float, Duration);

/** The use ended: bCompleted is false if it was cancelled or could not be applied */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemUseEnded, UCoreItemData*, ItemData, bool, bCompleted);

/** The quick heal or the ready throwable was changed by the player (the HUD quick-use bar shows them) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnQuickSlotsChanged);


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


	/** An item came in range: it is added to the nearby list and picked up at once if an auto-pickup rule fits */
	UFUNCTION()
	void OnItemOverlap(AActor* OtherActor);

	/** An item went out of range: it is removed from the nearby list */
	UFUNCTION()
	void OnItemEndOverlap(AActor* OtherActor);

	// Pickup

	/**
	 * Picks up the item with all the normal rules (free slot, better armor/bag, bag weight...).
	 * Used by auto-pickup, the F key and a click in the nearby list.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Pickup")
	void PickupItem(AItemDefinition* Item);

	/** Picks up the closest nearby item. Does nothing if no item is in range. */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Pickup")
	void PickupClosestItem();

	/**
	 * Picking up by the player's choice (F key, click in the nearby list). Same as PickupItem, except that
	 * armor is swapped even when the new piece is worse (auto pickup only ever takes better armor).
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Pickup")
	void PickupItemManually(AItemDefinition* Item);

	/** The F key: picks up the item under the crosshair (within AimPickupReach). Nothing aimed at: nothing happens. */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Pickup")
	void PickupAimedItem();

	/** Item under the crosshair and within reach, or null */
	UFUNCTION(BlueprintPure, Category = "Inventory|Pickup")
	AItemDefinition* GetTargetedItem() const { return TargetedItem.Get(); }

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnTargetedItemChanged OnTargetedItemChanged;

	/** How far from the player (cm) an aimed-at item can be picked up */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Pickup", meta = (ClampMin = "50"))
	float AimPickupReach = 250.f;

	/** Radius (cm) of the crosshair trace, so small items are easy to aim at */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Pickup", meta = (ClampMin = "0"))
	float AimTraceRadius = 12.f;

	/** Seconds between crosshair checks */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Pickup", meta = (ClampMin = "0.02"))
	float AimUpdateInterval = 0.05f;

	/**
	 * PUBG Mobile auto-pickup rules, checked when an item comes in range:
	 * bag / vest / helmet if none is equipped; a weapon if every slot it can go in is empty;
	 * ammo if an equipped gun uses it and the bag has none of it;
	 * heals while the bag holds fewer than their AutoPickupLimit (default 5), and then only up to that limit.
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|Pickup")
	bool ShouldAutoPickup(const AItemDefinition* Item) const;

	/** Items in pickup range, closest first (equipped and destroyed items are left out). Includes the aimed item. */
	UFUNCTION(BlueprintPure, Category = "Inventory|Pickup")
	TArray<AItemDefinition*> GetNearbyItems() const;

	/** Turn off to only pick up with F or the nearby list */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Pickup")
	bool bAutoPickup = true;

	
	// Bag Functions

	UFUNCTION()
	void OnPlayerOverlapBag(AItemDefinition* BagItem);

	UFUNCTION()
	void OnPlayerPickupBag(ABag* BagItem);

	/**
	 * Drops the equipped bag on the ground. Returns false if it was not dropped.
	 * bIsSwap = true is used when a better bag replaces it: the items stay and move into the new bag.
	 * Otherwise the drop is blocked while the bag still has items in it (empty the bag first).
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Bag")
	bool DropBag(ABag* BagItem, bool bIsSwap = false);

	/**
	 * Drops an equipped item the player chose to drop (from the inventory screen): the helmet, the vest, the bag
	 * (only when empty) or a weapon in any slot. Plays the drop sound. False if the item is not equipped or can't drop.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Equipment")
	bool DropEquippedItem(AItemDefinition* Item);

	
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

	/**
	 * Puts the weapon in a free slot that fits its category. If every fitting slot is full, it replaces one
	 * (see ChooseWeaponSlotToReplace) and the old weapon drops. Auto pickup never gets here with full slots.
	 */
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

	/**
	 * Slot a picked-up weapon replaces when all its slots are full: the weapon in hand if the new one fits that
	 * slot, else Primary if it fits there, else its first allowed slot (pistol -> Pistol, knife -> Melee).
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|Weapons")
	bool ChooseWeaponSlotToReplace(const ABaseWeapon* Weapon, EWeaponSlot& OutSlot) const;

	/** Marks the weapon in this slot as the one in hand (weapon switching calls this; drawing comes later) */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Weapons")
	void SetWeaponInHand(EWeaponSlot WeaponSlot);

	/** Nothing in hand */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Weapons")
	void HolsterWeapon();

	/** Weapon in hand, or null */
	UFUNCTION(BlueprintPure, Category = "Inventory|Weapons")
	ABaseWeapon* GetWeaponInHand() const;

	/** True if a weapon is in hand; OutSlot is its slot */
	UFUNCTION(BlueprintPure, Category = "Inventory|Weapons")
	bool GetWeaponInHandSlot(EWeaponSlot& OutSlot) const;

	// Consumable Functions

	UFUNCTION()
	void OnPlayerOverlapConsumable(AItemDefinition* ConsumableItem);

	// Ammo Functions

	UFUNCTION()
	void OnPlayerOverlapAmmo(AItemDefinition* AmmoItem);

	// Throwable Functions

	UFUNCTION()
	void OnPlayerOverlapThrowable(AItemDefinition* ThrowableItem);

	/** Makes this throwable the one G throws (bag: right-click > Use) */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Throwable")
	void SetReadyThrowable(UThrowableData* ThrowableData);

	/** The throwable G throws: the one made ready, or else the first throwable in the bag. Null if the bag has none. */
	UFUNCTION(BlueprintPure, Category = "Inventory|Throwable")
	UThrowableData* GetReadyThrowable() const;

	/** Throws one of the ready throwable where the camera looks and removes it from the bag. False if there is none. */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Throwable")
	bool ThrowReadyThrowable();

	/** Makes the next (Direction 1) or previous (-1) kind of throwable in the bag the ready one */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Quick Use")
	void CycleReadyThrowable(int32 Direction = 1);

	/** Every kind of throwable in the bag, once each, in bag order */
	UFUNCTION(BlueprintPure, Category = "Inventory|Quick Use")
	TArray<UThrowableData*> GetThrowablesInBag() const;

	// Quick heal (HUD quick-use bar and keys)

	/** Every kind of heal and boost in the bag, once each: heals first (smallest first), then boosts (smallest first) */
	UFUNCTION(BlueprintPure, Category = "Inventory|Quick Use")
	TArray<UConsumableData*> GetHealsInBag() const;

	/**
	 * The heal the quick-use key uses: the one the player picked (while the bag still has it), otherwise the best
	 * one for now: the smallest heal that brings health to its cap, else the biggest heal, else a boost. Null if none.
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|Quick Use")
	UConsumableData* GetQuickHeal() const;

	/** Picks the next (1) or previous (-1) heal in the bag for the quick-use key */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Quick Use")
	void CycleQuickHeal(int32 Direction = 1);

	/** Starts using the quick heal (same as Use in the bag). False if there is none or it can't be used now. */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Quick Use")
	bool UseQuickHeal();

	/** The player changed the quick heal or the ready throwable */
	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnQuickSlotsChanged OnQuickSlotsChanged;

	/** Extra upward angle of the throw, in degrees, so it arcs */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Throwable")
	float ThrowUpAngle = 12.f;

	// Armor

	/**
	 * Called by the Health Component for every hit: the vest (Body, Explosion) or the helmet (Head) takes off its
	 * damage reduction and loses durability equal to the hit's damage. Broken armor (durability 0) absorbs nothing.
	 * Returns the damage left for health.
	 */
	float AbsorbDamage(float Amount, EPUBGDamageType DamageType);

	// Bag Storage Functions

	/** Stores as many of the world item as fit in the bag. Destroys the actor if all fit, otherwise lowers its count. */
	UFUNCTION()
	void StoreItemInBag(AItemDefinition* WorldItem, UCoreItemData* ItemData, int32 MaxAmount = -1);

	/** How many of this item are in the bag (summed over all its slots) */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetItemCountInBag(const UCoreItemData* ItemData) const;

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

	/**
	 * Takes up to Amount out of the bag slot (the items are gone, nothing is spawned).
	 * Removes the slot when it reaches 0. Returns how many were taken.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Bag")
	int32 RemoveFromBagSlot(int32 SlotId, int32 Amount);

	/**
	 * Takes up to Amount of this item out of the bag, across all its slots (last slot first).
	 * For using items later (heals, reloading). Returns how many were taken.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Bag")
	int32 RemoveItemFromBag(UCoreItemData* ItemData, int32 Amount);

	/**
	 * Drops items from a bag slot on the ground in front of the player, as one pile.
	 * Amount <= 0 drops the whole slot. Returns false (and keeps the items) if nothing could be spawned.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Bag")
	bool DropItemFromBag(int32 SlotId, int32 Amount = 0);

	/**
	 * Starts using one item of this bag slot (see StartItemUse). Returns true if the use started
	 * (or finished at once for items without a use time).
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Bag")
	bool UseItemFromBag(int32 SlotId);

	/**
	 * Starts using one of this item from the bag: takes the item's use time (walking slowed), then applies the
	 * effect (UseItem) and removes one from the bag. Cancels any use in progress first. Blocked (with a message)
	 * if the item can't be used now, e.g. a bandage above 75 health.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Use")
	bool StartItemUse(UCoreItemData* ItemData);

	/** Stops the use in progress; nothing is used up. Jumping calls this. */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Use")
	void CancelItemUse();

	UFUNCTION(BlueprintPure, Category = "Inventory|Use")
	bool IsUsingItem() const { return ItemBeingUsed != nullptr; }

	/** Item being used now, or null */
	UFUNCTION(BlueprintPure, Category = "Inventory|Use")
	UCoreItemData* GetItemBeingUsed() const { return ItemBeingUsed; }

	/** Copy of the bag slot with this SlotId. False if there is none. */
	UFUNCTION(BlueprintPure, Category = "Inventory|Bag")
	bool GetBagSlot(int32 SlotId, FInventoryItem& OutSlot) const;

	/** Drops items, last slot first, until the bag weight is within the bag's capacity */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Bag")
	void DropOverflowItems();

	/** Index of the bag slot with this SlotId in ItemArray, or INDEX_NONE */
	int32 FindBagSlotIndex(int32 SlotId) const;

	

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
	bool bShowDebugMessages = false;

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

	/** True while a weapon is in hand; WeaponInHandSlot says which */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory|Equipment")
	bool bHasWeaponInHand = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory|Equipment")
	EWeaponSlot WeaponInHandSlot = EWeaponSlot::Primary;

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

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnNearbyItemsChanged OnNearbyItemsChanged;

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnInventoryMessage OnInventoryMessage;

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnItemUseStarted OnItemUseStarted;

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnItemUseEnded OnItemUseEnded;

	/** Walking speed while using an item, as a fraction of normal speed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Use", meta = (ClampMin = "0", ClampMax = "1"))
	float UseMoveSpeedMultiplier = 0.5f;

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

	/**
	 * Dropped items land at a random spot in a box around the drop point, so they don't pile on top of each other.
	 * X: how far forward or back from Drop Distance, Y: how far left or right (half sizes, in cm). 0,0 = always the same spot.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Drop")
	FVector2D DropScatterExtent = FVector2D(50.f, 80.f);

	/** How far down to look for the ground when dropping an item */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Drop")
	float DropTraceDepth = 500.f;

	/**
	 * Seconds after a drop during which the dropped item is not picked up again.
	 * A dropped item lands next to the player and would otherwise overlap and be picked straight back up.
	 * The overlap only starts once, so the player has to walk away and come back to pick it up.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Drop")
	float PickupDelayAfterDrop = 0.5f;

private:
	/** Traces from the camera along the crosshair and updates TargetedItem (runs on a timer) */
	void UpdateTargetedItem();

	TWeakObjectPtr<AItemDefinition> TargetedItem;

	FTimerHandle AimTimer;

	/** True during PickupItemManually: allows swapping to worse armor */
	bool bManualPickup = false;

	/** The use time is up: apply the effect and remove one item */
	void FinishItemUse();

	/** Clears the use state and gives back the walking speed (no event) */
	void EndItemUseState();

	UPROPERTY(Transient)
	TObjectPtr<UCoreItemData> ItemBeingUsed;

	FTimerHandle ItemUseTimer;

	/** Walking speed before the use slowed it (restored when the use ends) */
	float WalkSpeedBeforeUse = 0.f;

	/** Which inventory sound to play (the sounds are set in Project Settings > PUBG Inventory UI > Sounds) */
	enum class EInventorySound : uint8 { Pickup, Drop, UseFinish, UseCancel, Error };

	/** Plays one of the inventory sounds in 2D (nothing if it is not set) */
	void PlayInventorySound(EInventorySound Sound) const;

	/** Starts the sound that plays during an item use */
	void StartUseSound(const UCoreItemData* ItemData);

	/** Stops the item use sound, if one is playing */
	void StopUseSound();

	/** Set by SetReadyThrowable */
	UPROPERTY(Transient)
	TObjectPtr<UThrowableData> ReadyThrowable;

	/** Picked by CycleQuickHeal (null: choose automatically) */
	UPROPERTY(Transient)
	TObjectPtr<UConsumableData> QuickHeal;

	/** Sound playing during the current item use */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> UseSoundComponent;

	/** Spawns a world pile of this item (the data's WorldItemClass) in front of the player. Null if it can't. */
	AItemDefinition* SpawnDroppedItem(UCoreItemData* ItemData, int32 Count);

	/** Marks the item as just dropped, so the overlap it causes does not pick it up again */
	void MarkAsDropped(AItemDefinition* Item);

	/** True while the item is inside its PickupDelayAfterDrop window */
	bool WasJustDropped(const AItemDefinition* Item) const;

	/** Items currently in pickup range (weak: they can be destroyed at any time) */
	TArray<TWeakObjectPtr<AItemDefinition>> NearbyItems;

	/** Picks up an item because an auto-pickup rule fits (heals only up to their auto-pickup limit) */
	void AutoPickupItem(AItemDefinition* Item);

	/** Drops items that are gone or equipped from NearbyItems, then sends OnNearbyItemsChanged */
	void RefreshNearbyItems();

	/** True if an equipped gun uses this ammo type */
	bool HasGunForAmmo(EAmmoType AmmoType) const;

	/** Items dropped recently and the world time they were dropped */
	TMap<TWeakObjectPtr<AItemDefinition>, double> RecentlyDroppedItems;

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
