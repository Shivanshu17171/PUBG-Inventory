// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemDefinition/ItemDefinition.h"
#include "Throwable.generated.h"

/** Throwable pile in the world (grenades, molotovs). The pile size is CurrentItemCount. */
UCLASS()
class PUBGINVENTORY_API AThrowable : public AItemDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UThrowableData* ThrowableData;

	virtual UCoreItemData* GetItemData() const override;

protected:
	virtual bool ApplyItemData(UCoreItemData* NewData) override;
};
