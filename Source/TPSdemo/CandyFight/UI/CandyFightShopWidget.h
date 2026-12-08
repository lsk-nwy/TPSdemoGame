#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "CandyFightShopWidget.generated.h"

class UCandyFightGameInstance;
class UTextBlock;
class UWidgetTree;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCandyFightShopBuyClicked, FName, ItemId);

/** 带商品 Id 的购买按钮，父界面只需要一个回调。 */
UCLASS()
class TPSDEMO_API UCandyFightShopBuyButton : public UButton
{
    GENERATED_BODY()
public:
    UCandyFightShopBuyButton();

    UPROPERTY(BlueprintReadWrite, Category = "Shop UI")
    FName ItemId;

    UPROPERTY(BlueprintAssignable, Category = "Shop UI")
    FCandyFightShopBuyClicked OnBuyClicked;

    virtual void PostInitProperties() override;

private:
    UFUNCTION()
    void HandleClicked();
};

/** 大厅商店：余额、商品列表、购买与下一局订购数量。 */
UCLASS(Blueprintable)
class TPSDEMO_API UCandyFightShopWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UCandyFightShopWidget(const FObjectInitializer& Initializer);

    static void BuildDefaultLayout(UWidgetTree* Tree);

    UFUNCTION(BlueprintCallable, Category = "Shop UI")
    void Refresh();

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeConstruct() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> BalanceText;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> PendingText;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> StatusText;

    UPROPERTY(Transient)
    TObjectPtr<UButton> CloseButton;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UTextBlock>> OfferPendingTexts;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UCandyFightShopBuyButton>> BuyButtons;

    TArray<FName> OfferIds;

    FText StatusMessage;

    void CacheWidgets();
    UCandyFightGameInstance* Flow() const;

    UFUNCTION()
    void HandleBuyClicked(FName ItemId);

    UFUNCTION()
    void HandleClose();
};
