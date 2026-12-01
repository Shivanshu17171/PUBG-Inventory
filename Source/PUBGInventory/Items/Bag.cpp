// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Bag.h"
#include "ItemData/PBagData.h"

void ABag::BeginPlay()
{
	Super::BeginPlay();
	SetItemMesh();

}

void ABag::SetItemMesh()
{
	Mesh->SetStaticMesh(BagData->ItemMesh);
}

