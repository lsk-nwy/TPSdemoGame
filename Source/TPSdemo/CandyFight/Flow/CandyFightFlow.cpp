#include "CandyFightFlow.h"
#include "CandyFightFlowWidget.h"
#include "CandyFight/CandyFightPlayerState.h"
#include "CandyFight/CandyFightCharacter.h"
#include "CandyFight/Interaction/CandyFightSearchComponent.h"
#include "CandyFight/Inventory/CandyFightInventoryComponent.h"
#include "CandyFight/Inventory/CandyFightItem.h"
#include "CandyFight/Shop/CandyFightShop.h"
#include "CandyFight/UI/CandyFightShopWidget.h"
#include "CandyFight/UI/CandyFightWarehouseWidget.h"
#include "CandyFight/Weapons/CandyFightCombatComponent.h"
#include "Blueprint/UserWidget.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "InputCoreTypes.h"
#include "TPSdemo.h"

void FCandyFightRunLedger::Start(double Now)
{
    StartedAt = FMath::IsFinite(Now) ? Now : 0.;
    Summary = FCandyFightRunSummary();
    bActive = true;
}

bool FCandyFightRunLedger::Finish(ECandyFightRunOutcome Outcome, int32 Gold, double Now)
{
    if (!bActive || Outcome == ECandyFightRunOutcome::None) return false;
    bActive = false; // 先提交，再显示界面；同一帧死亡、超时、撤离不会重复结算。
    Summary.Outcome = Outcome;
    Summary.Gold = FMath::Max(0, Gold);
    Summary.ElapsedSeconds = FMath::IsFinite(Now) ? float(FMath::Max(0., Now - StartedAt)) : 0.f;
    return true;
}

UCandyFightGameInstance::UCandyFightGameInstance()
{
    FrontendMap = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/CandyFight/Maps/L_CandyFight_Frontend.L_CandyFight_Frontend")));
    BattleMap = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/CandyFight/Maps/L_CandyFight_AI_Test.L_CandyFight_AI_Test")));
}

void UCandyFightGameInstance::Init()
{
    Super::Init();
    if (GEngine) GEngine->OnTravelFailure().AddUObject(this, &ThisClass::HandleTravelFailure);
}

void UCandyFightGameInstance::Shutdown()
{
    if (GEngine) GEngine->OnTravelFailure().RemoveAll(this);
    ReleaseFlowInput();
    RemoveFlowWidget();
    Super::Shutdown();
}

void UCandyFightGameInstance::RemoveFlowWidget()
{
    if (FlowWidget) FlowWidget->RemoveFromParent();
    FlowWidget = nullptr;
    if (ShopWidget) ShopWidget->RemoveFromParent();
    ShopWidget = nullptr;
    if (WarehouseWidget) WarehouseWidget->RemoveFromParent();
    WarehouseWidget = nullptr;
}

void UCandyFightGameInstance::ReleaseFlowInput()
{
    if (InputOwner.IsValid() && FlowInput) InputOwner->PopInputComponent(FlowInput);
    if (FlowInput) FlowInput->DestroyComponent();
    FlowInput = nullptr;
    InputOwner.Reset();
}

void UCandyFightGameInstance::SetScreen(ECandyFightFlowScreen NewScreen)
{
    Screen = NewScreen;
    UE_LOG(LogTPSdemo, Display, TEXT("[Flow] Screen=%s"), *UEnum::GetValueAsString(Screen));
    RemoveFlowWidget();
    auto* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC || !PC->IsLocalController()) return;
    if (PC->PlayerInput) PC->PlayerInput->FlushPressedKeys();
    if (Screen == ECandyFightFlowScreen::Battle)
    {
        FInputModeGameOnly Input;
        Input.SetConsumeCaptureMouseDown(false);
        PC->SetInputMode(Input);
        PC->bShowMouseCursor = false; // 战斗使用相对鼠标输入驱动虚拟准星。
        if (auto* Local = PC->GetLocalPlayer(); Local && Local->ViewportClient)
        {
            Local->ViewportClient->SetMouseLockMode(EMouseLockMode::LockAlways);
            Local->ViewportClient->SetHideCursorDuringCapture(true);
        }
        return;
    }

    UUserWidget* MenuWidget = nullptr;
    if (Screen == ECandyFightFlowScreen::Shop)
    {
        ShopWidget = CreateWidget<UCandyFightShopWidget>(PC, UCandyFightShopWidget::StaticClass());
        MenuWidget = ShopWidget;
    }
    else if (Screen == ECandyFightFlowScreen::Warehouse)
    {
        WarehouseWidget = CreateWidget<UCandyFightWarehouseWidget>(PC, UCandyFightWarehouseWidget::StaticClass());
        MenuWidget = WarehouseWidget;
    }
    else
    {
        FlowWidget = CreateWidget<UCandyFightFlowWidget>(PC, UCandyFightFlowWidget::StaticClass());
        if (FlowWidget)
        {
            FlowWidget->Display(Screen, LastResult);
            MenuWidget = FlowWidget;
        }
    }
    if (!MenuWidget) return;
    MenuWidget->AddToViewport(1000);
    FInputModeUIOnly Input;
    Input.SetWidgetToFocus(MenuWidget->TakeWidget());
    Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(Input);
    PC->bShowMouseCursor = true;
}

