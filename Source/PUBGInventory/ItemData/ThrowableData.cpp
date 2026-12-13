// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemData/ThrowableData.h"

namespace
{
	/** Value if set, else the default for the type (Frag, Smoke, Stun, Molotov) */
	float PickByType(float Value, EThrowableType Type, float Frag, float Smoke, float Stun, float Molotov)
	{
		if (Value > 0.f) return Value;
		switch (Type)
		{
		case EThrowableType::Frag:    return Frag;
		case EThrowableType::Smoke:   return Smoke;
		case EThrowableType::Stun:    return Stun;
		case EThrowableType::Molotov: return Molotov;
		default:                      return Frag;
		}
	}
}

float UThrowableData::GetThrowSpeed() const { return ThrowSpeed > 0.f ? ThrowSpeed : 1500.f; }
float UThrowableData::GetFuseTime() const { return PickByType(FuseTime, ThrowableType, 5.f, 3.f, 2.5f, 0.f); }
float UThrowableData::GetEffectRadius() const { return PickByType(EffectRadius, ThrowableType, 600.f, 700.f, 1000.f, 350.f); }
float UThrowableData::GetDamage() const { return PickByType(Damage, ThrowableType, 150.f, 0.f, 0.f, 12.f); }
float UThrowableData::GetEffectDuration() const { return PickByType(EffectDuration, ThrowableType, 0.f, 40.f, 5.f, 10.f); }

void UThrowableData::GetDetailLines(TArray<FText>& OutLines) const
{
	Super::GetDetailLines(OutLines);
	OutLines.Add(StaticEnum<EThrowableType>()->GetDisplayNameTextByValue(static_cast<int64>(ThrowableType)));

	FNumberFormattingOptions OneDecimal;
	OneDecimal.MaximumFractionalDigits = 1;
	const FText RadiusM = FText::AsNumber(GetEffectRadius() / 100.f, &OneDecimal);

	switch (ThrowableType)
	{
	case EThrowableType::Frag:
		OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "FragInfo", "Up to {0} damage within {1} m, goes off after {2} s"),
			FText::AsNumber(FMath::RoundToInt32(GetDamage())), RadiusM, FText::AsNumber(GetFuseTime(), &OneDecimal)));
		break;
	case EThrowableType::Smoke:
		OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "SmokeInfo", "Smoke cloud {0} m wide for {1} s"),
			RadiusM, FText::AsNumber(FMath::RoundToInt32(GetEffectDuration()))));
		break;
	case EThrowableType::Stun:
		OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "StunInfo", "Blinds for up to {0} s within {1} m"),
			FText::AsNumber(GetEffectDuration(), &OneDecimal), RadiusM));
		break;
	case EThrowableType::Molotov:
		OutLines.Add(FText::Format(NSLOCTEXT("PUBGInventory", "MolotovInfo", "Fire {0} m wide for {1} s, {2} damage per second"),
			RadiusM, FText::AsNumber(FMath::RoundToInt32(GetEffectDuration())), FText::AsNumber(FMath::RoundToInt32(GetDamage()))));
		break;
	}
	OutLines.Add(NSLOCTEXT("PUBGInventory", "ThrowHint", "Use: make it ready, then G to throw"));
}

UThrowableData::UThrowableData()
{
	bItemIsStackable = true;
	ItemStackSize = 0;
	ApplyTypeDefaults();
}

void UThrowableData::ApplyTypeDefaults()
{
	ThrowSpeed = 1500.f;
	switch (ThrowableType)
	{
	case EThrowableType::Frag:    ItemWeight = 12.f; FuseTime = 5.f;  EffectRadius = 600.f;  Damage = 150.f; EffectDuration = 0.f;  break;
	case EThrowableType::Smoke:   ItemWeight = 14.f; FuseTime = 3.f;  EffectRadius = 700.f;  Damage = 0.f;   EffectDuration = 40.f; break;
	case EThrowableType::Stun:    ItemWeight = 12.f; FuseTime = 2.5f; EffectRadius = 1000.f; Damage = 0.f;   EffectDuration = 5.f;  break;
	case EThrowableType::Molotov: ItemWeight = 18.f; FuseTime = 0.f;  EffectRadius = 350.f;  Damage = 12.f;  EffectDuration = 10.f; break;
	}
}

void UThrowableData::PostLoad()
{
	Super::PostLoad();

	const bool bHasFragNumbers = FMath::IsNearlyEqual(FuseTime, 5.f) && FMath::IsNearlyEqual(EffectRadius, 600.f)
		&& FMath::IsNearlyEqual(Damage, 150.f);
	if (ThrowableType != EThrowableType::Frag && bHasFragNumbers && !HasAnyFlags(RF_ClassDefaultObject))
	{
		const float KeptWeight = ItemWeight;
		ApplyTypeDefaults();
		if (KeptWeight > 0.f && !FMath::IsNearlyEqual(KeptWeight, 12.f)) ItemWeight = KeptWeight; // keep a weight set by hand
	}
}

#if WITH_EDITOR
void UThrowableData::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (PropertyChangedEvent.GetMemberPropertyName() == GET_MEMBER_NAME_CHECKED(UThrowableData, ThrowableType)) ApplyTypeDefaults();
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif
