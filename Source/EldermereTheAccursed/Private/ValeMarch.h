#pragma once
#include "CoreMinimal.h"

class UDemoJourney;
struct FValeMarch
{
    void Open(UDemoJourney& J);
    void Stream(UDemoJourney& J);
    static bool Safe(FVector P);
    static TArray<double,TInlineAllocator<3>> Bridges();
    void Create(UDemoJourney& J,FIntPoint Key);
    TMap<FIntPoint,TWeakObjectPtr<AActor>> Tiles;
    FIntPoint Last=FIntPoint::ZeroValue;
    TArray<FIntPoint> Centres;
    bool Ready=false;
};
namespace March
{
    double Road(double X,double Y);
    double Height(double X,double Y);
    double River(double Y);
    double Lane(double X);
    double Spur(double Y);
    double Loop(double X);
}
