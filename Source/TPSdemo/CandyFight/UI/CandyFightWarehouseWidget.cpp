#include "CandyFight/UI/CandyFightWarehouseWidget.h"
#include "CandyFight/Flow/CandyFightFlow.h"
#include "CandyFight/Inventory/CandyFightItem.h"
#include "CandyFight/Shop/CandyFightShop.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/GridPanel.h"
#include "Components/GridSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "InputCoreTypes.h"

namespace
{
    UTextBlock* MakeWarehouseText(UWidgetTree* Tree, FName Name, const FString& Text, int32 Size,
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

    UButton* MakeWarehouseButton(UWidgetTree* Tree, UHorizontalBox* Box, FName Name, const FString& Label)
    {
        auto* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
        Button->SetBackgroundColor(FLinearColor(.12f, .32f, .4f, 1.f));
        auto* Text = MakeWarehouseText(Tree, FName(*(Name.ToString() + TEXT("Label"))), Label, 16,
            FLinearColor(.96f, .98f, 1.f), ETextJustify::Center);
        Text->SetMargin(FMargin(14.f, 7.f));
        Button->SetContent(Text);
        auto* Slot = Box->AddChildToHorizontalBox(Button);
        Slot->SetPadding(FMargin(8.f, 0.f));
        Slot->SetVerticalAlignment(VAlign_Center);
        return Button;
    }

    void AddWarehouseGrid(UWidgetTree* Tree, UGridPanel* Grid, bool bPendingSide, int32 Columns, int32 Rows,
        const FName& Prefix)
    {
        for (int32 Row = 0; Row < Rows; ++Row)
        {
            for (int32 Column = 0; Column < Columns; ++Column)
            {
                const int32 Index = Row * Columns + Column;
                auto* Size = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),
                    FName(*FString::Printf(TEXT("%sSize%d"), *Prefix.ToString(), Index)));
                Size->SetWidthOverride(54.f);
                Size->SetHeightOverride(54.f);

                auto* Button = Tree->ConstructWidget<UCandyFightWarehouseSlotButton>(
                    UCandyFightWarehouseSlotButton::StaticClass(),
                    FName(*FString::Printf(TEXT("%sSlot%d"), *Prefix.ToString(), Index)));
                Button->bPendingSide = bPendingSide;
                Button->SlotIndex = Index;
                Button->SetBackgroundColor(FLinearColor(.07f, .09f, .12f, 1.f));

                auto* Label = MakeWarehouseText(Tree, FName(*FString::Printf(TEXT("%sSlotText%d"), *Prefix.ToString(), Index)),
                    TEXT("空"), 12, FLinearColor(.52f, .58f, .64f), ETextJustify::Center);
                Label->SetAutoWrapText(true);
                Button->SetContent(Label);
                Size->SetContent(Button);

                auto* Cell = Grid->AddChildToGrid(Size, Row, Column);
                Cell->SetPadding(FMargin(3.f));
                Cell->SetHorizontalAlignment(HAlign_Fill);
                Cell->SetVerticalAlignment(VAlign_Fill);
            }
        }
    }
}

UCandyFightWarehouseSlotButton::UCandyFightWarehouseSlotButton()
{
    SlotIndex = INDEX_NONE;
}

void UCandyFightWarehouseSlotButton::PostInitProperties()
{
    Super::PostInitProperties();
    if (!HasAnyFlags(RF_ClassDefaultObject))
    {
        OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
    }
}

void UCandyFightWarehouseSlotButton::HandleClicked()
{
    OnSlotClicked.Broadcast(bPendingSide, SlotIndex);
}

UCandyFightWarehouseWidget::UCandyFightWarehouseWidget(const FObjectInitializer& Initializer) : Super(Initializer)
{
    SetIsFocusable(true);
}

