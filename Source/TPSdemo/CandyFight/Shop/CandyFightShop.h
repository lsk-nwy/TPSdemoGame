#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CandyFightShop.generated.h"

/** 大厅商店的一个报价。商品定义仍使用原有物品目录，商店只负责任务/价格。 */
USTRUCT(BlueprintType)
struct TPSDEMO_API FCandyFightShopOffer
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Shop")
    FName ItemId;

    UPROPERTY(BlueprintReadOnly, Category = "Shop")
    int32 Price = 0;
};

/**
 * 大厅商店目录。购买结果由 GameInstance 持有，跨 OpenLevel 保留；
 * 这个库只提供静态报价，方便后续替换成 DataTable。
 */
UCLASS()
class TPSDEMO_API UCandyFightShopLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure, Category = "CandyFight|Shop")
    static TArray<FCandyFightShopOffer> GetOffers();

    UFUNCTION(BlueprintPure, Category = "CandyFight|Shop")
    static bool FindOffer(FName ItemId, FCandyFightShopOffer& OutOffer);

    /** 预留 5 格给战斗内测试掉落物，最多可订购 31 件。 */
    UFUNCTION(BlueprintPure, Category = "CandyFight|Shop")
    static int32 GetMaxPendingItems();
};
