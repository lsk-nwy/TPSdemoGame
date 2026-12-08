#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CandyFight/Flow/CandyFightFlow.h"
#include "CandyFight/Inventory/CandyFightInventoryComponent.h"
#include "CandyFight/Inventory/CandyFightItem.h"
#include "CandyFight/Shop/CandyFightShop.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCandyFightShopCatalogTest, "CandyFight.Shop.Catalog",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCandyFightShopCatalogTest::RunTest(const FString& Parameters)
{
    const TArray<FCandyFightShopOffer> Offers = UCandyFightShopLibrary::GetOffers();
    TestTrue(TEXT("Shop has offers"), Offers.Num() >= 4);
    TestEqual(TEXT("Pending capacity leaves room for test drops"), UCandyFightShopLibrary::GetMaxPendingItems(), 31);
    TSet<FName> Seen;
    for (const FCandyFightShopOffer& Offer : Offers)
    {
        TestFalse(TEXT("Offer id is set"), Offer.ItemId.IsNone());
        TestTrue(TEXT("Offer price is positive"), Offer.Price > 0);
        TestFalse(TEXT("Offer ids are unique"), Seen.Contains(Offer.ItemId));
        Seen.Add(Offer.ItemId);
        FCandyFightItemDefinition Item;
        TestTrue(TEXT("Offer item exists in item catalog"), UCandyFightItemLibrary::FindItem(Offer.ItemId, Item));
    }
    FCandyFightShopOffer Missing;
    TestFalse(TEXT("Unknown offer rejected"), UCandyFightShopLibrary::FindOffer(TEXT("MissingItem"), Missing));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCandyFightShopPurchaseTest, "CandyFight.Shop.PurchaseAndGrant",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCandyFightShopPurchaseTest::RunTest(const FString& Parameters)
{
    auto* Game = NewObject<UCandyFightGameInstance>();
    if (!TestNotNull(TEXT("GameInstance"), Game)) return false;
    auto* Inventory = NewObject<UCandyFightInventoryComponent>(GetTransientPackage());
    if (!TestNotNull(TEXT("Inventory"), Inventory)) return false;

    TestEqual(TEXT("Demo starting gold"), Game->GetLobbyGold(), 100);
    FText Message;
    TestTrue(TEXT("Buy mint candy"), Game->TryPurchaseItem(TEXT("MintCandy"), Message));
    TestEqual(TEXT("Price deducted"), Game->GetLobbyGold(), 70);
    TestEqual(TEXT("Item queued"), Game->GetPendingItemTotal(), 1);
    TestEqual(TEXT("Offer count per item"), Game->GetPendingItemCount(TEXT("MintCandy")), 1);
    TestEqual(TEXT("Queued item id"), Game->PendingItems[0].ToString(), FString(TEXT("MintCandy")));

    TestFalse(TEXT("Cannot afford emergency kit"), Game->TryPurchaseItem(TEXT("EmergencyKit"), Message));
    TestTrue(TEXT("Insufficient message"), Message.ToString().Contains(TEXT("不足")));
    TestEqual(TEXT("Failed purchase keeps gold"), Game->GetLobbyGold(), 70);
    TestEqual(TEXT("Failed purchase keeps queue"), Game->GetPendingItemTotal(), 1);

    Game->BankRunGold(50);
    TestEqual(TEXT("Run gold is banked"), Game->GetLobbyGold(), 120);
    Game->BankRunGold(-10);
    TestEqual(TEXT("Negative bank is ignored"), Game->GetLobbyGold(), 120);
    TestTrue(TEXT("Buy emergency kit after banking"), Game->TryPurchaseItem(TEXT("EmergencyKit"), Message));
    TestEqual(TEXT("Second purchase deducted"), Game->GetLobbyGold(), 40);
    TestEqual(TEXT("Two queued items"), Game->GetPendingItemTotal(), 2);

    TestEqual(TEXT("Grant both items"), Game->GrantPendingItems(Inventory), 2);
    TestEqual(TEXT("Queue cleared"), Game->GetPendingItemTotal(), 0);
    TestEqual(TEXT("Inventory has both items"), Inventory->GetUsedSlotCount(), 2);
    TestFalse(TEXT("Unknown purchase rejected"), Game->TryPurchaseItem(TEXT("MissingItem"), Message));

    // 订购上限：预留 5 格给战斗内的测试掉落物。
    Game->BankRunGold(100000);
    for (int32 Index = 0; Index < UCandyFightShopLibrary::GetMaxPendingItems(); ++Index)
    {
        TestTrue(TEXT("Can fill pending queue"), Game->TryPurchaseItem(TEXT("CaramelChunk"), Message));
    }
    TestEqual(TEXT("Pending queue at capacity"), Game->GetPendingItemTotal(), 31);
    const int32 GoldAtCapacity = Game->GetLobbyGold();
    TestFalse(TEXT("Capacity rejects further purchases"), Game->TryPurchaseItem(TEXT("CaramelChunk"), Message));
    TestEqual(TEXT("Capacity failure keeps gold"), Game->GetLobbyGold(), GoldAtCapacity);
    TestEqual(TEXT("Capacity failure keeps queue"), Game->GetPendingItemTotal(), 31);
    auto* SecondInventory = NewObject<UCandyFightInventoryComponent>(GetTransientPackage());
    TestEqual(TEXT("Grant capacity-sized queue"), Game->GrantPendingItems(SecondInventory), 31);
    TestEqual(TEXT("Second inventory has queue"), SecondInventory->GetUsedSlotCount(), 31);
    return true;
}
#endif
