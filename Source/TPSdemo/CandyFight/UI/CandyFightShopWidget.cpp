#include "CandyFight/UI/CandyFightShopWidget.h"
#include "CandyFight/Flow/CandyFightFlow.h"
#include "CandyFight/Inventory/CandyFightItem.h"
#include "CandyFight/Shop/CandyFightShop.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "InputCoreTypes.h"

namespace
{
    UTextBlock* MakeShopText(UWidgetTree* Tree, FName Name, const FString& Text, int32 Size,
        const FLinearColor& Color, ETextJustify::Type Justify = ETextJustify::Left)
    {
        auto* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
        FSlateFontInfo Font = Block->GetFont();
        Font.Size = Size;
        Block->SetFont(Font);
        Block->SetColorAndOpacity(FSlateColor(Color));
        Block->SetJustification(Justify);
        Block->SetAutoWrapText(true);
        Block->SetText(FText::FromString(Text));
        return Block;
    }

    FString OfferButtonName(FName ItemId)
    {
        return FString::Printf(TEXT("ShopBuy_%s"), *ItemId.ToString());
    }

    FString OfferPendingName(FName ItemId)
    {
        return FString::Printf(TEXT("ShopPending_%s"), *ItemId.ToString());
    }
}

UCandyFightShopBuyButton::UCandyFightShopBuyButton()
{
    ItemId = NAME_None;
}

void UCandyFightShopBuyButton::PostInitProperties()
{
    Super::PostInitProperties();
    if (!HasAnyFlags(RF_ClassDefaultObject))
    {
        OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
    }
}

void UCandyFightShopBuyButton::HandleClicked()
{
    OnBuyClicked.Broadcast(ItemId);
}

UCandyFightShopWidget::UCandyFightShopWidget(const FObjectInitializer& Initializer) : Super(Initializer)
{
    SetIsFocusable(true);
}

