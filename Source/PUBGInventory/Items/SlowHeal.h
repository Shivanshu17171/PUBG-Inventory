// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/Consumable.h"
#include "ItemData/PSlowHealData.h"
#include "SlowHeal.generated.h"

/**
 * 
 */
UCLASS()
class PUBGINVENTORY_API ASlowHeal : public AConsumable
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	class UPSlowHealData* SlowHealData;


	
};
