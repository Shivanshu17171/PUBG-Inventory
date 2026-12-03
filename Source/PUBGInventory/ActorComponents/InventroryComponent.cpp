// Fill out your copyright notice in the Description page of Project Settings.

#include "PUBGInventoryCharacter.h"
#include "ItemDefinition/ItemDefinition.h"
#include "ItemData/InventoryData.h"
#include "Items/Bag.h"
#include "ItemData/PBagData.h"
#include "ActorComponents/InventroryComponent.h"


UInventroryComponent::UInventroryComponent()
{	
	PrimaryComponentTick.bCanEverTick = true;
}

void UInventroryComponent::BeginPlay()
{
	Super::BeginPlay();
	PUBGInventoryCharacter = Cast<APUBGInventoryCharacter>(GetOwner());

	if (PUBGInventoryCharacter)
	{
		PUBGInventoryCharacter->OnItemOverlap.AddDynamic(this, &UInventroryComponent::OnItemOverlap);
	}	
}

// Called every frame
void UInventroryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);	
}

void UInventroryComponent::OnItemOverlap(AActor* OtherActor)
{
	AItemDefinition* OverlappedActor = Cast<AItemDefinition>(OtherActor);
	if (OverlappedActor)
	{
		switch (GetItemType(OverlappedActor))
		{
		case EItemType::Bag:
			OnPlayerOverlapBag(OverlappedActor);
			break;
				
		case EItemType::Armor:
			break;

		
		case EItemType::Consumable:
			break;

		case EItemType::Weapon:
			break;


		default:
			break;
		}
	}
}

EItemType UInventroryComponent::GetItemType(AItemDefinition* OtherActor)
{
	return OtherActor->ItemType;
}

void UInventroryComponent::OnPlayerOverlapBag(AItemDefinition* BagItem)
{
	ABag* Bag = Cast<ABag>(BagItem);

	if (Bag)
	{
		if (InventoryUpdateData.bHasBag)
		{
			
		}

		OnPlayerPickupBag(Bag);
	}


}

void UInventroryComponent::OnPlayerPickupBag(ABag* BagItem)
{
	InventoryUpdateData.bHasBag = true;
	InventoryUpdateData.CurrentBagCount++;
	InventoryUpdateData.MaxBagSpace = BagItem->BagData->WeightThisBagCanCarry;
	AttachItemToPlayer(BagItem);	
	ItemMap.Add(ItemMap.Num() + 1 , BagItem);

}

void UInventroryComponent::AttachItemToPlayer(AItemDefinition* Item)
{
	if (PUBGInventoryCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("Attaching Item to Player: %s"), *Item->GetName());
    	Item->Mesh->AttachToComponent(PUBGInventoryCharacter->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, Item->AttachSocketName);
	}
}

void UInventroryComponent::DetachItemFromPlayer(AItemDefinition* Item)
{
	if (PUBGInventoryCharacter)
	{
		Item->Mesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	}
}

void UInventroryComponent::DropBag(ABag* BagItem)
{
	InventoryUpdateData.bHasBag = false;
	InventoryUpdateData.MaxBagSpace = 0;
	InventoryUpdateData.CurrentBagCount--;
	DetachItemFromPlayer(BagItem);
}