void UCandyFightWarehouseWidget::BuildDefaultLayout(UWidgetTree* Tree)
{
    if (!Tree || Tree->RootWidget) return;
    auto* Canvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("WarehouseRootCanvas"));
    Canvas->SetVisibility(ESlateVisibility::Visible);
    Tree->RootWidget = Canvas;

    auto* Backdrop = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("WarehouseBackdrop"));
    Backdrop->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, .72f));
    auto* BackdropSlot = Canvas->AddChildToCanvas(Backdrop);
    BackdropSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
    BackdropSlot->SetOffsets(FMargin(0.f));

    auto* Window = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("WarehouseWindow"));
    Window->SetBrushColor(FLinearColor(.025f, .042f, .065f, .985f));
    Window->SetPadding(FMargin(24.f, 18.f));
    auto* WindowSlot = Canvas->AddChildToCanvas(Window);
    WindowSlot->SetAnchors(FAnchors(.5f, .5f));
    WindowSlot->SetAlignment(FVector2D(.5f, .5f));
    WindowSlot->SetPosition(FVector2D::ZeroVector);
    WindowSlot->SetSize(FVector2D(1000.f, 720.f));

    auto* Content = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("WarehouseContent"));
    Window->SetContent(Content);

    auto* Title = MakeWarehouseText(Tree, TEXT("WarehouseTitle"), TEXT("仓库 · 备战储物柜"), 30,
        FLinearColor(.97f, .98f, 1.f), ETextJustify::Center);
    Content->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.f, 0.f, 0.f, 2.f));

    auto* Subtitle = MakeWarehouseText(Tree, TEXT("WarehouseSubtitle"),
        TEXT("撤离成功后背包剩余物资自动存入仓库；失败则不保留。"), 14,
        FLinearColor(.64f, .71f, .79f), ETextJustify::Center);
    Content->AddChildToVerticalBox(Subtitle)->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));

    auto* Panels = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("WarehousePanels"));
    Content->AddChildToVerticalBox(Panels)->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));

    auto* Left = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("WarehouseLeft"));
    auto* LeftSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
    LeftSize->SetWidthOverride(500.f);
    LeftSize->SetContent(Left);
    Panels->AddChildToHorizontalBox(LeftSize)->SetPadding(FMargin(0.f, 0.f, 16.f, 0.f));
    Left->AddChildToVerticalBox(MakeWarehouseText(Tree, TEXT("WarehouseCount"), TEXT("仓库 0 / 48"), 18,
        FLinearColor(1.f, .8f, .3f), ETextJustify::Center))->SetPadding(FMargin(0.f, 0.f, 0.f, 4.f));
    auto* WarehouseGrid = Tree->ConstructWidget<UGridPanel>(UGridPanel::StaticClass(), TEXT("WarehouseGrid"));
    Left->AddChildToVerticalBox(WarehouseGrid)->SetHorizontalAlignment(HAlign_Center);
    AddWarehouseGrid(Tree, WarehouseGrid, false, 8, 6, TEXT("Warehouse"));
    Left->AddChildToVerticalBox(MakeWarehouseText(Tree, NAME_None,
        TEXT("仓库容量 8×6=48；每件物品占 1 格。"), 12,
        FLinearColor(.58f, .64f, .7f), ETextJustify::Center))->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));

    auto* Right = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("WarehouseRight"));
    auto* RightSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
    RightSize->SetWidthOverride(430.f);
    RightSize->SetContent(Right);
    Panels->AddChildToHorizontalBox(RightSize);
    Right->AddChildToVerticalBox(MakeWarehouseText(Tree, TEXT("WarehousePendingCount"), TEXT("下一局携带 0 / 31"), 18,
        FLinearColor(.55f, .86f, .95f), ETextJustify::Center))->SetPadding(FMargin(0.f, 0.f, 0.f, 4.f));
    auto* PendingGrid = Tree->ConstructWidget<UGridPanel>(UGridPanel::StaticClass(), TEXT("WarehousePendingGrid"));
    Right->AddChildToVerticalBox(PendingGrid)->SetHorizontalAlignment(HAlign_Center);
    AddWarehouseGrid(Tree, PendingGrid, true, 6, 6, TEXT("WarehousePending"));
    Right->AddChildToVerticalBox(MakeWarehouseText(Tree, NAME_None,
        TEXT("商店购买和仓库取出的物资会进入下一局背包。"), 12,
        FLinearColor(.58f, .64f, .7f), ETextJustify::Center))->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));

    auto* SelectedName = MakeWarehouseText(Tree, TEXT("WarehouseSelectedName"), TEXT("未选择物品"), 20,
        FLinearColor(1.f, .84f, .38f));
    Content->AddChildToVerticalBox(SelectedName)->SetPadding(FMargin(2.f, 2.f, 2.f, 1.f));
    auto* SelectedDescription = MakeWarehouseText(Tree, TEXT("WarehouseSelectedDescription"),
        TEXT("点击左侧仓库格子，或右侧下一局携带格子。"), 13,
        FLinearColor(.72f, .79f, .86f));
    Content->AddChildToVerticalBox(SelectedDescription)->SetPadding(FMargin(2.f, 0.f, 2.f, 4.f));

    auto* Actions = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("WarehouseActions"));
    auto* ActionSlot = Content->AddChildToVerticalBox(Actions);
    ActionSlot->SetHorizontalAlignment(HAlign_Center);
    ActionSlot->SetPadding(FMargin(0.f, 2.f, 0.f, 6.f));
    MakeWarehouseButton(Tree, Actions, TEXT("WarehouseWithdraw"), TEXT("仓库 → 下一局"));
    MakeWarehouseButton(Tree, Actions, TEXT("WarehouseStore"), TEXT("下一局 → 仓库"));
    MakeWarehouseButton(Tree, Actions, TEXT("WarehouseClose"), TEXT("关闭 (ESC)"));

    auto* Status = MakeWarehouseText(Tree, TEXT("WarehouseStatus"),
        TEXT("选中物品后可转移；仓库和下一局各自独立计算容量。"), 13,
        FLinearColor(.93f, .76f, .45f), ETextJustify::Center);
    Content->AddChildToVerticalBox(Status)->SetPadding(FMargin(0.f, 2.f, 0.f, 0.f));
}

