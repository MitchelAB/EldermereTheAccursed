#pragma once

#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraSystemInstanceController.h"
#include "UObject/UObjectIterator.h"

namespace NiagaraFixtureChecks
{
    inline bool ExpectsRendering()
    {
        return FApp::CanEverRender() && !FParse::Param(FCommandLine::Get(), TEXT("NullRHI"));
    }

    inline TSet<FName> ActiveSystems(const UWorld* World, TSet<FName>& Observed)
    {
        TSet<FName> Active;
        if (!ExpectsRendering())
        {
            return Active;
        }
        for (TObjectIterator<UNiagaraComponent> It; It; ++It)
        {
            if (It->GetWorld() == World && It->IsActive() && It->GetAsset() && It->GetAsset()->IsReadyToRun())
            {
                const auto Controller = It->GetSystemInstanceController();
                if (Controller.IsValid() && Controller->IsValid() && !Controller->IsComplete())
                {
                    Active.Add(It->GetAsset()->GetFName());
                    Observed.Add(It->GetAsset()->GetFName());
                }
            }
        }
        return Active;
    }
}
