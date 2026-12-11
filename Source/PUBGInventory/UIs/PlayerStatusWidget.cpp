// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/PlayerStatusWidget.h"
#include "UIs/InventoryUISettings.h"
#include "UIs/InventoryUIStyle.h"
#include "ActorComponents/HealthComponent.h"
#include "Components/Border.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UPlayerStatusWidget::InitWidget(UHealthComponent* InHealthComponent)
{
	UnbindEvents();
	HealthComponent = InHealthComponent;

	if (HealthComponent)
	{
		HealthComponent->OnHealthChanged.AddDynamic(this, &UPlayerStatusWidget::HandleHealthChanged);
		HealthComponent->OnBoostChanged.AddDynamic(this, &UPlayerStatusWidget::HandleBoostChanged);
		HandleHealthChanged(HealthComponent->GetHealth(), HealthComponent->GetMaxHealth());
		HandleBoostChanged(HealthComponent->GetBoost(), HealthComponent->GetMaxBoost());
	}
}

void UPlayerStatusWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	const UInventoryUISettings* Theme = UInventoryUISettings::Get();
	InventoryUIStyle::StylePanel(StatusBackground);
	InventoryUIStyle::StyleBarFill(HealthBar, Theme->HealthColor);
	InventoryUIStyle::StyleBarFill(BoostBar, Theme->AccentColor);
	InventoryUIStyle::StyleText(HealthText, EInventoryTextStyle::Body);
}

void UPlayerStatusWidget::NativeDestruct()
{
	UnbindEvents();
	Super::NativeDestruct();
}

void UPlayerStatusWidget::UnbindEvents()
{
	if (!HealthComponent) return;
	HealthComponent->OnHealthChanged.RemoveDynamic(this, &UPlayerStatusWidget::HandleHealthChanged);
	HealthComponent->OnBoostChanged.RemoveDynamic(this, &UPlayerStatusWidget::HandleBoostChanged);
}

void UPlayerStatusWidget::HandleHealthChanged(float CurrentHealth, float MaxHealth)
{
	const float Fraction = MaxHealth > 0.f ? FMath::Clamp(CurrentHealth / MaxHealth, 0.f, 1.f) : 0.f;
	const UInventoryUISettings* Theme = UInventoryUISettings::Get();

	if (HealthBar)
	{
		HealthBar->SetPercent(Fraction);
		if (InventoryUIStyle::IsEnabled())
		{
			HealthBar->SetFillColorAndOpacity(Fraction <= Theme->LowHealthFraction ? Theme->DangerColor : Theme->HealthColor);
		}
	}

	if (HealthText)
	{
		// Round up so 0.4 health still reads 1, not 0 (0 only when dead)
		HealthText->SetText(FText::AsNumber(FMath::CeilToInt32(CurrentHealth)));
	}
}

void UPlayerStatusWidget::HandleBoostChanged(float CurrentBoost, float MaxBoost)
{
	if (BoostBar)
	{
		BoostBar->SetPercent(MaxBoost > 0.f ? FMath::Clamp(CurrentBoost / MaxBoost, 0.f, 1.f) : 0.f);
	}
}
