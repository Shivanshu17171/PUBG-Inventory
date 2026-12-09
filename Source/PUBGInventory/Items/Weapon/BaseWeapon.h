// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemDefinition/ItemDefinition.h"
#include "ItemData/WeaponData.h"
#include "Enums/WeaponSlot.h"
#include "BaseWeapon.generated.h"

/**
 * Base of every weapon. Handles storage only: data, mesh and which slots it can go in.
 * Each weapon type overrides Fire().
 */
UCLASS(Abstract)
class PUBGINVENTORY_API ABaseWeapon : public AItemDefinition
{
	GENERATED_BODY()

public:
	/** Assign the matching data type: Gun Data, Shotgun Data or Melee Data */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UWeaponData* WeaponItemData;

	/** Slots this weapon can go in, in the order they are filled */
	virtual TArray<EWeaponSlot> GetAllowedSlots() const;

	/** Fires or swings once. Each weapon type overrides this (logic comes later). */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	virtual void Fire();

	virtual UCoreItemData* GetItemData() const override;

protected:
	virtual bool ApplyItemData(UCoreItemData* NewData) override;
};
