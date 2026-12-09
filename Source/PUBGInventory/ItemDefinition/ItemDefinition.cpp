// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemDefinition/ItemDefinition.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ItemData/CoreItemData.h"

// Sets default values
AItemDefinition::AItemDefinition()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBox"));
	CollisionBox->SetupAttachment(Mesh);
	CollisionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CollisionBox->SetCollisionResponseToAllChannels(ECR_Overlap);
}

void AItemDefinition::BeginPlay()
{
	Super::BeginPlay();
	UpdateMeshFromData();
}

UCoreItemData* AItemDefinition::GetItemData() const
{
	return nullptr;
}

bool AItemDefinition::SetItemData(UCoreItemData* NewData)
{
	if (!ApplyItemData(NewData)) return false;
	UpdateMeshFromData();
	return true;
}

bool AItemDefinition::ApplyItemData(UCoreItemData* NewData)
{
	// The base item has no data variable
	return false;
}

void AItemDefinition::UpdateMeshFromData()
{
	const UCoreItemData* ItemData = GetItemData();
	if (IsValid(Mesh) && IsValid(ItemData) && ItemData->ItemMesh)
	{
		Mesh->SetStaticMesh(ItemData->ItemMesh);
	}
}






