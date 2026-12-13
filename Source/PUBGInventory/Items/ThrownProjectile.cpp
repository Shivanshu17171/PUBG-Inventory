// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/ThrownProjectile.h"
#include "ItemData/ThrowableData.h"
#include "Items/Throwables/FragProjectile.h"
#include "Items/Throwables/SmokeProjectile.h"
#include "Items/Throwables/StunProjectile.h"
#include "Items/Throwables/MolotovProjectile.h"
#include "ActorComponents/HealthComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "TimerManager.h"
#include "DrawDebugHelpers.h"

AThrownProjectile::AThrownProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(8.f);
	Collision->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	// Bounce off the world, pass through characters (a grenade should not stop on the thrower)
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	RootComponent = Collision;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->UpdatedComponent = Collision;
	Movement->bShouldBounce = true;
	Movement->Bounciness = 0.35f;
	Movement->Friction = 0.4f;
	Movement->ProjectileGravityScale = 1.f;
	Movement->bRotationFollowsVelocity = false;
}

void AThrownProjectile::InitThrow(UThrowableData* InData, const FVector& InVelocity)
{
	ThrowableData = InData;
	Movement->Velocity = InVelocity;
}

TSubclassOf<AThrownProjectile> AThrownProjectile::GetDefaultClassFor(EThrowableType Type)
{
	switch (Type)
	{
	case EThrowableType::Smoke:   return ASmokeProjectile::StaticClass();
	case EThrowableType::Stun:    return AStunProjectile::StaticClass();
	case EThrowableType::Molotov: return AMolotovProjectile::StaticClass();
	default:                      return AFragProjectile::StaticClass();
	}
}

void AThrownProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (ThrowableData && ThrowableData->ItemMesh) Mesh->SetStaticMesh(ThrowableData->ItemMesh);
	Movement->OnProjectileBounce.AddDynamic(this, &AThrownProjectile::HandleBounce);

	// Molotov: on impact. Others: after the fuse time.
	if (!ThrowableData || !ThrowableData->DetonatesOnImpact())
	{
		const float Fuse = ThrowableData ? ThrowableData->GetFuseTime() : 3.f;
		GetWorldTimerManager().SetTimer(FuseTimer, this, &AThrownProjectile::Detonate, FMath::Max(Fuse, 0.05f), false);
	}

	// Never stays forever (fell out of the world, etc.)
	SetLifeSpan(60.f);
}

void AThrownProjectile::HandleBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity)
{
	if (ThrowableData && ThrowableData->DetonatesOnImpact()) Detonate();
}

void AThrownProjectile::Detonate()
{
	if (bDetonated) return;
	bDetonated = true;
	GetWorldTimerManager().ClearTimer(FuseTimer);

	Movement->StopMovementImmediately();
	Movement->Deactivate();
	Mesh->SetVisibility(false);

	const FVector Location = GetActorLocation();
	const float Linger = GetLingerTime();

	if (ThrowableData && ThrowableData->DetonateSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ThrowableData->DetonateSound, Location);
	}

	if (ThrowableData && ThrowableData->DetonateEffect)
	{
		if (HasLingeringEffect())
		{
			UGameplayStatics::SpawnEmitterAttached(ThrowableData->DetonateEffect, Collision);
		}
		else
		{
			UGameplayStatics::SpawnEmitterAtLocation(this, ThrowableData->DetonateEffect, Location);
		}
	}
	else
	{
		// No particle effect set yet: show the effect area so it can be tested
		const float Radius = ThrowableData ? ThrowableData->GetEffectRadius() : 300.f;
		DrawDebugSphere(GetWorld(), Location, Radius, 24, GetDebugColor(), false, FMath::Max(Linger, 1.5f), 0, 2.f);
	}

	ApplyEffect();

	if (Linger > 0.f) SetLifeSpan(Linger);
	else SetLifeSpan(0.1f);
}

bool AThrownProjectile::HasLineOfSightTo(const AActor* Target) const
{
	if (!Target) return false;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ThrowableLineOfSight), false, this);
	Params.AddIgnoredActor(Target);
	const FVector Start = GetActorLocation() + FVector(0.f, 0.f, 20.f);
	return !GetWorld()->LineTraceTestByChannel(Start, Target->GetActorLocation(), ECC_Visibility, Params);
}

TArray<UHealthComponent*> AThrownProjectile::FindHealthInRadius(float Radius, bool bNeedLineOfSight) const
{
	TArray<UHealthComponent*> Result;
	if (Radius <= 0.f) return Result;

	FCollisionObjectQueryParams ObjectTypes;
	ObjectTypes.AddObjectTypesToQuery(ECC_Pawn);
	ObjectTypes.AddObjectTypesToQuery(ECC_PhysicsBody);
	ObjectTypes.AddObjectTypesToQuery(ECC_WorldDynamic);

	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity, ObjectTypes,
		FCollisionShape::MakeSphere(Radius), FCollisionQueryParams(SCENE_QUERY_STAT(ThrowableOverlap), false, this));

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		UHealthComponent* Health = Actor ? Actor->FindComponentByClass<UHealthComponent>() : nullptr;
		if (!Health || Result.Contains(Health)) continue;
		if (bNeedLineOfSight && !HasLineOfSightTo(Actor)) continue;
		Result.Add(Health);
	}
	return Result;
}
