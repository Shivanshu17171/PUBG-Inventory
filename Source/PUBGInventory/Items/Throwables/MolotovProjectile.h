// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/ThrownProjectile.h"
#include "MolotovProjectile.generated.h"

/** Molotov: breaks on impact and leaves fire that hurts anything standing in it. Armor does not help. */
UCLASS()
class PUBGINVENTORY_API AMolotovProjectile : public AThrownProjectile
{
	GENERATED_BODY()

protected:
	virtual void ApplyEffect() override;
	virtual float GetLingerTime() const override;
	virtual bool HasLingeringEffect() const override { return true; }
	virtual FColor GetDebugColor() const override { return FColor(255, 120, 0); }

private:
	/** Damage to everything in the fire, every BurnInterval seconds */
	void Burn();

	FTimerHandle BurnTimer;
	static constexpr float BurnInterval = 0.5f;
};
