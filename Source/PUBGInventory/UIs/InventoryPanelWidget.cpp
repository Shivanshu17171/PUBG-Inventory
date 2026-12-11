// Fill out your copyright notice in the Description page of Project Settings.


#include "UIs/InventoryPanelWidget.h"
#include "UIs/InventoryUIStyle.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

void UInventoryPanelWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	InventoryUIStyle::StylePanel(PanelBackground);

	if (PanelTitle)
	{
		const FText Title = PanelTitleText.IsEmpty() ? GetDefaultTitle() : PanelTitleText;
		if (!Title.IsEmpty()) PanelTitle->SetText(Title);
		InventoryUIStyle::StyleText(PanelTitle, EInventoryTextStyle::Title);
	}
}
