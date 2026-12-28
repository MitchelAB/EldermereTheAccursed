#include "VillageRoute.h"
#include "Misc/ConfigCacheIni.h"
#include "Engine/World.h"

const TArray<FVillageRoute>& FVillageRoute::All()
{
    static const TArray<FVillageRoute> Routes=[] {
        TArray<FVillageRoute> Result;
        TArray<FString> Rows;
        GConfig->GetArray(TEXT("Eldermere.VillageIntro"),TEXT("Routes"),Rows,GGameIni);
        for (const FString& Row:Rows)
        {
            TArray<FString> Parts;
            if (Row.ParseIntoArray(Parts,TEXT(","),true)==4)
                Result.Add(FVillageRoute{FName(*Parts[0]),FName(*Parts[1]),FName(*Parts[2]),FName(*Parts[3])});
        }
        return Result;
    }();
    return Routes;
}

const FVillageRoute* FVillageRoute::Find(FName Profession)
{
    return All().FindByPredicate([Profession](const FVillageRoute& Row){return Row.Profession==Profession;});
}

bool FVillageRoute::InDungeon(const UWorld* World)
{
    return World && (World->GetMapName()==TEXT("L_FirstPassage") || World->GetMapName()==TEXT("L_DungeonBlockout"));
}

bool FVillageRoute::InVillage(const UWorld* World)
{
    return World && World->GetMapName().StartsWith(TEXT("L_Intro_"));
}
