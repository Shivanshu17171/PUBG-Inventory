// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemDefinition/ItemDefinition.h"
#include "Protection.generated.h"

/**
 * 
 */

USTRUCT(BlueprintType)

struct FArmorUpdateData
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CurrentShieldMultiplier = 0;
};

UCLASS()
class PUBGINVENTORY_API AProtection : public AItemDefinition
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UPProtectionItemData* ArmorData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FArmorUpdateData ArmorUpdateData;

	virtual UCoreItemData* GetItemData() const override;

protected:
	virtual bool ApplyItemData(UCoreItemData* NewData) override;
	
};
