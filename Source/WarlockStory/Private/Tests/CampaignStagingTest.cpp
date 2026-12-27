#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "WarlockStorySpellVisual.h"
#include "HighlandServant.h"
#include "WarlockStoryUndeadMinion.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "WarlockStoryNiagaraFx.h"
#include "WarlockStoryAudioOptions.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WarlockStoryArcanePhysicsProp.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryCorruptionTrial.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryTargetDummy.h"
#include "WarlockStoryUndeadMinion.h"

namespace
{
    constexpr auto StarterAttack = EWarlockStorySpellSlot::LeftHand;
    template <typename T>
    T* FindStagingActor(UWorld& World)
    {
        TActorIterator<T> It(&World);
        return It ? *It : nullptr;
    }

    bool VerifyStarterKit(FAutomationTestBase& Test, FName EntityId, FName Attack, FName Utility)
    {
        FString Run;
        FGuid RunId;
        if (!FParse::Value(FCommandLine::Get(), TEXT("WarlockCampaignTestRun="), Run) || !FGuid::Parse(Run, RunId))
        {
            Test.AddError(TEXT("Use a fresh isolated campaign test GUID."));
            return false;
        }

        UWorld* World = nullptr;
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            if (Context.WorldType == EWorldType::Game && AWarlockStoryCampaignGameMode::IsCampaignStaging(Context.World()))
            {
                World = Context.World();
                break;
            }
        }
        auto* Controller = World ? Cast<AWarlockStoryCampaignController>(World->GetFirstPlayerController()) : nullptr;
        auto* Player = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
        if (!Test.TestNotNull(TEXT("Campaign staging player"), Player))
        {
            return false;
        }
        auto* Spells = Player->GetSpellcasting();
        auto* Resources = Player->GetResources();
        Test.TestTrue(TEXT("Unbound staging does not offer generic arena fixtures"), Spells->GetAvailableSpells().IsEmpty());
        FText Message;
        if (!Test.TestTrue(TEXT("Create the isolated campaign"), Controller->CreateCampaign(0, TEXT("Starter Practice"), EntityId, Message)))
        {
            Test.AddError(Message.ToString());
            return false;
        }
        Controller->EnterStaging();
        const auto* Left = Spells->GetSlotSpell(StarterAttack);
        const auto& Available = Spells->GetAvailableSpells();
        const int32 ExpectedCount = EntityId == TEXT("CrimsonSovereign") ? 2 : 3;
        if (!Test.TestEqual(TEXT("Exact introductory kit size"), Available.Num(), ExpectedCount)
            || !Test.TestTrue(TEXT("First spell occupies the single two-handed slot"), Left && Left->CatalogueId == Attack && Available[0] == Left)
            || !Test.TestTrue(TEXT("Ordered secondary and shared Soul Strike"), Available[1]->CatalogueId == Utility
                && Available.Last()->CatalogueId == TEXT("SoulStrike")))
        {
            return false;
        }
        for (const auto& Spell : Available)
        {
            Test.TestTrue(TEXT("Every grant is an eligible catalogue spell"), !Spell->bPracticeOnly
                && !Spell->CatalogueId.IsNone() && Spells->CanUseSpell(Spell));
        }
        const auto* Generic = LoadObject<UWarlockStorySpellDefinition>(nullptr, TEXT("/Game/WarlockStory/Dev/DA_FixtureLance.DA_FixtureLance"));
        const auto* Ultimate = LoadObject<UWarlockStorySpellDefinition>(nullptr, TEXT("/Game/WarlockStory/Dev/Spellbook/DA_EventHorizon.DA_EventHorizon"));
        const auto* ForeignStarter = LoadObject<UWarlockStorySpellDefinition>(nullptr, EntityId == TEXT("CrimsonSovereign")
            ? TEXT("/Game/WarlockStory/Campaign/Spells/DA_VoidBolt.DA_VoidBolt")
            : TEXT("/Game/WarlockStory/Campaign/Spells/DA_BloodLance.DA_BloodLance"));
        if (Test.TestTrue(TEXT("Non-starter assets load for negative checks"), Generic && Ultimate && ForeignStarter))
        {
            Test.TestFalse(TEXT("Fixture Lance stays locked"), Spells->CanUseSpell(Generic));
            Test.TestFalse(TEXT("The starter kit cannot unlock an ultimate"), Spells->CanUseSpell(Ultimate));
            Test.TestFalse(TEXT("Another entity's starter stays locked"), Spells->CanUseSpell(ForeignStarter));
        }

