#pragma once

#include "CoreMinimal.h"
#include "ConsumableType.generated.h"

UENUM(BlueprintType)
enum class EConsumableType : uint8
{
    Instant,
    Duration,

};