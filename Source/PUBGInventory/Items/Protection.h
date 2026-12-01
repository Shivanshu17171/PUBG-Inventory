// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemDefinition/ItemDefinition.h"
#include "Protection.generated.h"

/**
 * 
 */

USTRUCT(BlueprintType)

struct FProtectionReadWriteData
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CurrentShieldMultiplier;
};

UCLASS()
class PUBGINVENTORY_API AProtection : public AItemDefinition
{
	GENERATED_BODY()

protected:

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UPProtectionItemData* ProtectionItemData;

	void SetItemStaticMesh();
	
};