void UCandyFightGameInstance::EnterFrontend()
{
    ReleaseFlowInput();
    Run.bActive = false;
    UGameplayStatics::SetGamePaused(this, false);
    SetScreen(Screen == ECandyFightFlowScreen::Preparation ? Screen : ECandyFightFlowScreen::MainMenu);
}

void UCandyFightGameInstance::ShowMainMenu()
{
    if (Run.bActive || Screen == ECandyFightFlowScreen::Loading) return;
    SetScreen(ECandyFightFlowScreen::MainMenu);
}

void UCandyFightGameInstance::ShowPreparation()
{
    if (Run.bActive || Screen == ECandyFightFlowScreen::Loading || Screen == ECandyFightFlowScreen::Settlement) return;
    SetScreen(ECandyFightFlowScreen::Preparation);
}

void UCandyFightGameInstance::OpenPreparationPanel(ECandyFightFlowScreen Panel)
{
    if (Screen != ECandyFightFlowScreen::Preparation) return;
    if (Panel == ECandyFightFlowScreen::Backpack || Panel == ECandyFightFlowScreen::Warehouse ||
        Panel == ECandyFightFlowScreen::Shop || Panel == ECandyFightFlowScreen::Equipment)
        SetScreen(Panel);
}

bool UCandyFightGameInstance::TravelTo(const TSoftObjectPtr<UWorld>& Map)
{
    const FString Package = Map.ToSoftObjectPath().GetLongPackageName();
    if (!FPackageName::DoesPackageExist(Package))
    {
        UE_LOG(LogTPSdemo, Error, TEXT("[Flow] Map not found: %s"), *Package);
        return false;
    }
    UGameplayStatics::OpenLevel(this, FName(*Package));
    return true;
}

void UCandyFightGameInstance::StartBattle()
{
    if (Screen != ECandyFightFlowScreen::Preparation || Run.bActive) return;
    LastResult = FCandyFightRunSummary();
    SetScreen(ECandyFightFlowScreen::Loading);
    if (!TravelTo(BattleMap)) SetScreen(ECandyFightFlowScreen::Preparation);
}

void UCandyFightGameInstance::BeginBattle()
{
    if (Run.bActive || !GetWorld()) return;
    ReleaseFlowInput();
    bSettlementLootDeposited = false;
    LastResult = FCandyFightRunSummary();
    Run.Start(GetWorld()->GetTimeSeconds());
    UGameplayStatics::SetGamePaused(this, false);
    if (auto* PC = UGameplayStatics::GetPlayerController(this, 0); PC && PC->IsLocalController())
    {
        FlowInput = NewObject<UInputComponent>(PC, TEXT("CandyFightFlowInput"));
        FlowInput->RegisterComponent();
        FlowInput->Priority = 10;
        auto& Binding = FlowInput->BindKey(EKeys::Escape, IE_Pressed, this, &ThisClass::ToggleBattleMenu);
        Binding.bExecuteWhenPaused = true;
        auto& TabBinding = FlowInput->BindKey(EKeys::Tab, IE_Pressed, this, &ThisClass::ToggleBattleMenu);
        TabBinding.bExecuteWhenPaused = true;
        PC->PushInputComponent(FlowInput);
        InputOwner = PC;
    }
    SetScreen(ECandyFightFlowScreen::Battle);
    UE_LOG(LogTPSdemo, Display, TEXT("[Flow] Battle started. Tab / Esc opens the battle menu; B opens the inventory."));
    if (GEngine) GEngine->AddOnScreenDebugMessage(INDEX_NONE, 8.f, FColor::Cyan, TEXT("Tab：战斗菜单 / B：6×6 背包 / E：拾取（独立运行也可按 Esc）"));
}

