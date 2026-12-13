// Fill out your copyright notice in the Description page of Project Settings.


#include "ActorComponents/HealthComponent.h"
#include "ActorComponents/InventoryComponent.h"
#include "GameFramework/Actor.h"

UHealthComponent::UHealthComponent()
{
	// Ticks only while boost is draining (turned on by SetBoost)
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	CurrentHealth = MaxHealth;
	CurrentBoost = 0.f;

	// Widgets created before this (the HUD) get the real starting values
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
	OnBoostChanged.Broadcast(CurrentBoost, MaxBoost);
}

void UHealthComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (CurrentBoost <= 0.f || IsDead())
	{
		SetComponentTickEnabled(false);
		return;
	}

	// Boost heals up to full health (no cap) while it drains
	if (CurrentHealth < MaxHealth) SetHealth(CurrentHealth + BoostHealPerSecond * DeltaTime);
	SetBoost(CurrentBoost - BoostDrainPerSecond * DeltaTime);
}

float UHealthComponent::ApplyDamage(float Amount, EPUBGDamageType DamageType)
{
	if (Amount <= 0.f || IsDead()) return 0.f;

	// Armor first: the equipped vest or helmet takes part of the hit
	if (UInventoryComponent* Inventory = GetOwner() ? GetOwner()->FindComponentByClass<UInventoryComponent>() : nullptr)
	{
		Amount = Inventory->AbsorbDamage(Amount, DamageType);
		if (Amount <= 0.f) return 0.f;
	}

	const float Before = CurrentHealth;
	SetHealth(CurrentHealth - Amount);
	if (IsDead())
	{
		SetBoost(0.f);
		OnDeath.Broadcast();
	}
	return Before - CurrentHealth;
}

float UHealthComponent::Heal(float Amount, float HealthCap)
{
	if (Amount <= 0.f || IsDead()) return 0.f;

	const float Cap = HealthCap > 0.f ? FMath::Min(HealthCap, MaxHealth) : MaxHealth;
	if (CurrentHealth >= Cap) return 0.f;

	const float Before = CurrentHealth;
	SetHealth(FMath::Min(CurrentHealth + Amount, Cap));
	return CurrentHealth - Before;
}

float UHealthComponent::AddBoost(float Amount)
{
	if (Amount <= 0.f || IsDead()) return 0.f;

	const float Before = CurrentBoost;
	SetBoost(CurrentBoost + Amount);
	return CurrentBoost - Before;
}

void UHealthComponent::SetHealth(float NewHealth)
{
	NewHealth = FMath::Clamp(NewHealth, 0.f, MaxHealth);
	if (FMath::IsNearlyEqual(NewHealth, CurrentHealth)) return;
	CurrentHealth = NewHealth;
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}

void UHealthComponent::SetBoost(float NewBoost)
{
	NewBoost = FMath::Clamp(NewBoost, 0.f, MaxBoost);
	if (FMath::IsNearlyEqual(NewBoost, CurrentBoost)) return;
	CurrentBoost = NewBoost;
	SetComponentTickEnabled(CurrentBoost > 0.f);
	OnBoostChanged.Broadcast(CurrentBoost, MaxBoost);
}
