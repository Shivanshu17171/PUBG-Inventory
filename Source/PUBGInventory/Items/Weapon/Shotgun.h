// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/Weapon/GunWeapon.h"
#include "Shotgun.generated.h"

/** Fires several pellets with spread (Shotgun Data) */
UCLASS()
class PUBGINVENTORY_API AShotgun : public AGunWeapon
{
	GENERATED_BODY()

public:
	/** Weapon Item Data as shotgun data (null if a wrong data type is assigned) */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	class UShotgunData* GetShotgunData() const;

	virtual void Fire() override;

protected:
	/** Only accepts UShotgunData */
	virtual bool ApplyItemData(UCoreItemData* NewData) override;
};