TSharedRef<SWidget> UCandyFightWarehouseWidget::RebuildWidget()
{
    if (WidgetTree && !WidgetTree->RootWidget)
    {
        BuildDefaultLayout(WidgetTree);
    }
    CacheWidgets();
    return Super::RebuildWidget();
}

void UCandyFightWarehouseWidget::CacheWidgets()
{
    if (!WidgetTree) return;
    WarehouseCountText = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("WarehouseCount")));
    PendingCountText = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("WarehousePendingCount")));
    SelectedNameText = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("WarehouseSelectedName")));
    SelectedDescriptionText = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("WarehouseSelectedDescription")));
    StatusText = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("WarehouseStatus")));
    WithdrawButton = Cast<UButton>(WidgetTree->FindWidget(TEXT("WarehouseWithdraw")));
    StoreButton = Cast<UButton>(WidgetTree->FindWidget(TEXT("WarehouseStore")));
    CloseButton = Cast<UButton>(WidgetTree->FindWidget(TEXT("WarehouseClose")));
    if (WithdrawButton) WithdrawButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleWithdraw);
    if (StoreButton) StoreButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleStore);
    if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClose);

    WarehouseButtons.Reset();
    WarehouseLabels.Reset();
    PendingButtons.Reset();
    PendingLabels.Reset();
    for (int32 Index = 0; Index < 48; ++Index)
    {
        auto* Button = Cast<UCandyFightWarehouseSlotButton>(WidgetTree->FindWidget(
            FName(*FString::Printf(TEXT("WarehouseSlot%d"), Index))));
        if (Button) Button->OnSlotClicked.AddUniqueDynamic(this, &ThisClass::HandleSlotClicked);
        WarehouseButtons.Add(Button);
        WarehouseLabels.Add(Cast<UTextBlock>(WidgetTree->FindWidget(
            FName(*FString::Printf(TEXT("WarehouseSlotText%d"), Index)))));
    }
    for (int32 Index = 0; Index < 36; ++Index)
    {
        auto* Button = Cast<UCandyFightWarehouseSlotButton>(WidgetTree->FindWidget(
            FName(*FString::Printf(TEXT("WarehousePendingSlot%d"), Index))));
        if (Button) Button->OnSlotClicked.AddUniqueDynamic(this, &ThisClass::HandleSlotClicked);
        PendingButtons.Add(Button);
        PendingLabels.Add(Cast<UTextBlock>(WidgetTree->FindWidget(
            FName(*FString::Printf(TEXT("WarehousePendingSlotText%d"), Index)))));
    }
}

