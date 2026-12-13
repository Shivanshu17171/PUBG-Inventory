// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Throwables/SmokeProjectile.h"
#include "ItemData/ThrowableData.h"

float ASmokeProjectile::GetLingerTime() const
{
	return ThrowableData ? ThrowableData->GetEffectDuration() : 40.f;
}
