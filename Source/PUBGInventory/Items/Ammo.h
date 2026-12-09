// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemDefinition/ItemDefinition.h"
#include "Ammo.generated.h"

/** Ammo pile in the world. The pile size is CurrentItemCount. */
UCLASS()
class PUBGINVENTORY_API AAmmo : public AItemDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UAmmoData* AmmoData;

	virtual UCoreItemData* GetItemData() const override;

protected:
	virtual bool ApplyItemData(UCoreItemData* NewData) override;
};
