// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemData/PSlowHealData.h"
#include "ActorComponents/HealthComponent.h"

bool UPSlowHealData::CanApplyEffect(const UHealthComponent* Health, FString& OutReason) const
{
	if (Health->GetBoost() >= Health->GetMaxBoost())
	{
		OutReason = FString::Printf(TEXT("Can't use %s: boost is already full"), *ItemName.ToString());
		return false;
	}
	return true;
}

void UPSlowHealData::GetDetailLines(TArray<FText>& OutLines) const
{
	OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "Boost", "Boost +{0} (heals slowly while it lasts)"),
		FText::AsNumber(FMath::RoundToInt32(BoostAmount))));
	Super::GetDetailLines(OutLines);
}

bool UPSlowHealData::ApplyEffect(UHealthComponent* Health) const
{
	return Health->AddBoost(BoostAmount) > 0.f;
}

UPSlowHealData::UPSlowHealData()
{
	bItemIsStackable = true;
	ItemStackSize = 0;
	ItemWeight = 4.f;
	UseTime = 4.f;
	AutoPickupLimit = 5;
}
