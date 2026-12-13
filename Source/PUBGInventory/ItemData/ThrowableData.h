// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/CoreItemData.h"
#include "Enums/ThrowableType.h"
#include "ThrowableData.generated.h"

class AThrownProjectile;
class UParticleSystem;
class USoundBase;

/**
 * Throwable stored in the bag (frag, smoke, stun, molotov). Stacks and weighs like heals and ammo.
 * G throws the ready one (right-click > Use in the bag makes a throwable the ready one).
 * New assets start as a frag. Changing Throwable Type in the editor fills in that type's PUBG-like values
 * (weight, fuse, radius, damage, duration); edit them afterwards as you like. A number set to 0 also falls back to
 * the type's default.
 */
UCLASS()
class PUBGINVENTORY_API UThrowableData : public UCoreItemData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Throwable")
	EThrowableType ThrowableType = EThrowableType::Frag;

	/**
	 * Auto-pickup keeps picking this throwable up until the bag holds this many (0 = never auto-pick).
	 * More can still be picked up with F or from the nearby list.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup", meta = (ClampMin = "0"))
	int32 AutoPickupLimit = 3;

	/** Actor spawned when thrown. Empty: the C++ class for the Throwable Type (frag, smoke, stun, molotov). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Throw")
	TSubclassOf<AThrownProjectile> ThrownClass;

	/** Throw speed in cm/s (0 = 1500) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Throw", meta = (ClampMin = "0"))
	float ThrowSpeed = 1500.f;

	/** Seconds from the throw to the effect (0 = frag 5, smoke 3, stun 2.5). The molotov goes off when it hits something. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (ClampMin = "0"))
	float FuseTime = 5.f;

	/** Effect radius in cm (0 = frag 600, smoke 700, stun 1000, molotov 350) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (ClampMin = "0"))
	float EffectRadius = 600.f;

	/** Frag: damage at the center, less further out (0 = 150). Molotov: damage per second in the fire (0 = 12). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (ClampMin = "0"))
	float Damage = 150.f;

	/** Smoke: how long the cloud stays (0 = 40 s). Molotov: how long the fire burns (0 = 10 s). Stun: longest blind time (0 = 5 s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (ClampMin = "0"))
	float EffectDuration = 0.f;

	/** Optional particle effect where it goes off (e.g. Starter Content P_Explosion, P_Smoke, P_Fire) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	TObjectPtr<UParticleSystem> DetonateEffect;

	/** Optional sound where it goes off (e.g. Starter Content Explosion01) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	TObjectPtr<USoundBase> DetonateSound;

	float GetThrowSpeed() const;
	float GetFuseTime() const;
	float GetEffectRadius() const;
	float GetDamage() const;
	float GetEffectDuration() const;
	bool DetonatesOnImpact() const { return ThrowableType == EThrowableType::Molotov; }

	/** Shows "Use" in the bag menu: makes this the throwable G throws */
	virtual bool CanBeUsed() const override { return true; }

	virtual void GetDetailLines(TArray<FText>& OutLines) const override;

	UThrowableData();

	/** Fills weight and effect numbers with the defaults for the Throwable Type */
	void ApplyTypeDefaults();

	/** Assets made before these defaults existed: a non-frag type still holding the frag numbers gets its own */
	virtual void PostLoad() override;

#if WITH_EDITOR
	/** Changing Throwable Type in the editor fills in its default values */
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
};
