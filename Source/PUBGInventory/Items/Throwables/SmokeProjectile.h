// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/ThrownProjectile.h"
#include "SmokeProjectile.generated.h"

/** Smoke grenade: a cloud that stays for the effect duration. No damage. */
UCLASS()
class PUBGINVENTORY_API ASmokeProjectile : public AThrownProjectile
{
	GENERATED_BODY()

protected:
	virtual float GetLingerTime() const override;
	virtual bool HasLingeringEffect() const override { return true; }
	virtual FColor GetDebugColor() const override { return FColor(200, 200, 200); }
};
