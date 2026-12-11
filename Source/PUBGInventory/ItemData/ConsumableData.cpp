// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemData/ConsumableData.h"
#include "ActorComponents/InventoryComponent.h"
#include "ActorComponents/HealthComponent.h"
#include "GameFramework/Actor.h"

UHealthComponent* UConsumableData::GetHealth(const UInventoryComponent* Inventory)
{
	const AActor* Owner = Inventory ? Inventory->GetOwner() : nullptr;
	return Owner ? Owner->FindComponentByClass<UHealthComponent>() : nullptr;
}

bool UConsumableData::CanUseNow(UInventoryComponent* Inventory, FString& OutReason) const
{
	const UHealthComponent* Health = GetHealth(Inventory);
	if (!Health)
	{
		OutReason = TEXT("No Health Component on the player");
		return false;
	}
	if (Health->IsDead())
	{
		OutReason = TEXT("Can't use items while dead");
		return false;
	}
	return CanApplyEffect(Health, OutReason);
}

void UConsumableData::GetDetailLines(TArray<FText>& OutLines) const
{
	Super::GetDetailLines(OutLines);
	FNumberFormattingOptions OneDecimal;
	OneDecimal.MaximumFractionalDigits = 1;
	OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "UseTime", "Use time: {0} s"), FText::AsNumber(UseTime, &OneDecimal)));
}

bool UConsumableData::UseItem(UInventoryComponent* Inventory) const
{
	UHealthComponent* Health = GetHealth(Inventory);
	return Health && ApplyEffect(Health);
}
