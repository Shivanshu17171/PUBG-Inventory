// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CoreItemData.generated.h"

class AItemDefinition;

/**
 * 
 */
UCLASS()
class PUBGINVENTORY_API UCoreItemData : public UPrimaryDataAsset
{
	GENERATED_BODY()


	// Item Common Data
public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText ItemName;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText ItemDescription;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	UTexture2D* ItemIcon;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bItemIsStackable;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int32 ItemStackSize;



	/** Weight of one item. Total weight = count x ItemWeight */
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float ItemWeight = 0.f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	UStaticMesh* ItemMesh;

	/** Actor class spawned in the world when this item is dropped from the inventory */
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TSubclassOf<AItemDefinition> WorldItemClass;


	
};
