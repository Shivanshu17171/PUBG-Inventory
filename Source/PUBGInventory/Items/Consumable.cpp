// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Consumable.h"
#include "ItemData/ConsumableData.h"
#include "Components/StaticMeshComponent.h"

void AConsumable::BeginPlay()
{
	Super::BeginPlay();
	SetItemMesh();
}

void AConsumable::SetItemMesh()
{
	// Keep a mesh set by hand on the Blueprint if the data asset has none
	if (Mesh && ConsumableData && ConsumableData->ItemMesh)
	{
		Mesh->SetStaticMesh(ConsumableData->ItemMesh);
	}
}
