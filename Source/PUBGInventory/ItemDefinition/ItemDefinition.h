// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/InventoryItemInterface.h"
#include "ItemDefinition.generated.h"

class UCoreItemData;

UCLASS(Blueprintable)
class PUBGINVENTORY_API AItemDefinition : public AActor, public IInventoryItemInterface
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AItemDefinition();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UStaticMeshComponent* Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UBoxComponent* CollisionBox;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "ItemDetails")
	int32 CurrentItemCount;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsAttachable;	

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ItemID;

	virtual void BeginPlay() override;

	/** The item's data asset, whatever the item type. Each item class returns its own typed data. */
	UFUNCTION(BlueprintPure, Category = "Item")
	virtual UCoreItemData* GetItemData() const;

	/**
	 * Gives the item its data asset and updates the mesh from it.
	 * Returns false (and changes nothing) if the data is the wrong type for this item.
	 */
	UFUNCTION(BlueprintCallable, Category = "Item")
	bool SetItemData(UCoreItemData* NewData);

protected:
	/** Stores the data in the class's typed variable. Return false if the type does not fit. */
	virtual bool ApplyItemData(UCoreItemData* NewData);

	/** Uses the data asset's mesh. Keeps the mesh set on the Blueprint if the data has none. */
	void UpdateMeshFromData();
};
