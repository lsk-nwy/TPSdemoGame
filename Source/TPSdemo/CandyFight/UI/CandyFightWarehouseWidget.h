#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "CandyFightWarehouseWidget.generated.h"

class UCandyFightGameInstance;
class UTextBlock;
class UWidgetTree;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCandyFightWarehouseSlotClicked, bool, bPendingSide, int32, SlotIndex);

/** 带“仓库/下一局”侧别和格子下标的按钮。 */
UCLASS()
class TPSDEMO_API UCandyFightWarehouseSlotButton : public UButton
{
    GENERATED_BODY()
public:
    UCandyFightWarehouseSlotButton();

    UPROPERTY(BlueprintReadWrite, Category = "Warehouse UI")
    bool bPendingSide = false;

    UPROPERTY(BlueprintReadWrite, Category = "Warehouse UI")
    int32 SlotIndex = INDEX_NONE;

    UPROPERTY(BlueprintAssignable, Category = "Warehouse UI")
    FCandyFightWarehouseSlotClicked OnSlotClicked;

    virtual void PostInitProperties() override;

private:
    UFUNCTION()
    void HandleClicked();
};

/** 大厅仓库：仓库 8×6=48 格，下一局携带 6×6=36 格（商店订单上限 31）。 */
UCLASS(Blueprintable)
class TPSDEMO_API UCandyFightWarehouseWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UCandyFightWarehouseWidget(const FObjectInitializer& Initializer);

    static void BuildDefaultLayout(UWidgetTree* Tree);

    UFUNCTION(BlueprintCallable, Category = "Warehouse UI")
    void Refresh();

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeConstruct() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> WarehouseCountText;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> PendingCountText;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> SelectedNameText;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> SelectedDescriptionText;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> StatusText;

    UPROPERTY(Transient)
    TObjectPtr<UButton> WithdrawButton;

    UPROPERTY(Transient)
    TObjectPtr<UButton> StoreButton;

    UPROPERTY(Transient)
    TObjectPtr<UButton> CloseButton;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UCandyFightWarehouseSlotButton>> WarehouseButtons;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UTextBlock>> WarehouseLabels;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UCandyFightWarehouseSlotButton>> PendingButtons;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UTextBlock>> PendingLabels;

    bool bSelectedPending = false;
    int32 SelectedIndex = INDEX_NONE;
    FText StatusMessage;

    void CacheWidgets();
    UCandyFightGameInstance* Flow() const;
    void ClearSelection();

    UFUNCTION()
    void HandleSlotClicked(bool bPendingSide, int32 SlotIndex);

    UFUNCTION()
    void HandleWithdraw();

    UFUNCTION()
    void HandleStore();

    UFUNCTION()
    void HandleClose();
};