void UCandyFightGameInstance::ToggleBattleMenu()
{
    if (!Run.bActive) return;
    if (Screen == ECandyFightFlowScreen::Battle)
    {
        if (auto* PC = UGameplayStatics::GetPlayerController(this, 0))
            if (auto* Player = Cast<ACandyFightCharacter>(PC->GetPawn()))
            {
                // 背包是战斗内的独立界面；打开暂停菜单前先收起，避免两个界面同时暂停。
                if (Player->Inventory) Player->Inventory->CloseInventory();
                Player->Combat->StopFire();
                Player->Search->CancelSearch();
                Player->ConsumeMovementInputVector();
                Player->GetCharacterMovement()->StopMovementImmediately();
            }
        UGameplayStatics::SetGamePaused(this, true);
        SetScreen(ECandyFightFlowScreen::Pause);
    }
    else if (Screen == ECandyFightFlowScreen::Pause)
    {
        UGameplayStatics::SetGamePaused(this, false);
        SetScreen(ECandyFightFlowScreen::Battle);
    }
}

bool UCandyFightGameInstance::FinishBattle(ECandyFightRunOutcome Outcome)
{
    if (!GetWorld()) return false;
    auto* PC = UGameplayStatics::GetPlayerController(this, 0);
    auto* State = PC ? PC->GetPlayerState<ACandyFightPlayerState>() : nullptr;
    if (!Run.Finish(Outcome, State ? State->Gold : 0, GetWorld()->GetTimeSeconds())) return false;
    LastResult = Run.Summary;
    BankRunGold(LastResult.Gold);
    // 停止枪声和在途子弹，然后冻结战斗世界；结算 UI 仍可操作。
    for (TActorIterator<APawn> It(GetWorld()); It; ++It)
        if (auto* Combat = It->FindComponentByClass<UCandyFightCombatComponent>()) Combat->ShutdownCombat();
    if (auto* Player = PC ? Cast<ACandyFightCharacter>(PC->GetPawn()) : nullptr)
    {
        if (Player->Inventory) Player->Inventory->CloseInventory();
        Player->Search->CancelSearch();
    }
    UGameplayStatics::SetGamePaused(this, true);
    SetScreen(ECandyFightFlowScreen::Settlement);
    UE_LOG(LogTPSdemo, Display, TEXT("[Flow] Result=%s Gold=%d LobbyGold=%d Elapsed=%.2fs"),
        *OutcomeText(LastResult.Outcome), LastResult.Gold, LobbyGold, LastResult.ElapsedSeconds);
    return true;
}

void UCandyFightGameInstance::ReturnFromBattle(bool bToMainMenu)
{
    if (Screen != ECandyFightFlowScreen::Settlement) return;
    // 撤离成功才保留本局背包里的剩余物资；失败结算不转移。
    if (!bSettlementLootDeposited && LastResult.Outcome == ECandyFightRunOutcome::Escaped)
    {
        if (auto* PC = UGameplayStatics::GetPlayerController(this, 0))
        {
            if (auto* Player = Cast<ACandyFightCharacter>(PC->GetPawn()); Player && Player->Inventory)
            {
                DepositEscapedInventory(Player->Inventory);
            }
        }
        bSettlementLootDeposited = true;
    }
    UGameplayStatics::SetGamePaused(this, false);
    ReleaseFlowInput();
    const auto Destination = bToMainMenu ? ECandyFightFlowScreen::MainMenu : ECandyFightFlowScreen::Preparation;
    SetScreen(ECandyFightFlowScreen::Loading);
    if (TravelTo(FrontendMap)) Screen = Destination;
    else
    {
        UGameplayStatics::SetGamePaused(this, true);
        SetScreen(ECandyFightFlowScreen::Settlement);
    }
}

void UCandyFightGameInstance::HandleTravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Error)
{
    if (World && World->GetGameInstance() != this) return;
    UE_LOG(LogTPSdemo, Error, TEXT("[Flow] Travel failed: %s"), *Error);
    Run.bActive = false;
    UGameplayStatics::SetGamePaused(this, false);
    SetScreen(ECandyFightFlowScreen::Preparation);
}

