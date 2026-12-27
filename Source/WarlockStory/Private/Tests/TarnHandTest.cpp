#if WITH_DEV_AUTOMATION_TESTS
#include "TarnHands.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "WarlockStoryCampaignMenu.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryPlayerState.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTarnMarksTest,"WarlockStory.Visual.HandMarks",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTarnMarksTest::RunTest(const FString&)
{
    for (const auto& Context:GEngine->GetWorldContexts())
    {
        auto* World=Context.World();
        if (!World || Context.WorldType!=EWorldType::Game || World->GetNetMode()!=NM_Standalone) continue;
        const bool Trail=World->GetMapName()==TEXT("L_TarnTrail_WP");
        if (!Trail && World->GetMapName()!=TEXT("L_DungeonBlockout")) continue;
        auto* PC=World->GetFirstPlayerController();
        auto* Hero=PC ? Cast<AWarlockStoryCharacter>(PC->GetPawn()) : nullptr;
        if (!TestNotNull(TEXT("Player exists"),Hero)) return false;
        auto* Rig=Hero->FindComponentByClass<UTarnHandRig>();
        auto* State=Hero->GetPlayerState<AWarlockStoryPlayerState>();
        if (!TestNotNull(TEXT("Camera hands"),Rig) || !TestNotNull(TEXT("Character state"),State)) return false;
        if (!TestTrue(TEXT("Marked leather available"),Rig->HasMarkedLeather())) return false;
        if (!Trail)
        {
            if (!FParse::Param(FCommandLine::Get(),TEXT("TransientHandTest")) || State->GetActiveEntity()
                || !State->BindAncientEntity(TEXT("WitheredKing")))
            {
                AddError(TEXT("Requires an unbound, transient dungeon test player."));
                return false;
            }
            // Only this process's unbound player state is used. Never create, open or save a campaign.
            TArray<UUserWidget*> Menus;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Menus,UWarlockStoryCampaignMenu::StaticClass(),true);
            for (auto* Menu:Menus) Menu->RemoveFromParent();
        }
        const auto Initial=State->GetCorruption();
        const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Artifacts"));
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=,this,Stage=0,Advance=false,Next=World->GetTimeSeconds()+.5]() mutable
        {
            if (!IsValid(Rig) || !IsValid(State)) { AddError(TEXT("Lost rig or state")); return true; }
            if (World->GetTimeSeconds()<Next || FScreenshotRequest::IsScreenshotRequested()) return false;
            Next=World->GetTimeSeconds()+.45;
            if (!Trail)
            {
                if (!Stage)
                {
                    State->RestoreCampaignCorruption(63);
                    Rig->AdvancePreview(true);
                    Rig->AdvancePreview(false);
                    Rig->Gather(true);
                }
                if (Stage==1)
                {
                    TestEqual(TEXT("Withered King profile"),Rig->Profile(),1);
                    TestTrue(TEXT("Campaign amount tracks saved value"),FMath::IsNearlyEqual(Rig->MarkAmount(),.63f));
                    FScreenshotRequest::RequestScreenshot(Folder/TEXT("DungeonMarks.png"),false,false);

                }
                if (++Stage==3) { State->RestoreCampaignCorruption(Initial); Rig->Gather(false); return true; }
                return false;
            }
            if (Advance)
            {
                Rig->AdvancePreview(Stage>=6);
                Advance=false;
                return false;
            }
            if (!Stage)
            {
                TestEqual(TEXT("Initial level"),Rig->MarkAmount(),0.f);
                Rig->Gather(true);
            }
            else if (Stage<=5)
            {
                TestEqual(TEXT("Preview intensity"),Rig->MarkAmount(),float(Stage-1)*.25f);
                FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("TarnVoid%d.png"),(Stage-1)*25),false,false);
                Advance=true;
            }
            else if (Stage<=7)
            {
                TestEqual(TEXT("Appearance cycle"),Rig->Profile(),Stage-5);
                FScreenshotRequest::RequestScreenshot(Folder/(Stage==6 ? TEXT("TarnWithered.png") : TEXT("TarnCrimson.png")),false,false);
                Advance=true;
            }
            else
            {
                TestEqual(TEXT("Cosmetic only"),State->GetCorruption(),Initial);
                TestNull(TEXT("No bond granted"),State->GetActiveEntity());
                Rig->Gather(false);
                return true;
            }
            ++Stage;
            return false;
        }));
        return true;
    }
    AddError(TEXT("Run in standalone trail or dungeon."));
    return false;
}
#endif
