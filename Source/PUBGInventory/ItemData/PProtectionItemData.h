// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemData/CoreItemData.h"
#include "Enums/ArmorType.h"
#include "PProtectionItemData.generated.h"


/**
 * 
 */
UCLASS()
class PUBGINVENTORY_API UPProtectionItemData : public UCoreItemData
{
	GENERATED_BODY()
public:
	
	/** Durability when new (helmet 80 / 150 / 230, vest 200 / 220 / 250 by level; filled in when Level or Armor Type changes) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TotalShieldMultiplier = 200;

	

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EArmorType ArmorType = EArmorType::Vest;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Level = 1;

	/**
	 * Part of the damage this armor absorbs, 0 to 1 (0.4 = takes 40% off). 0 = PUBG value for the level:
	 * level 1 30%, level 2 40%, level 3 55%. Durability (Total Shield Multiplier) goes down by the damage of each hit;
	 * at 0 the armor is broken and absorbs nothing.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0", ClampMax = "1"))
	float DamageReduction = 0.3f;

	/** DamageReduction, or the level's default when it is 0 */
	float GetDamageReduction() const;

	/** Sets durability and damage reduction for the Level and Armor Type */
	void ApplyLevelDefaults();

#if WITH_EDITOR
	/** Changing the type/level in the editor fills in its default values */
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	virtual void GetDetailLines(TArray<FText>& OutLines) const override;





	


};
