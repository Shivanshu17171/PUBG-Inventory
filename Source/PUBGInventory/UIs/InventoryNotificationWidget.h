// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryNotificationWidget.generated.h"

class UInventoryComponent;
class UPanelWidget;
class UTextBlock;

/**
 * Short on-screen messages for every inventory event (picked up, dropped, bag full...).
 * Shows the newest at the bottom, keeps at most MaxMessages, fades each one out after MessageDuration.
 * Blueprint layout must contain a panel (e.g. Vertical Box) named "MessageList". The texts are created in C++.
 */
UCLASS(Abstract)
class PUBGINVENTORY_API UInventoryNotificationWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Starts listening to the inventory's messages */
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void InitWidget(UInventoryComponent* InInventoryComponent);

protected:
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> MessageList;

	/** Seconds a message stays fully visible */
	UPROPERTY(EditAnywhere, Category = "Notifications", meta = (ClampMin = "0.5"))
	float MessageDuration = 3.f;

	/** Seconds it takes to fade out afterwards */
	UPROPERTY(EditAnywhere, Category = "Notifications", meta = (ClampMin = "0"))
	float FadeDuration = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Notifications", meta = (ClampMin = "1"))
	int32 MaxMessages = 5;

	UPROPERTY(EditAnywhere, Category = "Notifications", meta = (ClampMin = "6"))
	int32 FontSize = 14;

private:
	UFUNCTION()
	void HandleInventoryMessage(const FString& Message, FColor Color);

	void UnbindEvents();

	struct FMessageEntry
	{
		/** The pill (Border) holding the text; this is what fades and gets removed */
		TWeakObjectPtr<UWidget> Entry;
		double StartTime = 0.0;
	};

	/** Oldest first */
	TArray<FMessageEntry> Messages;

	UPROPERTY(Transient)
	TObjectPtr<UInventoryComponent> InventoryComponent;
};
