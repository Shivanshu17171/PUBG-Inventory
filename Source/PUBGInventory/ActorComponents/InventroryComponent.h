// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventroryComponent.generated.h"

class AItemDefinition;
class ABag;
USTRUCT(BlueprintType)
struct FInventoryUpdateData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CurrentBagCount;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CurrentPrimaryGunCount;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CurrentSecondaryGunCount;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHasBag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxBagSpace;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float TotalWeightCarried;
};


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PUBGINVENTORY_API UInventroryComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UInventroryComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	

	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY()
	class APUBGInventoryCharacter* PUBGInventoryCharacter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UInventoryData* InventoryData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FInventoryUpdateData InventoryUpdateData;

	UFUNCTION()
	void OnItemOverlap(AActor* OtherActor);

	UFUNCTION()
	EItemType GetItemType(AItemDefinition* OtherActor);

	UFUNCTION()
	void OnPlayerOverlapBag(AItemDefinition* BagItem);

	UFUNCTION()
	void OnPlayerPickupBag(ABag* BagItem);

	UFUNCTION(BlueprintCallable)
	void AttachItemToPlayer(AItemDefinition* Item);

	UFUNCTION(BlueprintCallable)
	void DetachItemFromPlayer(AItemDefinition* Item);
	
	void DropBag(ABag* BagItem);

	TMap<int32, AItemDefinition*> ItemMap;

};
