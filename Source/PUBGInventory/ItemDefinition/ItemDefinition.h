// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enums/ItemType.h"
#include "Interfaces/InventoryItemInterface.h"
#include "ItemDefinition.generated.h"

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

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "ItemDetails")
	EItemType ItemType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsAttachable;	

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName AttachSocketName;

	virtual void BeginPlay() override;




};