        for (const auto Slot : {EWarlockStorySpellSlot::RightHand, EWarlockStorySpellSlot::AbilityOne,
            EWarlockStorySpellSlot::AbilityTwo})
        {
            const float Before = Resources->GetMana();
            Spells->RequestEquipSpell(Slot, 1);
            Spells->CastSlot(Slot);
            Test.TestTrue(TEXT("Locked slots reject equip and cast"), !Spells->GetSlotSpell(Slot)
                && Resources->GetMana() == Before && Spells->GetPrimarySpell() == Left);
        }
        Spells->RequestEquipSpell(StarterAttack, ExpectedCount - 1);
        Test.TestTrue(TEXT("Soul Strike is selectable"), Spells->GetPrimarySpell() == Available.Last());
        Spells->RequestEquipSpell(StarterAttack, 0);

        auto* Target = FindStagingActor<AWarlockStoryTargetDummy>(*World);
        if (!Test.TestNotNull(TEXT("The staging target is present"), Target))
        {
            return false;
        }
        const auto AimAt = [&](const FVector& Point)
        {
            Controller->SetControlRotation((Point - Player->GetFirstPersonCamera()->GetComponentLocation()).Rotation());
        };
        AimAt(Target->GetActorLocation());
        const float BeforeAttack = Target->GetHealth();
        auto* State = Player->GetPlayerState<AWarlockStoryPlayerState>();
        Test.TestEqual(TEXT("A new staging character starts without corruption"), State->GetCorruption(), 0);
        for (TActorIterator<AWarlockStoryCorruptionTrial> It(World); It; ++It)
        {
            if (It->GetActorLocation().X > -250.0)
            {
                IWarlockStoryInteractable::Execute_Interact(*It, Player);
            }
        }
        Test.TestEqual(TEXT("The staging reliquary applies its exposure event"), State->GetCorruption(), 20);
        Resources->RemoveHealth(40.0f);
        const float BeforeHeal = Resources->GetHealth();
        Spells->CastPrimary();
        Test.TestTrue(TEXT("The cast applies its own cooldown"), Spells->GetPrimaryCooldownRemaining() > 0.0f);
        if (Left->Targeting == EWarlockStorySpellTargeting::Projectile)
        {
            Test.TestEqual(TEXT("Projectile damage waits for impact"), Target->GetHealth(), BeforeAttack);
        }
        Controller->CampaignMenu();
        Controller->EnterStaging();
        Test.TestTrue(TEXT("Reopening setup does not reset spell cooldowns"), Spells->GetSlotCooldownRemaining(StarterAttack) > 0.0f);
        const double Deadline = FPlatformTime::Seconds() + 8.0;
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, &Test]()
        {
            if (Spells->GetPrimaryCooldownRemaining() > 0.0f && FPlatformTime::Seconds() < Deadline)
            {
                return false;
            }
            Test.TestTrue(TEXT("Corruption increases starter damage"),
                FMath::IsNearlyEqual(BeforeAttack - Target->GetHealth(), Left->Damage * 1.05f, 0.05f));
            Test.TestEqual(TEXT("Only Blood Lance triggers Forbidden Vitality"), Resources->GetHealth() > BeforeHeal,
                EntityId == TEXT("CrimsonSovereign"));
            Test.TestFalse(TEXT("Unknown corruption events have no effect"), State->ApplyCorruptionEvent(TEXT("UnknownCorruptionEvent")));
            for (int32 Repeat = 0; Repeat < 6; ++Repeat)
            {
                Controller->CorruptionPractice(TEXT("Expose"));
            }
            Test.TestEqual(TEXT("Corruption cannot exceed its bound"), State->GetCorruption(), AWarlockStoryPlayerState::MaxCorruption);
            for (int32 Repeat = 0; Repeat < 6; ++Repeat)
            {
                Controller->CorruptionPractice(TEXT("Resist"));
            }
            Test.TestEqual(TEXT("Resistance cannot reduce corruption below zero"), State->GetCorruption(), 0);
            Spells->RequestEquipSpell(StarterAttack, ExpectedCount - 1);
            Target->Tags.AddUnique(TEXT("Spectral"));
            const float BeforeStrike = Target->GetHealth();
            Spells->CastPrimary();
            Test.TestTrue(TEXT("Instant Soul Strike gains spectral damage"),
                FMath::IsNearlyEqual(BeforeStrike - Target->GetHealth(), Spells->GetPrimarySpell()->Damage * 1.5f, 0.05f));
            Target->Tags.Remove(TEXT("Spectral"));
            return true;
        }));
        return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryVoidStarterKit, "WarlockStory.Staging.Void",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryVoidStarterKit::RunTest(const FString& Parameters)
{
    return VerifyStarterKit(*this, TEXT("UnboundVoid"), TEXT("VoidBolt"), TEXT("GravitationalPull"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryWitheredStarterKit, "WarlockStory.Staging.Withered",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryWitheredStarterKit::RunTest(const FString& Parameters)
{
    return VerifyStarterKit(*this, TEXT("WitheredKing"), TEXT("ShadowLash"), TEXT("RaiseTheDead"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryCrimsonStarterKit, "WarlockStory.Staging.Crimson",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryCrimsonStarterKit::RunTest(const FString& Parameters)
{
    return VerifyStarterKit(*this, TEXT("CrimsonSovereign"), TEXT("BloodLance"), TEXT("SoulStrike"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryDemoSpells, "WarlockStory.Demo.Spells",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryDemoSpells::RunTest(const FString& Parameters)
{
    FString Entity;
    FGuid Profile;
    if (!FParse::Value(FCommandLine::Get(), TEXT("DemoEntity="), Entity)
        || !FParse::Value(FCommandLine::Get(), TEXT("WarlockCampaignTestRun="), Profile)) return false;
    UWorld* World = nullptr;
    for (const auto& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType == EWorldType::Game && Context.World() && Context.World()->GetMapName() == TEXT("L_DungeonBlockout"))
            World = Context.World();
    }
    auto* Controller = World ? Cast<AWarlockStoryCampaignController>(World->GetFirstPlayerController()) : nullptr;
    auto* Pawn = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
    FText Error;
    if (!Pawn || !Controller->CreateCampaign(0, TEXT("Demo"), FName(*Entity), Error))
    {
        AddError(TEXT("Requires a fresh dungeon profile. ") + Error.ToString());
        return false;
    }
    Controller->EnterStaging();
    auto* Spells = Pawn->GetSpellcasting();
    const int32 Count = Spells->GetAvailableSpells().Num();
    TestEqual(TEXT("Only the entity's starter kit"), Count, Entity == TEXT("CrimsonSovereign") ? 2 : 3);
    ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this, Index = 0, Phase = 0,
        Next = World->GetTimeSeconds() + 1.0, Previous = 0.0, Samples = TArray<double>(), Deadline = FPlatformTime::Seconds() + 26.0]() mutable
    {
        if (FPlatformTime::Seconds() > Deadline)
        {
            AddError(TEXT("Timed out during spell showcase"));
            return true;
        }
        const double WallTime = FPlatformTime::Seconds();
        if (Previous > 0.0) Samples.Add((WallTime - Previous) * 1000.0);
        if (Index || Phase || World->GetTimeSeconds() >= Next) Previous = WallTime;
        if (World->GetTimeSeconds() < Next || (Spells->GetPrimaryCooldownRemaining() > 0.0f && Phase == 0)) return false;
        if (Phase == 0 && Index > 0)
        {
            TestTrue(TEXT("Previous cast and contact layers expired"), FindStagingActor<AWarlockStorySpellVisual>(*World) == nullptr);
        }
        if (Index >= Count)
        {
            if (FParse::Param(FCommandLine::Get(), TEXT("WarlockAudioTest")))
            {
                if (Phase == 0)
                {
                    const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
                    Controller->InputKey(FInputKeyEventArgs(nullptr, Device, EKeys::F10, IE_Pressed, 1.f, false, FPlatformTime::Cycles64()));
                    Phase = 3;
                    return false;
                }
                TArray<UUserWidget*> Panels;
                UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Panels, UWarlockStoryAudioOptions::StaticClass());
                if (Panels.IsEmpty()) return false;
                TestTrue(TEXT("F10 pauses the solo dungeon"), UGameplayStatics::IsGamePaused(World));
                CastChecked<UButton>(Panels[0]->GetWidgetFromName(TEXT("OptionsBack")))->OnClicked.Broadcast();
                TestFalse(TEXT("Back resumes the dungeon"), UGameplayStatics::IsGamePaused(World));
            }
            if (Samples.Num())
            {
                double Sum = 0;
                for (double Frame : Samples) Sum += Frame;
                Samples.Sort();
                AddInfo(FString::Printf(TEXT("Demo wall frames %d, mean %.2f ms, p95 %.2f ms, including screenshots"),
                    Samples.Num(), Sum / Samples.Num(), Samples[FMath::FloorToInt(0.95 * (Samples.Num()-1))]));
            }
            return true;
        }
        auto* Definition = Spells->GetAvailableSpells()[Index].Get();
        const FName Id = Definition->CatalogueId;
        if (Phase == 0)
        {
            Spells->RequestEquipSpell(StarterAttack, Index);
            if (!TestTrue(TEXT("Equipped requested spell"), Spells->GetPrimarySpell() == Definition)) return true;
            AActor* Target = FindStagingActor<AWarlockStoryTargetDummy>(*World);
            if (Id == TEXT("GravitationalPull")) Target = FindStagingActor<AWarlockStoryArcanePhysicsProp>(*World);
            if (!TestNotNull(TEXT("Authored demo target"), Target)) return true;
            const FVector Point = Id == TEXT("RaiseTheDead") ? FVector(-125, 65, 80) : Target->GetActorLocation();
            Controller->SetControlRotation((Point - Pawn->GetFirstPersonCamera()->GetComponentLocation()).Rotation());
            Next = World->GetTimeSeconds() + 0.35;
            Phase = 1;
        }
        else if (Phase == 1)
        {
            Spells->CastPrimary();
            Next = World->GetTimeSeconds() + (Id == TEXT("RaiseTheDead") ? 0.91 : Definition->Targeting == EWarlockStorySpellTargeting::Projectile ? 0.27 : 0.085);
            Phase = 2;
        }
        else
        {
            auto* Expected = WarlockStoryNiagaraFx::FlightSystem(*Pawn, Definition->School);
            bool bSawProfile = false;
            for (auto* Visual : TActorRange<AWarlockStorySpellVisual>(World))
            {
                TInlineComponentArray<UNiagaraComponent*> Layers(Visual);
                for (const auto* Layer : Layers)
                {
                    bSawProfile |= Expected && Layer->GetAsset() == Expected && Layer->IsActive();
                }
            }
            TestTrue(Id.ToString() + TEXT(" has its active school Niagara layer"), bSawProfile);
            if (Id==TEXT("RaiseTheDead"))
            {
                bool bRig=false;
                for (auto* Minion : TActorRange<AWarlockStoryUndeadMinion>(World))
                {
                    auto* Body=Minion->FindComponentByClass<UHighlandWalkerBody>();
                    bRig |= Body && Body->IsComponentTickEnabled() && Body->Parts.Num()==8;
                }
                TestTrue(TEXT("Raised dungeon servant has an active articulated body"),bRig);
            }
            const FString Shot = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Artifacts") / (Entity + TEXT("_") + Id.ToString() + TEXT(".png")));
            FScreenshotRequest::RequestScreenshot(Shot, true, false);
            Next = World->GetTimeSeconds() + 1.05;
            ++Index;
            Phase = 0;
        }
        return false;
    }));
    return true;
}

#endif
