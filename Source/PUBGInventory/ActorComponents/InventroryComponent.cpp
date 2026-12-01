// Fill out your copyright notice in the Description page of Project Settings.

#include "PUBGInventoryCharacter.h"
#include "ItemDefinition/ItemDefinition.h"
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
		UE_LOG(LogTemp, Error, TEXT("%s"), *UEnum::GetValueAsString(OverlappedActor->ItemType));
	}
}

