// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemData/PInstantHealData.h"
#include "ActorComponents/HealthComponent.h"

bool UPInstantHealData::CanApplyEffect(const UHealthComponent* Health, FString& OutReason) const
{
	const float Cap = FMath::Min(HealthCap, Health->GetMaxHealth());
	if (Health->GetHealth() >= Cap)
	{
		OutReason = FString::Printf(TEXT("Can't use %s: health is already %.0f or more"), *ItemName.ToString(), Cap);
		return false;
	}
	return true;
}

void UPInstantHealData::GetDetailLines(TArray<FText>& OutLines) const
{
	// Effect first, then the use time from the base class
	OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "InstantHeal", "Heals +{0} HP, up to {1}"),
		FText::AsNumber(FMath::RoundToInt32(TotalHeal)), FText::AsNumber(FMath::RoundToInt32(HealthCap))));
	Super::GetDetailLines(OutLines);
}

bool UPInstantHealData::ApplyEffect(UHealthComponent* Health) const
{
	return Health->Heal(TotalHeal, HealthCap) > 0.f;
}

UPInstantHealData::UPInstantHealData()
{
	bItemIsStackable = true;
	ItemStackSize = 0;
	ItemWeight = 2.f;
	UseTime = 4.f;
	AutoPickupLimit = 5;
}
