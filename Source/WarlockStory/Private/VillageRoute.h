#pragma once
#include "CoreMinimal.h"

struct FVillageRoute
{
    FName Profession, Village, Dungeon, Boss;

    FString Map() const { return TEXT("/Game/WarlockStory/Dev/Villages/L_Intro_")+Village.ToString(); }
    FName Gate() const { return FName(*(TEXT("Intro.Profession.")+Profession.ToString())); }
    static const TArray<FVillageRoute>& All();
    static const FVillageRoute* Find(FName Profession);
    static bool InDungeon(const UWorld* World);
    static bool InVillage(const UWorld* World);
};