UCandyFightGameInstance* UCandyFightWarehouseWidget::Flow() const
{
    return Cast<UCandyFightGameInstance>(GetGameInstance());
}

void UCandyFightWarehouseWidget::NativeConstruct()
{
    Super::NativeConstruct();
    SetVisibility(ESlateVisibility::Visible);
    if (StatusMessage.IsEmpty())
    {
        StatusMessage = NSLOCTEXT("CandyFightWarehouseUI", "WarehouseHint",
            "选中物品后可转移；仓库和下一局各自独立计算容量。");
    }
    Refresh();
    SetKeyboardFocus();
}

void UCandyFightWarehouseWidget::ClearSelection()
{
    bSelectedPending = false;
    SelectedIndex = INDEX_NONE;
}

void UCandyFightWarehouseWidget::Refresh()
{
    auto* Game = Flow();
    const int32 WarehouseCap = Game ? Game->GetWarehouseCapacity() : 48;
    const int32 PendingCap = UCandyFightShopLibrary::GetMaxPendingItems();
    const int32 PendingTotal = Game ? Game->GetPendingItemTotal() : 0;

    if (WarehouseCountText)
    {
        WarehouseCountText->SetText(FText::FromString(FString::Printf(TEXT("仓库 %d / %d"),
            Game ? Game->GetWarehouseItemTotal() : 0, WarehouseCap)));
    }
    if (PendingCountText)
    {
        PendingCountText->SetText(FText::FromString(FString::Printf(TEXT("下一局携带 %d / %d"),
            PendingTotal, PendingCap)));
    }

    const auto ApplySlot = [Game](UCandyFightWarehouseSlotButton* Button, UTextBlock* Label,
        FName ItemId, bool bSelected)
    {
        FCandyFightItemDefinition Item;
        const bool bHas = !ItemId.IsNone() && UCandyFightItemLibrary::FindItem(ItemId, Item);
        if (Label)
        {
            Label->SetText(bHas ? Item.DisplayName : FText::FromString(TEXT("空")));
            Label->SetColorAndOpacity(FSlateColor(bSelected
                ? FLinearColor(1.f, .97f, .85f)
                : bHas ? FLinearColor(.94f, .96f, .99f) : FLinearColor(.52f, .58f, .64f)));
        }
        if (Button)
        {
            FLinearColor Color = FLinearColor(.07f, .09f, .12f, 1.f);
            if (bHas) Color = FLinearColor(Item.Color.R * .52f, Item.Color.G * .52f, Item.Color.B * .52f, 1.f);
            if (bSelected) Color = bHas ? FLinearColor(.68f, .52f, .16f, 1.f) : FLinearColor(.23f, .29f, .36f, 1.f);
            Button->SetBackgroundColor(Color);
        }
    };

    for (int32 Index = 0; Index < WarehouseButtons.Num(); ++Index)
    {
        const FName ItemId = Game && Game->WarehouseItems.IsValidIndex(Index)
            ? Game->WarehouseItems[Index] : NAME_None;
        ApplySlot(WarehouseButtons[Index], WarehouseLabels.IsValidIndex(Index) ? WarehouseLabels[Index] : nullptr,
            ItemId, !bSelectedPending && SelectedIndex == Index);
    }
    for (int32 Index = 0; Index < PendingButtons.Num(); ++Index)
    {
        const FName ItemId = Game && Game->PendingItems.IsValidIndex(Index)
            ? Game->PendingItems[Index] : NAME_None;
        ApplySlot(PendingButtons[Index], PendingLabels.IsValidIndex(Index) ? PendingLabels[Index] : nullptr,
            ItemId, bSelectedPending && SelectedIndex == Index);
    }

    const FName SelectedId = Game
        ? (bSelectedPending ? (Game->PendingItems.IsValidIndex(SelectedIndex) ? Game->PendingItems[SelectedIndex] : NAME_None)
            : (Game->WarehouseItems.IsValidIndex(SelectedIndex) ? Game->WarehouseItems[SelectedIndex] : NAME_None))
        : NAME_None;
    FCandyFightItemDefinition Selected;
    if (!SelectedId.IsNone() && UCandyFightItemLibrary::FindItem(SelectedId, Selected))
    {
        if (SelectedNameText) SelectedNameText->SetText(Selected.DisplayName);
        if (SelectedDescriptionText) SelectedDescriptionText->SetText(Selected.Description);
    }
    else
    {
        if (SelectedNameText) SelectedNameText->SetText(FText::FromString(TEXT("未选择物品")));
        if (SelectedDescriptionText) SelectedDescriptionText->SetText(FText::FromString(
            TEXT("点击左侧仓库格子，或右侧下一局携带格子。")));
    }

    if (WithdrawButton) WithdrawButton->SetIsEnabled(Game && !bSelectedPending &&
        Game->WarehouseItems.IsValidIndex(SelectedIndex) && !Game->WarehouseItems[SelectedIndex].IsNone() &&
        PendingTotal < PendingCap);
    if (StoreButton) StoreButton->SetIsEnabled(Game && bSelectedPending &&
        Game->PendingItems.IsValidIndex(SelectedIndex) && !Game->PendingItems[SelectedIndex].IsNone() &&
        Game->GetWarehouseItemTotal() < WarehouseCap);
    if (StatusText) StatusText->SetText(StatusMessage);
}