void UCandyFightShopWidget::BuildDefaultLayout(UWidgetTree* Tree)
{
    if (!Tree || Tree->RootWidget) return;
    auto* Canvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ShopRootCanvas"));
    Canvas->SetVisibility(ESlateVisibility::Visible);
    Tree->RootWidget = Canvas;

    auto* Backdrop = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ShopBackdrop"));
    Backdrop->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, .72f));
    auto* BackdropSlot = Canvas->AddChildToCanvas(Backdrop);
    BackdropSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
    BackdropSlot->SetOffsets(FMargin(0.f));

    auto* Window = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ShopWindow"));
    Window->SetBrushColor(FLinearColor(.025f, .042f, .065f, .985f));
    Window->SetPadding(FMargin(26.f, 20.f));
    auto* WindowSlot = Canvas->AddChildToCanvas(Window);
    WindowSlot->SetAnchors(FAnchors(.5f, .5f));
    WindowSlot->SetAlignment(FVector2D(.5f, .5f));
    WindowSlot->SetPosition(FVector2D::ZeroVector);
    WindowSlot->SetSize(FVector2D(780.f, 700.f));

    auto* Content = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ShopContent"));
    Window->SetContent(Content);

    auto* Title = MakeShopText(Tree, TEXT("ShopTitle"), TEXT("商店 · 糖块补给"), 30,
        FLinearColor(.97f, .98f, 1.f), ETextJustify::Center);
    Content->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.f, 0.f, 0.f, 3.f));

    auto* Subtitle = MakeShopText(Tree, TEXT("ShopSubtitle"),
        TEXT("对局结算后回到大厅，用金币采购下一局物资。"), 14,
        FLinearColor(.64f, .71f, .79f), ETextJustify::Center);
    Content->AddChildToVerticalBox(Subtitle)->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));

    auto* Balance = MakeShopText(Tree, TEXT("ShopBalance"), TEXT("大厅金币：--"), 20,
        FLinearColor(1.f, .8f, .3f), ETextJustify::Center);
    Content->AddChildToVerticalBox(Balance)->SetPadding(FMargin(0.f, 0.f, 0.f, 2.f));

    auto* Pending = MakeShopText(Tree, TEXT("ShopPending"), TEXT("已订购 0 / 31 件"), 14,
        FLinearColor(.55f, .8f, .95f), ETextJustify::Center);
    Content->AddChildToVerticalBox(Pending)->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));

    auto* OffersBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ShopOffers"));
    Content->AddChildToVerticalBox(OffersBox)->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));

    for (const FCandyFightShopOffer& Offer : UCandyFightShopLibrary::GetOffers())
    {
        FCandyFightItemDefinition Item;
        if (!UCandyFightItemLibrary::FindItem(Offer.ItemId, Item)) continue;

        auto* Row = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),
            FName(*(FString(TEXT("ShopRow_")) + Offer.ItemId.ToString())));
        Row->SetBrushColor(FLinearColor(.055f, .075f, .10f, 1.f));
        Row->SetPadding(FMargin(10.f, 8.f));
        auto* RowBox = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
        Row->SetContent(RowBox);
        OffersBox->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, 0.f, 0.f, 7.f));

        auto* Swatch = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
        Swatch->SetBrushColor(Item.Color);
        auto* SwatchSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
        SwatchSize->SetWidthOverride(8.f);
        SwatchSize->SetHeightOverride(58.f);
        SwatchSize->SetContent(Swatch);
        RowBox->AddChildToHorizontalBox(SwatchSize)->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));

        auto* Details = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
        auto* DetailSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
        DetailSize->SetWidthOverride(430.f);
        DetailSize->SetContent(Details);
        RowBox->AddChildToHorizontalBox(DetailSize)->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
        Details->AddChildToVerticalBox(MakeShopText(Tree, NAME_None, Item.DisplayName.ToString(), 18,
            FLinearColor(.96f, .98f, 1.f)));
        Details->AddChildToVerticalBox(MakeShopText(Tree, NAME_None, Item.Description.ToString(), 13,
            FLinearColor(.68f, .75f, .82f)))->SetPadding(FMargin(0.f, 2.f, 0.f, 0.f));

        auto* Right = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
        auto* RightSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
        RightSize->SetWidthOverride(130.f);
        RightSize->SetContent(Right);
        RowBox->AddChildToHorizontalBox(RightSize);
        auto* Price = MakeShopText(Tree, NAME_None, FString::Printf(TEXT("%d 金币"), Offer.Price), 17,
            FLinearColor(1.f, .82f, .35f), ETextJustify::Center);
        Right->AddChildToVerticalBox(Price);
        auto* OfferPending = MakeShopText(Tree, FName(*OfferPendingName(Offer.ItemId)),
            TEXT("已订购 0"), 12, FLinearColor(.6f, .68f, .75f), ETextJustify::Center);
        Right->AddChildToVerticalBox(OfferPending)->SetPadding(FMargin(0.f, 1.f, 0.f, 4.f));

        auto* Buy = Tree->ConstructWidget<UCandyFightShopBuyButton>(
            UCandyFightShopBuyButton::StaticClass(), FName(*OfferButtonName(Offer.ItemId)));
        Buy->ItemId = Offer.ItemId;
        Buy->SetBackgroundColor(FLinearColor(.12f, .42f, .38f, 1.f));
        auto* BuyLabel = MakeShopText(Tree, NAME_None, TEXT("购买"), 15,
            FLinearColor(.96f, .98f, 1.f), ETextJustify::Center);
        Buy->SetContent(BuyLabel);
        Right->AddChildToVerticalBox(Buy);
    }

    auto* Status = MakeShopText(Tree, TEXT("ShopStatus"),
        TEXT("购买后物资会放入下一局战斗背包；最多订购 31 件。"), 13,
        FLinearColor(.93f, .76f, .45f), ETextJustify::Center);
    Content->AddChildToVerticalBox(Status)->SetPadding(FMargin(0.f, 2.f, 0.f, 8.f));

    auto* Close = Tree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ShopClose"));
    Close->SetBackgroundColor(FLinearColor(.12f, .32f, .4f, 1.f));
    auto* CloseLabel = MakeShopText(Tree, NAME_None, TEXT("返回备战 (ESC)"), 17,
        FLinearColor(.96f, .98f, 1.f), ETextJustify::Center);
    CloseLabel->SetMargin(FMargin(20.f, 8.f));
    Close->SetContent(CloseLabel);
    auto* CloseRow = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),
        TEXT("ShopCloseRow"));
    CloseRow->AddChildToHorizontalBox(Close);
    auto* CloseSlot = Content->AddChildToVerticalBox(CloseRow);
    CloseSlot->SetHorizontalAlignment(HAlign_Center);
    CloseSlot->SetPadding(FMargin(0.f, 2.f, 0.f, 0.f));
}

