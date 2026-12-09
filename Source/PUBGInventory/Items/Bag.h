// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemDefinition/ItemDefinition.h"
#include "Bag.generated.h"

/** Bag in the world. Equipped bags are attached to the character. */
UCLASS()
class PUBGINVENTORY_API ABag : public AItemDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UPBagData* BagData;

	virtual UCoreItemData* GetItemData() const override;

protected:
	virtual bool ApplyItemData(UCoreItemData* NewData) override;
};
