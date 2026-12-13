// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/PlayerHUDWidget.h"
#include "UIs/NearbyItemsPanelWidget.h"
#include "UIs/InventoryNotificationWidget.h"
#include "UIs/PlayerStatusWidget.h"
#include "UIs/ItemUseWidget.h"
#include "ActorComponents/InventoryComponent.h"
#include "ItemData/CoreItemData.h"
#include "Blueprint/WidgetTree.h"
#include "ItemDefinition/ItemDefinition.h"
#include "UIs/InventoryUISettings.h"
#include "UIs/InventoryUIStyle.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "ItemData/ConsumableData.h"
#include "ItemData/ThrowableData.h"
#include "Engine/Texture2D.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "PUBGInventory.h"

void UPlayerHUDWidget::InitHUD(UInventoryComponent* InInventoryComponent)
{
	if (NearbyItemsPanel) NearbyItemsPanel->InitPanel(InInventoryComponent);
	if (NotificationPanel) NotificationPanel->InitWidget(InInventoryComponent);

	UnbindInventory();
	InventoryComponent = InInventoryComponent;
	if (InventoryComponent)
	{
		InventoryComponent->OnItemUseStarted.AddDynamic(this, &UPlayerHUDWidget::HandleItemUseStarted);
		InventoryComponent->OnItemUseEnded.AddDynamic(this, &UPlayerHUDWidget::HandleItemUseEnded);
		InventoryComponent->OnTargetedItemChanged.AddDynamic(this, &UPlayerHUDWidget::HandleTargetedItemChanged);
		InventoryComponent->OnQuickSlotsChanged.AddDynamic(this, &UPlayerHUDWidget::RefreshQuickUse);
		InventoryComponent->OnBagItemChanged.AddDynamic(this, &UPlayerHUDWidget::HandleBagItemChanged);
	}
	RefreshAimUI();
	RefreshQuickUse();
}

void UPlayerHUDWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (Crosshair && InventoryUIStyle::IsEnabled())
	{
		// A small round dot; no texture needed
		FSlateRoundedBoxBrush Dot(FLinearColor::White, CrosshairSize * 0.5f);
		Dot.ImageSize = FVector2D(CrosshairSize, CrosshairSize);
		Crosshair->SetBrush(Dot);
		Crosshair->SetColorAndOpacity(UInventoryUISettings::Get()->TextColor);
	}

	InventoryUIStyle::StyleText(InteractPromptText, EInventoryTextStyle::Body);
	InventoryUIStyle::StylePanel(Cast<UBorder>(InteractPrompt));
	FitPromptToText();
}

