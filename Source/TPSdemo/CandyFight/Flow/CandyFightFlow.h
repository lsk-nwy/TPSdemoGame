#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/EngineBaseTypes.h"
#include "GameFramework/GameModeBase.h"
#include "CandyFightFlow.generated.h"

class UCandyFightFlowWidget;
class UCandyFightShopWidget;
class UCandyFightWarehouseWidget;
class UCandyFightInventoryComponent;
class UInputComponent;

UENUM(BlueprintType)
enum class ECandyFightFlowScreen : uint8
{
    MainMenu, Preparation, Backpack, Warehouse, Shop, Equipment, Loading, Battle, Pause, Settlement
};

UENUM(BlueprintType)
enum class ECandyFightRunOutcome : uint8 { None, Escaped, Defeated, TimedOut, Abandoned };

USTRUCT(BlueprintType)
struct TPSDEMO_API FCandyFightRunSummary
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) ECandyFightRunOutcome Outcome = ECandyFightRunOutcome::None;
    UPROPERTY(BlueprintReadOnly) int32 Gold = 0;
    UPROPERTY(BlueprintReadOnly) float ElapsedSeconds = 0.f;
};

// 一局只提交一次结果。独立于 UI 和关卡，方便验证重复回调及再次开局。
struct TPSDEMO_API FCandyFightRunLedger
{
    bool bActive = false;
    double StartedAt = 0.;
    FCandyFightRunSummary Summary;
    void Start(double Now);
    bool Finish(ECandyFightRunOutcome Outcome, int32 Gold, double Now);
};

// GameInstance 在 OpenLevel 时保留；角色、敌人、金币则随战斗地图重新创建。
UCLASS()
class TPSDEMO_API UCandyFightGameInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    UCandyFightGameInstance();
    virtual void Init() override;
    virtual void Shutdown() override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Flow") TSoftObjectPtr<UWorld> FrontendMap;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Flow") TSoftObjectPtr<UWorld> BattleMap;
    UPROPERTY(BlueprintReadOnly, Category="Flow") ECandyFightFlowScreen Screen = ECandyFightFlowScreen::MainMenu;
    UPROPERTY(BlueprintReadOnly, Category="Flow") FCandyFightRunSummary LastResult;

    /** 大厅金币：跨 OpenLevel 保留；初始值用于演示商店。 */
    UPROPERTY(BlueprintReadOnly, Category="Flow|Shop")
    int32 LobbyGold = 100;

    /** 已购买、将在下一局开始时放入背包的物品。 */
    UPROPERTY(BlueprintReadOnly, Category="Flow|Shop")
    TArray<FName> PendingItems;

    UFUNCTION(BlueprintCallable, Category="Flow|Shop")
    bool TryPurchaseItem(FName ItemId, FText& OutMessage);

    UFUNCTION(BlueprintPure, Category="Flow|Shop")
    int32 GetLobbyGold() const { return LobbyGold; }

    UFUNCTION(BlueprintPure, Category="Flow|Shop")
    int32 GetPendingItemCount(FName ItemId) const;

    UFUNCTION(BlueprintPure, Category="Flow|Shop")
    int32 GetPendingItemTotal() const { return PendingItems.Num(); }

    /** 把已购买物品放进本局背包；放不下的留在 PendingItems 中等待下一局。 */
    UFUNCTION(BlueprintCallable, Category="Flow|Shop")
    int32 GrantPendingItems(UCandyFightInventoryComponent* Inventory);

    /** 结算时把本局金币记入大厅余额。 */
    void BankRunGold(int32 Amount);

    /** 大厅仓库：跨 OpenLevel 保留，每格 1 件物品。 */
    UPROPERTY(BlueprintReadOnly, Category="Flow|Warehouse")
    TArray<FName> WarehouseItems;

    UPROPERTY(BlueprintReadOnly, Category="Flow|Warehouse")
    int32 WarehouseCapacity = 48;

    UFUNCTION(BlueprintPure, Category="Flow|Warehouse")
    int32 GetWarehouseCapacity() const { return WarehouseCapacity; }

    UFUNCTION(BlueprintPure, Category="Flow|Warehouse")
    int32 GetWarehouseItemTotal() const { return WarehouseItems.Num(); }

    UFUNCTION(BlueprintPure, Category="Flow|Warehouse")
    int32 GetWarehouseItemCount(FName ItemId) const;

    /** 把大厅订单中的一件物品存入仓库。 */
    UFUNCTION(BlueprintCallable, Category="Flow|Warehouse")
    bool StorePendingItem(int32 PendingIndex, FText& OutMessage);

    /** 把仓库中的一件物品移到“下一局携带”订单。 */
    UFUNCTION(BlueprintCallable, Category="Flow|Warehouse")
    bool WithdrawWarehouseItem(int32 WarehouseIndex, FText& OutMessage);

    /** 撤离成功时把本局背包剩余物品存入仓库，返回实际存下的数量。 */
    UFUNCTION(BlueprintCallable, Category="Flow|Warehouse")
    int32 DepositEscapedInventory(UCandyFightInventoryComponent* Inventory);

    UFUNCTION(BlueprintCallable, Category="Flow") void ShowMainMenu();
    UFUNCTION(BlueprintCallable, Category="Flow") void ShowPreparation();
    UFUNCTION(BlueprintCallable, Category="Flow") void OpenPreparationPanel(ECandyFightFlowScreen Panel);
    UFUNCTION(BlueprintCallable, Category="Flow") void StartBattle();
    UFUNCTION(BlueprintCallable, Category="Flow") void ToggleBattleMenu();
    UFUNCTION(BlueprintCallable, Category="Flow") bool FinishBattle(ECandyFightRunOutcome Outcome);
    UFUNCTION(BlueprintCallable, Category="Flow") void ReturnFromBattle(bool bToMainMenu = false);
    UFUNCTION(BlueprintPure, Category="Flow") bool IsBattleActive() const { return Run.bActive; }

    // 由两种 GameMode 调用，入口集中，界面不直接创建玩家或敌人。
    void EnterFrontend();
    void BeginBattle();
    static FString OutcomeText(ECandyFightRunOutcome Outcome);

private:
    FCandyFightRunLedger Run;
    UPROPERTY(Transient) TObjectPtr<UCandyFightFlowWidget> FlowWidget;
    UPROPERTY(Transient) TObjectPtr<UCandyFightShopWidget> ShopWidget;
    UPROPERTY(Transient) TObjectPtr<UCandyFightWarehouseWidget> WarehouseWidget;
    UPROPERTY(Transient) TObjectPtr<UInputComponent> FlowInput;
    bool bSettlementLootDeposited = false;
    TWeakObjectPtr<APlayerController> InputOwner;
    void SetScreen(ECandyFightFlowScreen NewScreen);
    void RemoveFlowWidget();
    void ReleaseFlowInput();
    bool TravelTo(const TSoftObjectPtr<UWorld>& Map);
    void HandleTravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Error);
};

// 菜单关卡不生成角色，不启动敌人或战斗计时。
UCLASS()
class TPSDEMO_API ACandyFightFrontendGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACandyFightFrontendGameMode();
    virtual void StartPlay() override;
};