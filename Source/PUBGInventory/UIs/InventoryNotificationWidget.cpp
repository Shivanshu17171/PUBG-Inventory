// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/InventoryNotificationWidget.h"
#include "ActorComponents/InventoryComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/VerticalBoxSlot.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "UIs/InventoryUISettings.h"
#include "UIs/InventoryUIStyle.h"
#include "HAL/PlatformTime.h"

void UInventoryNotificationWidget::InitWidget(UInventoryComponent* InInventoryComponent)
{
	UnbindEvents();
	InventoryComponent = InInventoryComponent;
	if (InventoryComponent)
	{
		InventoryComponent->OnInventoryMessage.AddDynamic(this, &UInventoryNotificationWidget::HandleInventoryMessage);
	}
}

void UInventoryNotificationWidget::NativeDestruct()
{
	UnbindEvents();
	Super::NativeDestruct();
}

void UInventoryNotificationWidget::UnbindEvents()
{
	if (!InventoryComponent) return;
	InventoryComponent->OnInventoryMessage.RemoveDynamic(this, &UInventoryNotificationWidget::HandleInventoryMessage);
}

void UInventoryNotificationWidget::HandleInventoryMessage(const FString& Message, FColor Color)
{
	if (!MessageList || !WidgetTree) return;

	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Text->SetText(FText::FromString(Message));

	FSlateFontInfo Font = Text->GetFont();
	Font.Size = FontSize;
	Font.TypefaceFontName = TEXT("Bold");
	Text->SetFont(Font);
	Text->SetColorAndOpacity(FSlateColor(FLinearColor(Color)));
	Text->SetShadowOffset(FVector2D(1.f, 1.f));
	Text->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.75f));

	// Each message sits in a small dark pill, outlined in its own color, so it reads over any background
	UWidget* Entry = Text;
	if (InventoryUIStyle::IsEnabled())
	{
		const UInventoryUISettings* Theme = UInventoryUISettings::Get();
		UBorder* Pill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Pill->SetBrush(FSlateRoundedBoxBrush(Theme->PanelColor, Theme->CornerRadius + 2.f,
			FLinearColor(Color) * FLinearColor(1.f, 1.f, 1.f, 0.6f), 1.f));
		Pill->SetBrushColor(FLinearColor::White);
		Pill->SetPadding(FMargin(12.f, 5.f));
		Pill->SetContent(Text);
		Entry = Pill;
	}

	UPanelSlot* PanelSlot = MessageList->AddChild(Entry);
	if (UVerticalBoxSlot* BoxSlot = Cast<UVerticalBoxSlot>(PanelSlot))
	{
		// Gap between pills; pills only as wide as their text
		BoxSlot->SetPadding(FMargin(0.f, 2.f));
		BoxSlot->SetHorizontalAlignment(HAlign_Center);
	}

	// Real time, so messages also fade while the game is paused
	Messages.Add({ Entry, FPlatformTime::Seconds() });

	// Too many: the oldest goes first
	while (Messages.Num() > MaxMessages)
	{
		if (UWidget* Oldest = Messages[0].Entry.Get()) Oldest->RemoveFromParent();
		Messages.RemoveAt(0);
	}
}

void UInventoryNotificationWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const double Now = FPlatformTime::Seconds();
	for (int32 Index = Messages.Num() - 1; Index >= 0; --Index)
	{
		UWidget* Entry = Messages[Index].Entry.Get();
		const double Age = Now - Messages[Index].StartTime;

		if (!Entry || Age >= MessageDuration + FadeDuration)
		{
			if (Entry) Entry->RemoveFromParent();
			Messages.RemoveAt(Index);
			continue;
		}

		const float Opacity = Age <= MessageDuration ? 1.f
			: 1.f - static_cast<float>((Age - MessageDuration) / FMath::Max(FadeDuration, KINDA_SMALL_NUMBER));
		Entry->SetRenderOpacity(Opacity);
	}
}
