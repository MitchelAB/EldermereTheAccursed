#pragma once
#include "CoreMinimal.h"
struct FRouterLease
{
    FCriticalSection Lock;
    TAtomic<bool> Stop{false},Done{false};
    FString Status,External;
    void Update(const FString& Text,const FString& IP={})
    {
        FScopeLock Guard(&Lock);Status=Text;External=IP;
    }
    static TSharedPtr<FRouterLease,ESPMode::ThreadSafe> Start(int Port);
    static FString LocalIP();
};
