// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

/** What caused the damage: decides which armor piece (if any) absorbs part of it */
UENUM(BlueprintType)
enum class EPUBGDamageType : uint8
{
	Body,		// hit to the body: the vest absorbs
	Head,		// hit to the head: the helmet absorbs
	Explosion,	// frag grenade: the vest absorbs
	Fire		// molotov fire: no armor helps
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChanged, float, CurrentHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBoostChanged, float, CurrentBoost, float, MaxBoost);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDeath);

/**
 * Player health and boost (PUBG style). Boost slowly heals while it drains back to 0.
 * Heal items call Heal() with their cap (e.g. 75); boost items call AddBoost().
 * Only ticks while there is boost.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PUBGINVENTORY_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthComponent();

	/**
	 * Takes health away. If the owner has an Inventory Component, the vest (Body, Explosion) or helmet (Head)
	 * absorbs part of it and loses durability. Returns the damage actually taken.
	 */
	UFUNCTION(BlueprintCallable, Category = "Health")
	float ApplyDamage(float Amount, EPUBGDamageType DamageType = EPUBGDamageType::Body);

	/**
	 * Heals up to HealthCap (<= 0 means MaxHealth). Never lowers health.
	 * Returns the health actually added (0 if health is already at or above the cap).
	 */
	UFUNCTION(BlueprintCallable, Category = "Health")
	float Heal(float Amount, float HealthCap = 0.f);

	/** Adds boost, up to MaxBoost. Returns the boost actually added. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	float AddBoost(float Amount);

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetBoost() const { return CurrentBoost; }

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetMaxBoost() const { return MaxBoost; }

	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsDead() const { return CurrentHealth <= 0.f; }

	/** Health or max health changed */
	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnHealthChanged OnHealthChanged;

	/** Boost changed (also every tick while it drains) */
	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnBoostChanged OnBoostChanged;

	/** Health reached 0 */
	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnDeath OnDeath;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Health")
	float CurrentHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost", meta = (ClampMin = "1"))
	float MaxBoost = 100.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Boost")
	float CurrentBoost = 0.f;

	/** Health healed per second while there is boost */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost", meta = (ClampMin = "0"))
	float BoostHealPerSecond = 0.5f;

	/** Boost lost per second (100 boost lasts about 3 minutes at 0.55) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost", meta = (ClampMin = "0.01"))
	float BoostDrainPerSecond = 0.55f;

private:
	void SetHealth(float NewHealth);
	void SetBoost(float NewBoost);
};
