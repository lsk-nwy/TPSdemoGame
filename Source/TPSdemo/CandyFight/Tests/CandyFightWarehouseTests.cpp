#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CandyFight/Flow/CandyFightFlow.h"
#include "CandyFight/Inventory/CandyFightInventoryComponent.h"
#include "CandyFight/Shop/CandyFightShop.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCandyFightWarehouseTest, "CandyFight.Warehouse.TransferAndDeposit",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCandyFightWarehouseTest::RunTest(const FString& Parameters)
{
    auto* Game = NewObject<UCandyFightGameInstance>();
    if (!TestNotNull(TEXT("GameInstance"), Game)) return false;
    auto* Loot = NewObject<UCandyFightInventoryComponent>(GetTransientPackage());
    if (!TestNotNull(TEXT("Inventory"), Loot)) return false;

    TestEqual(TEXT("Warehouse capacity"), Game->GetWarehouseCapacity(), 48);
    TestEqual(TEXT("Warehouse starts empty"), Game->GetWarehouseItemTotal(), 0);
    TestEqual(TEXT("Lobby gold starts at demo value"), Game->GetLobbyGold(), 100);

    FText Message;
    Game->BankRunGold(500);
    TestTrue(TEXT("Buy mint 1"), Game->TryPurchaseItem(TEXT("MintCandy"), Message));
    TestTrue(TEXT("Buy mint 2"), Game->TryPurchaseItem(TEXT("MintCandy"), Message));
    TestEqual(TEXT("Two pending items"), Game->GetPendingItemTotal(), 2);
    TestEqual(TEXT("Gold after purchases"), Game->GetLobbyGold(), 540);

    TestTrue(TEXT("Store pending item"), Game->StorePendingItem(0, Message));
    TestEqual(TEXT("Warehouse has one"), Game->GetWarehouseItemTotal(), 1);
    TestEqual(TEXT("Pending has one"), Game->GetPendingItemTotal(), 1);
    TestEqual(TEXT("Stored item type"), Game->WarehouseItems[0].ToString(), FString(TEXT("MintCandy")));
    TestEqual(TEXT("Warehouse count helper"), Game->GetWarehouseItemCount(TEXT("MintCandy")), 1);
    TestFalse(TEXT("Invalid pending index"), Game->StorePendingItem(9, Message));
    TestFalse(TEXT("Invalid warehouse index"), Game->WithdrawWarehouseItem(9, Message));

    TestTrue(TEXT("Withdraw warehouse item"), Game->WithdrawWarehouseItem(0, Message));
    TestEqual(TEXT("Warehouse emptied by withdrawal"), Game->GetWarehouseItemTotal(), 0);
    TestEqual(TEXT("Withdrawal returns to pending"), Game->GetPendingItemTotal(), 2);
    TestTrue(TEXT("Withdraw message names item"), Message.ToString().Contains(TEXT("薄荷糖")));

    // 撤离带回：一件物品占一格，仓库容量 48 后拒绝继续存入。
    for (int32 Index = 0; Index < 36; ++Index) Loot->AddItem(TEXT("CaramelChunk"));
    TestEqual(TEXT("Deposit first inventory"), Game->DepositEscapedInventory(Loot), 36);
    TestEqual(TEXT("Warehouse after first deposit"), Game->GetWarehouseItemTotal(), 36);
    auto* Loot2 = NewObject<UCandyFightInventoryComponent>(GetTransientPackage());
    for (int32 Index = 0; Index < 36; ++Index) Loot2->AddItem(TEXT("MintCandy"));
    TestEqual(TEXT("Deposit fills remaining warehouse slots"), Game->DepositEscapedInventory(Loot2), 12);
    TestEqual(TEXT("Warehouse reaches capacity"), Game->GetWarehouseItemTotal(), 48);
    auto* Loot3 = NewObject<UCandyFightInventoryComponent>(GetTransientPackage());
    Loot3->AddItem(TEXT("EnergyDrink"));
    TestEqual(TEXT("Full warehouse rejects deposit"), Game->DepositEscapedInventory(Loot3), 0);
    TestFalse(TEXT("Full warehouse rejects pending store"), Game->StorePendingItem(0, Message));
    TestEqual(TEXT("Failed store keeps pending"), Game->GetPendingItemTotal(), 2);
    TestTrue(TEXT("Withdraw still possible from full warehouse"), Game->WithdrawWarehouseItem(0, Message));
    TestEqual(TEXT("Withdraw frees a warehouse slot"), Game->GetWarehouseItemTotal(), 47);
    TestEqual(TEXT("Withdraw adds pending"), Game->GetPendingItemTotal(), 3);
    return true;
}
#endif
