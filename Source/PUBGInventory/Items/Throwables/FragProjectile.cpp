// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Throwables/FragProjectile.h"
#include "ActorComponents/HealthComponent.h"
#include "ItemData/ThrowableData.h"
#include "GameFramework/Actor.h"

void AFragProjectile::ApplyEffect()
{
	if (!ThrowableData) return;
	const float Radius = ThrowableData->GetEffectRadius();
	const float MaxDamage = ThrowableData->GetDamage();

	for (UHealthComponent* Health : FindHealthInRadius(Radius, true))
	{
		// Full damage at the center, none at the edge
		const float Distance = FVector::Dist(GetActorLocation(), Health->GetOwner()->GetActorLocation());
		const float Falloff = FMath::Clamp(1.f - Distance / Radius, 0.f, 1.f);
		Health->ApplyDamage(MaxDamage * Falloff, EPUBGDamageType::Explosion);
	}
}
