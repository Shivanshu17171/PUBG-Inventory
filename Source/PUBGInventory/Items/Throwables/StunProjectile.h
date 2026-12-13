// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/ThrownProjectile.h"
#include "StunProjectile.generated.h"

/** Stun grenade: flashes the screen white for players nearby; longer when close and looking at it. */
UCLASS()
class PUBGINVENTORY_API AStunProjectile : public AThrownProjectile
{
	GENERATED_BODY()

protected:
	virtual void ApplyEffect() override;
	virtual FColor GetDebugColor() const override { return FColor::White; }
};
