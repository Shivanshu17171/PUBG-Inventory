// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Weapon/Pistol.h"

TArray<EWeaponSlot> APistol::GetAllowedSlots() const
{
	return { EWeaponSlot::Pistol };
}

void APistol::Fire()
{
	// Fire logic comes in the fire step
}