void UCandyFightWarehouseWidget::HandleSlotClicked(bool bPendingSide, int32 SlotIndex)
{
    auto* Game = Flow();
    if (!Game) return;
    const bool bHasItem = bPendingSide
        ? (Game->PendingItems.IsValidIndex(SlotIndex) && !Game->PendingItems[SlotIndex].IsNone())
        : (Game->WarehouseItems.IsValidIndex(SlotIndex) && !Game->WarehouseItems[SlotIndex].IsNone());
    if (!bHasItem) return;
    bSelectedPending = bPendingSide;
    SelectedIndex = SlotIndex;
    Refresh();
}

void UCandyFightWarehouseWidget::HandleWithdraw()
{
    auto* Game = Flow();
    if (!Game) return;
    FText Message;
    Game->WithdrawWarehouseItem(SelectedIndex, Message);
    StatusMessage = Message;
    ClearSelection();
    Refresh();
}

void UCandyFightWarehouseWidget::HandleStore()
{
    auto* Game = Flow();
    if (!Game) return;
    FText Message;
    Game->StorePendingItem(SelectedIndex, Message);
    StatusMessage = Message;
    ClearSelection();
    Refresh();
}

void UCandyFightWarehouseWidget::HandleClose()
{
    if (auto* Game = Flow()) Game->ShowPreparation();
}

FReply UCandyFightWarehouseWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
    if (InKeyEvent.GetKey() == EKeys::Escape)
    {
        HandleClose();
        return FReply::Handled();
    }
    return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}
