// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#pragma once

#include "CoreMinimal.h"
#include "InstantHealType.generated.h"

UENUM(BlueprintType)
enum class EInstantHealType : uint8
{
	Bandage,
	HealthKit,
	MedKit

};