void UCandyFightGameInstance::BankRunGold(int32 Amount)
{
    if (Amount <= 0) return;
    const int64 NewGold = int64(LobbyGold) + Amount;
    LobbyGold = int32(FMath::Min<int64>(NewGold, MAX_int32));
    UE_LOG(LogTPSdemo, Display, TEXT("[Shop] Banked %d gold; lobby balance=%d."), Amount, LobbyGold);
}

bool UCandyFightGameInstance::TryPurchaseItem(FName ItemId, FText& OutMessage)
{
    if (Run.bActive)
    {
        OutMessage = NSLOCTEXT("CandyFightShop", "ShopInBattle", "战斗中无法采购，请先返回大厅。");
        return false;
    }
    FCandyFightShopOffer Offer;
    if (!UCandyFightShopLibrary::FindOffer(ItemId, Offer))
    {
        OutMessage = NSLOCTEXT("CandyFightShop", "OfferMissing", "商品不存在。");
        return false;
    }
    FCandyFightItemDefinition Item;
    if (!UCandyFightItemLibrary::FindItem(ItemId, Item))
    {
        OutMessage = NSLOCTEXT("CandyFightShop", "ItemMissing", "商品数据无效。");
        return false;
    }
    if (PendingItems.Num() >= UCandyFightShopLibrary::GetMaxPendingItems())
    {
        FFormatNamedArguments Args;
        Args.Add(TEXT("Max"), UCandyFightShopLibrary::GetMaxPendingItems());
        OutMessage = FText::Format(NSLOCTEXT("CandyFightShop", "PendingFull",
            "本局最多订购 {Max} 件，请先进入战斗消耗。"), Args);
        return false;
    }
    if (LobbyGold < Offer.Price)
    {
        FFormatNamedArguments Args;
        Args.Add(TEXT("Price"), Offer.Price);
        Args.Add(TEXT("Gold"), LobbyGold);
        OutMessage = FText::Format(NSLOCTEXT("CandyFightShop", "NotEnoughGold",
            "金币不足：需要 {Price}，当前 {Gold}。"), Args);
        return false;
    }

    LobbyGold -= Offer.Price;
    PendingItems.Add(ItemId);
    UE_LOG(LogTPSdemo, Display, TEXT("[Shop] Purchased %s for %d; gold=%d pending=%d."),
        *ItemId.ToString(), Offer.Price, LobbyGold, PendingItems.Num());
    FFormatNamedArguments Args;
    Args.Add(TEXT("Item"), Item.DisplayName);
    Args.Add(TEXT("Gold"), LobbyGold);
    OutMessage = FText::Format(NSLOCTEXT("CandyFightShop", "Purchased",
        "购买 {Item} ×1，余额 {Gold}。"), Args);
    return true;
}

int32 UCandyFightGameInstance::GetPendingItemCount(FName ItemId) const
{
    int32 Count = 0;
    for (const FName Pending : PendingItems) if (Pending == ItemId) ++Count;
    return Count;
}

int32 UCandyFightGameInstance::GrantPendingItems(UCandyFightInventoryComponent* Inventory)
{
    if (!Inventory || PendingItems.IsEmpty()) return 0;
    int32 Granted = 0;
    for (int32 Index = PendingItems.Num() - 1; Index >= 0; --Index)
    {
        if (Inventory->AddItem(PendingItems[Index]) == INDEX_NONE) continue;
        PendingItems.RemoveAt(Index);
        ++Granted;
    }
    if (Granted > 0)
    {
        UE_LOG(LogTPSdemo, Display, TEXT("[Shop] Granted %d purchased items; %d remaining."), Granted, PendingItems.Num());
    }
    return Granted;
}

int32 UCandyFightGameInstance::GetWarehouseItemCount(FName ItemId) const
{
    int32 Count = 0;
    for (const FName Stored : WarehouseItems) if (Stored == ItemId) ++Count;
    return Count;
}

