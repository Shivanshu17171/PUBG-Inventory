// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Throwables/StunProjectile.h"
#include "ItemData/ThrowableData.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"

void AStunProjectile::ApplyEffect()
{
	if (!ThrowableData) return;
	const float Radius = ThrowableData->GetEffectRadius();
	const float MaxBlind = ThrowableData->GetEffectDuration();

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn || !PC->PlayerCameraManager) continue;

		const float Distance = FVector::Dist(GetActorLocation(), Pawn->GetActorLocation());
		if (Distance > Radius || !HasLineOfSightTo(Pawn)) continue;

		// Closer and looking at it: longer. Looking away still blinds a little.
		FVector ViewLocation;
		FRotator ViewRotation;
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
		const FVector ToGrenade = (GetActorLocation() - ViewLocation).GetSafeNormal();
		const float Facing = FMath::GetMappedRangeValueClamped(FVector2D(-1.f, 1.f), FVector2D(0.3f, 1.f),
			FVector::DotProduct(ViewRotation.Vector(), ToGrenade));
		const float Strength = FMath::Clamp(1.f - Distance / Radius, 0.2f, 1.f) * Facing;

		PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, FMath::Max(MaxBlind * Strength, 0.5f), FLinearColor::White, true, false);
	}
}