void UPlayerHUDWidget::FitPromptToText()
{
	// The prompt box grows with the text, so any item name fits ("Pick up Level 3 Military Vest x2")
	if (InteractPromptText)
	{
		InteractPromptText->SetAutoWrapText(false);
		if (UBorderSlot* TextSlot = Cast<UBorderSlot>(InteractPromptText->Slot))
		{
			TextSlot->SetHorizontalAlignment(HAlign_Fill);
			TextSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	// On a Canvas Panel, a fixed box size would clip long names: let the box take the size of its content
	UWidget* PromptRoot = InteractPrompt ? InteractPrompt.Get() : static_cast<UWidget*>(InteractPromptText.Get());
	if (UCanvasPanelSlot* CanvasSlot = PromptRoot ? Cast<UCanvasPanelSlot>(PromptRoot->Slot) : nullptr)
	{
		CanvasSlot->SetAutoSize(true);
	}
}

void UPlayerHUDWidget::HandleTargetedItemChanged(AItemDefinition* TargetedItem)
{
	RefreshAimUI();
}

void UPlayerHUDWidget::RefreshAimUI()
{
	const AItemDefinition* Aimed = InventoryComponent ? InventoryComponent->GetTargetedItem() : nullptr;
	const bool bShowPrompt = Aimed && !bInventoryOpen;

	if (Crosshair)
	{
		Crosshair->SetVisibility(bInventoryOpen ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		if (InventoryUIStyle::IsEnabled())
		{
			const UInventoryUISettings* Theme = UInventoryUISettings::Get();
			Crosshair->SetColorAndOpacity(Aimed ? Theme->AccentColor : Theme->TextColor);
		}
	}

	if (InteractPromptText && Aimed)
	{
		const UCoreItemData* Data = Aimed->GetItemData();
		const FText Name = (Data && !Data->ItemName.IsEmpty()) ? Data->ItemName : FText::FromString(Aimed->GetName());
		InteractPromptText->SetText(Aimed->CurrentItemCount > 1
			? FText::Format(INVTEXT("[F]  Pick up {0} x{1}"), Name, FText::AsNumber(Aimed->CurrentItemCount))
			: FText::Format(INVTEXT("[F]  Pick up {0}"), Name));
	}

	UWidget* PromptRoot = InteractPrompt ? InteractPrompt.Get() : static_cast<UWidget*>(InteractPromptText.Get());
	if (PromptRoot)
	{
		PromptRoot->SetVisibility(bShowPrompt ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

namespace
{
	/** First widget of this class in the HUD's own tree, or null */
	template <typename T>
	T* FindPanelByClass(UWidgetTree* Tree)
	{
		T* Found = nullptr;
		if (Tree)
		{
			Tree->ForEachWidget([&Found](UWidget* Child)
			{
				if (!Found) Found = Cast<T>(Child);
			});
		}
		return Found;
	}
}

void UPlayerHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// The names below bind automatically; a panel dropped in with its default name is found by its class instead
	if (!NearbyItemsPanel) NearbyItemsPanel = FindPanelByClass<UNearbyItemsPanelWidget>(WidgetTree);
	if (!NotificationPanel) NotificationPanel = FindPanelByClass<UInventoryNotificationWidget>(WidgetTree);
	if (!StatusPanel) StatusPanel = FindPanelByClass<UPlayerStatusWidget>(WidgetTree);
	if (!ItemUsePanel) ItemUsePanel = FindPanelByClass<UItemUseWidget>(WidgetTree);

	BuildQuickUseBar();

	if (!StatusPanel) UE_LOG(LogPUBGInventory, Warning, TEXT("%s has no PlayerStatus widget: no health bar"), *GetName());
	if (!ItemUsePanel) UE_LOG(LogPUBGInventory, Warning, TEXT("%s has no ItemUse widget: no use bar"), *GetName());
}

void UPlayerHUDWidget::NativeDestruct()
{
	UnbindInventory();
	Super::NativeDestruct();
}

void UPlayerHUDWidget::UnbindInventory()
{
	if (!InventoryComponent) return;
	InventoryComponent->OnItemUseStarted.RemoveDynamic(this, &UPlayerHUDWidget::HandleItemUseStarted);
	InventoryComponent->OnItemUseEnded.RemoveDynamic(this, &UPlayerHUDWidget::HandleItemUseEnded);
	InventoryComponent->OnTargetedItemChanged.RemoveDynamic(this, &UPlayerHUDWidget::HandleTargetedItemChanged);
	InventoryComponent->OnQuickSlotsChanged.RemoveDynamic(this, &UPlayerHUDWidget::RefreshQuickUse);
	InventoryComponent->OnBagItemChanged.RemoveDynamic(this, &UPlayerHUDWidget::HandleBagItemChanged);
}

void UPlayerHUDWidget::HandleItemUseStarted(UCoreItemData* ItemData, float Duration)
{
	if (ItemUsePanel && ItemData && Duration > 0.f) ItemUsePanel->ShowUse(ItemData->ItemName, Duration);
}

void UPlayerHUDWidget::HandleItemUseEnded(UCoreItemData* ItemData, bool bCompleted)
{
	if (ItemUsePanel) ItemUsePanel->HideUse();
}

void UPlayerHUDWidget::InitHealth(UHealthComponent* InHealthComponent)
{
	if (StatusPanel) StatusPanel->InitWidget(InHealthComponent);
}

void UPlayerHUDWidget::SetInventoryOpen(bool bOpen)
{
	bInventoryOpen = bOpen;
	RefreshAimUI();
	RefreshQuickUse();

	if (!NearbyItemsPanel) return;

	if (bOpen)
	{
		NearbyItemsPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		// Let the panel decide again (it hides itself when nothing is in range)
		NearbyItemsPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		NearbyItemsPanel->RefreshList();
	}
}

void UPlayerHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

// ---------------------------------------------------------------- Quick-use bar

void UPlayerHUDWidget::BuildQuickUseBar()
{
	if (!bShowQuickUseBar || QuickUseBar || !WidgetTree) return;

	UCanvasPanel* Canvas = Cast<UCanvasPanel>(GetRootWidget());
	if (!Canvas)
	{
		UE_LOG(LogPUBGInventory, Warning, TEXT("%s: the root is not a Canvas Panel, so there is no quick-use bar"), *GetName());
		return;
	}

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("QuickUseBar"));
	QuickHealSlot = BuildQuickSlot(INVTEXT("[4] Use   [5] Next"));
	QuickThrowSlot = BuildQuickSlot(INVTEXT("[G] Throw   [6] Next"));

	if (UHorizontalBoxSlot* HealSlot = Row->AddChildToHorizontalBox(QuickHealSlot.Box))
	{
		HealSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
	}
	Row->AddChildToHorizontalBox(QuickThrowSlot.Box);

	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Row))
	{
		CanvasSlot->SetAnchors(FAnchors(1.f, 1.f));
		CanvasSlot->SetAlignment(FVector2D(1.f, 1.f));
		CanvasSlot->SetPosition(FVector2D(-QuickUseBarMargin.X, -QuickUseBarMargin.Y));
		CanvasSlot->SetAutoSize(true);
	}

	QuickUseBar = Row;
	QuickUseBar->SetVisibility(ESlateVisibility::HitTestInvisible);
}

UPlayerHUDWidget::FQuickSlotWidgets UPlayerHUDWidget::BuildQuickSlot(const FText& KeyHints)
{
	FQuickSlotWidgets Widgets;
	Widgets.Box = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	InventoryUIStyle::StylePanel(Widgets.Box);

	UHorizontalBox* Content = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Widgets.Box->SetContent(Content);

	Widgets.Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	Widgets.Icon->SetDesiredSizeOverride(FVector2D(QuickUseIconSize, QuickUseIconSize));
	if (UHorizontalBoxSlot* IconSlot = Content->AddChildToHorizontalBox(Widgets.Icon))
	{
		IconSlot->SetVerticalAlignment(VAlign_Center);
		IconSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
	}

	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* TextSlot = Content->AddChildToHorizontalBox(Texts))
	{
		TextSlot->SetVerticalAlignment(VAlign_Center);
	}

	Widgets.Name = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Widgets.Keys = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	InventoryUIStyle::StyleText(Widgets.Name, EInventoryTextStyle::Body);
	InventoryUIStyle::StyleText(Widgets.Keys, EInventoryTextStyle::Sub);
	Widgets.Keys->SetText(KeyHints);
	Texts->AddChildToVerticalBox(Widgets.Name);
	Texts->AddChildToVerticalBox(Widgets.Keys);
	return Widgets;
}

void UPlayerHUDWidget::ShowQuickSlot(FQuickSlotWidgets& QuickSlot, const UCoreItemData* ItemData, const FText& EmptyText)
{
	if (!QuickSlot.Box) return;

	const int32 Count = (ItemData && InventoryComponent) ? InventoryComponent->GetItemCountInBag(ItemData) : 0;
	if (ItemData && Count > 0)
	{
		QuickSlot.Name->SetText(FText::Format(INVTEXT("{0}  x{1}"), ItemData->ItemName, FText::AsNumber(Count)));
		if (ItemData->ItemIcon)
		{
			QuickSlot.Icon->SetBrushFromTexture(ItemData->ItemIcon);
			QuickSlot.Icon->SetDesiredSizeOverride(FVector2D(QuickUseIconSize, QuickUseIconSize));
			QuickSlot.Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			QuickSlot.Icon->SetVisibility(ESlateVisibility::Collapsed);
		}
		QuickSlot.Box->SetRenderOpacity(1.f);
	}
	else
	{
		QuickSlot.Name->SetText(EmptyText);
		QuickSlot.Icon->SetVisibility(ESlateVisibility::Collapsed);
		QuickSlot.Box->SetRenderOpacity(0.55f);
	}
}

void UPlayerHUDWidget::RefreshQuickUse()
{
	if (!QuickUseBar) return;

	QuickUseBar->SetVisibility(bInventoryOpen ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	if (bInventoryOpen) return;

	const UCoreItemData* Heal = InventoryComponent ? InventoryComponent->GetQuickHeal() : nullptr;
	const UCoreItemData* Throwable = InventoryComponent ? InventoryComponent->GetReadyThrowable() : nullptr;
	ShowQuickSlot(QuickHealSlot, Heal, INVTEXT("No heals"));
	ShowQuickSlot(QuickThrowSlot, Throwable, INVTEXT("No throwables"));
}

void UPlayerHUDWidget::HandleBagItemChanged(int32 SlotId, EInventorySlotChange Change, const FInventoryItem& Item)
{
	RefreshQuickUse();
}

void UPlayerHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// The automatic heal choice follows health, so look again a few times a second
	QuickUseRefreshTimer -= InDeltaTime;
	if (QuickUseRefreshTimer <= 0.f)
	{
		QuickUseRefreshTimer = 0.25f;
		RefreshQuickUse();
	}
}