bool UCandyFightGameInstance::StorePendingItem(int32 PendingIndex, FText& OutMessage)
{
    if (!PendingItems.IsValidIndex(PendingIndex))
    {
        OutMessage = NSLOCTEXT("CandyFightWarehouse", "StoreInvalid", "该订单物品不存在。");
        return false;
    }
    if (WarehouseItems.Num() >= FMath::Max(0, WarehouseCapacity))
    {
        FFormatNamedArguments Args;
        Args.Add(TEXT("Cap"), WarehouseCapacity);
        OutMessage = FText::Format(NSLOCTEXT("CandyFightWarehouse", "StoreFull",
            "仓库已满（{Cap} 格），无法存入。"), Args);
        return false;
    }
    const FName ItemId = PendingItems[PendingIndex];
    FCandyFightItemDefinition Item;
    if (!UCandyFightItemLibrary::FindItem(ItemId, Item))
    {
        OutMessage = NSLOCTEXT("CandyFightWarehouse", "StoreUnknown", "物品数据无效。");
        return false;
    }
    WarehouseItems.Add(ItemId);
    PendingItems.RemoveAt(PendingIndex);
    FFormatNamedArguments Args;
    Args.Add(TEXT("Item"), Item.DisplayName);
    OutMessage = FText::Format(NSLOCTEXT("CandyFightWarehouse", "Stored",
        "已将 {Item} 存入仓库。"), Args);
    UE_LOG(LogTPSdemo, Display, TEXT("[Warehouse] Stored %s; %d pending."), *ItemId.ToString(), PendingItems.Num());
    return true;
}

bool UCandyFightGameInstance::WithdrawWarehouseItem(int32 WarehouseIndex, FText& OutMessage)
{
    if (!WarehouseItems.IsValidIndex(WarehouseIndex))
    {
        OutMessage = NSLOCTEXT("CandyFightWarehouse", "WithdrawInvalid", "该仓库物品不存在。");
        return false;
    }
    if (PendingItems.Num() >= UCandyFightShopLibrary::GetMaxPendingItems())
    {
        FFormatNamedArguments Args;
        Args.Add(TEXT("Max"), UCandyFightShopLibrary::GetMaxPendingItems());
        OutMessage = FText::Format(NSLOCTEXT("CandyFightWarehouse", "WithdrawFull",
            "下一局携带已满（{Max} 件），无法取出。"), Args);
        return false;
    }
    const FName ItemId = WarehouseItems[WarehouseIndex];
    FCandyFightItemDefinition Item;
    if (!UCandyFightItemLibrary::FindItem(ItemId, Item))
    {
        OutMessage = NSLOCTEXT("CandyFightWarehouse", "WithdrawUnknown", "物品数据无效。");
        return false;
    }
    WarehouseItems.RemoveAt(WarehouseIndex);
    PendingItems.Add(ItemId);
    FFormatNamedArguments Args;
    Args.Add(TEXT("Item"), Item.DisplayName);
    OutMessage = FText::Format(NSLOCTEXT("CandyFightWarehouse", "Withdrawn",
        "已取出 {Item}，进入下一局携带。"), Args);
    UE_LOG(LogTPSdemo, Display, TEXT("[Warehouse] Withdrew %s; %d pending."), *ItemId.ToString(), PendingItems.Num());
    return true;
}

int32 UCandyFightGameInstance::DepositEscapedInventory(UCandyFightInventoryComponent* Inventory)
{
    if (!Inventory) return 0;
    const int32 Capacity = FMath::Max(0, WarehouseCapacity);
    int32 Deposited = 0;
    for (const FCandyFightInventorySlot& Slot : Inventory->Slots)
    {
        if (Slot.IsEmpty()) continue;
        if (WarehouseItems.Num() >= Capacity) break;
        WarehouseItems.Add(Slot.ItemId);
        ++Deposited;
    }
    if (Deposited > 0)
    {
        UE_LOG(LogTPSdemo, Display, TEXT("[Warehouse] Deposited %d escaped items; %d/%d used."),
            Deposited, WarehouseItems.Num(), Capacity);
    }
    return Deposited;
}

FString UCandyFightGameInstance::OutcomeText(ECandyFightRunOutcome Outcome)
{
    switch (Outcome)
    {
    case ECandyFightRunOutcome::Escaped: return TEXT("撤离成功");
    case ECandyFightRunOutcome::Defeated: return TEXT("撤离失败：角色阵亡");
    case ECandyFightRunOutcome::TimedOut: return TEXT("撤离失败：战斗超时");
    case ECandyFightRunOutcome::Abandoned: return TEXT("撤离失败：主动放弃");
    default: return TEXT("尚无结算");
    }
}

ACandyFightFrontendGameMode::ACandyFightFrontendGameMode()
{
    DefaultPawnClass = nullptr;
    bStartPlayersAsSpectators = true;
}

void ACandyFightFrontendGameMode::StartPlay()
{
    Super::StartPlay();
    if (auto* Flow = Cast<UCandyFightGameInstance>(GetGameInstance())) Flow->EnterFrontend();
}