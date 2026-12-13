// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enums/ThrowableType.h"
#include "ThrownProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;
class UThrowableData;
class UHealthComponent;

/**
 * A thrown grenade or molotov in flight. Shared part: the throw arc, bouncing, the fuse, the effect and sound.
 * Each type is a small child class that only fills in ApplyEffect: Items/Throwables/FragProjectile, SmokeProjectile,
 * StunProjectile and MolotovProjectile.
 * Spawned by UInventoryComponent::ThrowReadyThrowable with the item's data; all numbers come from UThrowableData.
 */
UCLASS(Abstract)
class PUBGINVENTORY_API AThrownProjectile : public AActor
{
	GENERATED_BODY()

public:
	AThrownProjectile();

	/** Call before FinishSpawning: the item's data and the throw velocity */
	void InitThrow(UThrowableData* InData, const FVector& InVelocity);

	/** The C++ class used for a type when the data asset has no Thrown Class */
	static TSubclassOf<AThrownProjectile> GetDefaultClassFor(EThrowableType Type);

	UThrowableData* GetThrowableData() const { return ThrowableData; }

protected:
	virtual void BeginPlay() override;

	/** Goes off: effect and sound, then ApplyEffect, then the actor stays for GetLingerTime (smoke, fire) */
	void Detonate();

	/** What this type does where it went off */
	virtual void ApplyEffect() {}

	/** Seconds the actor (and its attached effect) stays after going off */
	virtual float GetLingerTime() const { return 0.f; }

	/** True: the particle effect is attached to this actor and lasts GetLingerTime (smoke, fire) */
	virtual bool HasLingeringEffect() const { return false; }

	/** Color of the debug sphere drawn when the data has no particle effect */
	virtual FColor GetDebugColor() const { return FColor::Orange; }

	/** Every actor with a Health Component inside Radius, optionally only those in line of sight */
	TArray<UHealthComponent*> FindHealthInRadius(float Radius, bool bNeedLineOfSight) const;

	/** True if nothing blocks the line from here to the actor */
	bool HasLineOfSightTo(const AActor* Target) const;

	UPROPERTY(VisibleAnywhere, Category = "Throwable")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Throwable")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Throwable")
	TObjectPtr<UProjectileMovementComponent> Movement;

	UPROPERTY(Transient)
	TObjectPtr<UThrowableData> ThrowableData;

	bool bDetonated = false;

private:
	UFUNCTION()
	void HandleBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity);

	FTimerHandle FuseTimer;
};
