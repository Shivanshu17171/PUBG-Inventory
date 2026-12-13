// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Throwables/MolotovProjectile.h"
#include "ItemData/ThrowableData.h"
#include "ActorComponents/HealthComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/Actor.h"

float AMolotovProjectile::GetLingerTime() const
{
	return ThrowableData ? ThrowableData->GetEffectDuration() : 10.f;
}

void AMolotovProjectile::ApplyEffect()
{
	// The fire sits on the ground under where the bottle broke
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MolotovGround), false, this);
	const FVector Start = GetActorLocation();
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, Start - FVector(0.f, 0.f, 500.f), ECC_Visibility, Params))
	{
		SetActorLocation(Hit.ImpactPoint + FVector(0.f, 0.f, 5.f));
	}

	Burn();
	GetWorldTimerManager().SetTimer(BurnTimer, this, &AMolotovProjectile::Burn, BurnInterval, true);
}

void AMolotovProjectile::Burn()
{
	if (!ThrowableData) return;
	const float DamagePerTick = ThrowableData->GetDamage() * BurnInterval;
	const float Radius = ThrowableData->GetEffectRadius();

	for (UHealthComponent* Health : FindHealthInRadius(Radius, false))
	{
		// Only what stands in the fire, not what is far above or below it
		const float Height = FMath::Abs(Health->GetOwner()->GetActorLocation().Z - GetActorLocation().Z);
		if (Height > 200.f) continue;
		Health->ApplyDamage(DamagePerTick, EPUBGDamageType::Fire);
	}
}
