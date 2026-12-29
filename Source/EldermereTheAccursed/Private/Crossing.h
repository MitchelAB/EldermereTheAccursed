#pragma once
#include "CoreMinimal.h"
namespace CrossingData
{
    enum EPlace {Resident,Inn,Shop,Smith,Shelter,Board,Porter,Fork,Sacks,Wreck,Cache,Ruins,Camp,Shrine,Pack,Study};
    struct FPlace {const TCHAR* Title; const TCHAR* Verb; double North,East;};
    // East=999 follows the main trail. 999 in North follows the crossroad.
    inline constexpr FPlace Places[]={
        {TEXT("Elin  /  Resident"),TEXT("Speak with Elin"),8.65,3.67},
        {TEXT("Nell  /  Innkeeper"),TEXT("Rest at the inn"),4.4,-1.8},
        {TEXT("Kit  /  Provisioner"),TEXT("Trade draughts"),5.25,4.96},
        {TEXT("Garran  /  Smith"),TEXT("Appraise equipment"),-8.1,1.5},
        {TEXT("Sera  /  Keeper"),TEXT("Visit the shelter"),-7,-4.2},
        {TEXT("Public notices"),TEXT("Read the board"),-.7,-3.7},
        {TEXT("Wyn  /  Road warden"),TEXT("Ask about the road"),11.85,1.55},
        {TEXT("The fork"),TEXT("Inspect the broken fence"),47,999},
        {TEXT("Spilled rye"),TEXT("Examine the sacks"),71,999},
        {TEXT("The missing cart"),TEXT("Search the wagon"),89,999},
        {TEXT("Old watch"),TEXT("Search the kegs"),58,2.9},
        {TEXT("Roadside reliquary"),TEXT("Study the carving"),999,-125},
        {TEXT("Overrun camp"),TEXT("Look for survivors"),999,85},
        {TEXT("Disturbed shrine"),TEXT("Examine the shrine"),-97,999},
        {TEXT("Ravenous pack"),TEXT("Follow the tracks"),121,999}
    };
    FVector Point(int Index);
}