TSharedRef<SWidget> UCandyFightShopWidget::RebuildWidget()
{
    if (WidgetTree && !WidgetTree->RootWidget)
    {
        BuildDefaultLayout(WidgetTree);
    }
    CacheWidgets();
    return Super::RebuildWidget();
}

void UCandyFightShopWidget::CacheWidgets()
{
    if (!WidgetTree) return;
    BalanceText = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("ShopBalance")));
    PendingText = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("ShopPending")));
    StatusText = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("ShopStatus")));
    CloseButton = Cast<UButton>(WidgetTree->FindWidget(TEXT("ShopClose")));
    if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClose);

    OfferPendingTexts.Reset();
    BuyButtons.Reset();
    OfferIds.Reset();
    for (const FCandyFightShopOffer& Offer : UCandyFightShopLibrary::GetOffers())
    {
        OfferIds.Add(Offer.ItemId);
        auto* Button = Cast<UCandyFightShopBuyButton>(WidgetTree->FindWidget(FName(*OfferButtonName(Offer.ItemId))));
        if (Button) Button->OnBuyClicked.AddUniqueDynamic(this, &ThisClass::HandleBuyClicked);
        BuyButtons.Add(Button);
        OfferPendingTexts.Add(Cast<UTextBlock>(WidgetTree->FindWidget(FName(*OfferPendingName(Offer.ItemId)))));
    }
}

UCandyFightGameInstance* UCandyFightShopWidget::Flow() const
{
    return Cast<UCandyFightGameInstance>(GetGameInstance());
}

void UCandyFightShopWidget::NativeConstruct()
{
    Super::NativeConstruct();
    SetVisibility(ESlateVisibility::Visible);
    if (StatusMessage.IsEmpty())
    {
        StatusMessage = NSLOCTEXT("CandyFightShopUI", "ShopHint",
            "购买后物资会放入下一局战斗背包；最多订购 31 件。");
    }
    Refresh();
    SetKeyboardFocus();
}

void UCandyFightShopWidget::Refresh()
{
    auto* Game = Flow();
    const int32 MaxPending = UCandyFightShopLibrary::GetMaxPendingItems();
    if (BalanceText)
    {
        BalanceText->SetText(FText::FromString(Game
            ? FString::Printf(TEXT("大厅金币：%d"), Game->GetLobbyGold())
            : FString(TEXT("大厅金币：--"))));
    }
    if (PendingText)
    {
        PendingText->SetText(FText::FromString(FString::Printf(TEXT("已订购 %d / %d 件"),
            Game ? Game->GetPendingItemTotal() : 0, MaxPending)));
    }

    for (int32 Index = 0; Index < OfferIds.Num(); ++Index)
    {
        FCandyFightShopOffer Offer;
        if (!UCandyFightShopLibrary::FindOffer(OfferIds[Index], Offer)) continue;
        const int32 Count = Game ? Game->GetPendingItemCount(OfferIds[Index]) : 0;
        if (OfferPendingTexts.IsValidIndex(Index) && OfferPendingTexts[Index])
        {
            OfferPendingTexts[Index]->SetText(FText::FromString(FString::Printf(TEXT("已订购 %d"), Count)));
        }
        if (BuyButtons.IsValidIndex(Index) && BuyButtons[Index])
        {
            const bool bEnoughGold = Game && Game->GetLobbyGold() >= Offer.Price;
            const bool bRoom = Game && Game->GetPendingItemTotal() < MaxPending;
            BuyButtons[Index]->SetIsEnabled(bEnoughGold && bRoom);
            BuyButtons[Index]->SetBackgroundColor(bEnoughGold && bRoom
                ? FLinearColor(.12f, .42f, .38f, 1.f) : FLinearColor(.16f, .18f, .2f, 1.f));
        }
    }
    if (StatusText) StatusText->SetText(StatusMessage);
}

void UCandyFightShopWidget::HandleBuyClicked(FName ItemId)
{
    auto* Game = Flow();
    if (!Game) return;
    FText Message;
    Game->TryPurchaseItem(ItemId, Message);
    StatusMessage = Message;
    Refresh();
}

void UCandyFightShopWidget::HandleClose()
{
    if (auto* Game = Flow()) Game->ShowPreparation();
}

FReply UCandyFightShopWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
    if (InKeyEvent.GetKey() == EKeys::Escape)
    {
        HandleClose();
        return FReply::Handled();
    }
    return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}
