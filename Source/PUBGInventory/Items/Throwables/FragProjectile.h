// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/ThrownProjectile.h"
#include "FragProjectile.generated.h"

/** Frag grenade: damage around it, less further out, blocked by walls. The vest absorbs part of it. */
UCLASS()
class PUBGINVENTORY_API AFragProjectile : public AThrownProjectile
{
	GENERATED_BODY()

protected:
	virtual void ApplyEffect() override;
	virtual FColor GetDebugColor() const override { return FColor::Red; }
};
