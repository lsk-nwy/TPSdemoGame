#include "CandyFight/Shop/CandyFightShop.h"

namespace
{
    const TArray<FCandyFightShopOffer>& GetOffersInternal()
    {
        static const TArray<FCandyFightShopOffer> Offers = []
        {
            TArray<FCandyFightShopOffer> Result;
            const auto Add = [&Result](FName ItemId, int32 Price)
            {
                FCandyFightShopOffer Offer;
                Offer.ItemId = ItemId;
                Offer.Price = Price;
                Result.Add(Offer);
            };
            Add(TEXT("MintCandy"), 30);
            Add(TEXT("EnergyDrink"), 45);
            Add(TEXT("EmergencyKit"), 80);
            Add(TEXT("CaramelChunk"), 20);
            return Result;
        }();
        return Offers;
    }
}

TArray<FCandyFightShopOffer> UCandyFightShopLibrary::GetOffers()
{
    return GetOffersInternal();
}

bool UCandyFightShopLibrary::FindOffer(FName ItemId, FCandyFightShopOffer& OutOffer)
{
    for (const FCandyFightShopOffer& Offer : GetOffersInternal())
    {
        if (Offer.ItemId == ItemId)
        {
            OutOffer = Offer;
            return true;
        }
    }
    return false;
}

int32 UCandyFightShopLibrary::GetMaxPendingItems()
{
    return 31;
}
