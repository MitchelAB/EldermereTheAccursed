#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "NiagaraFixtureChecks.h"
#include "WarlockStoryArcanePhysicsProp.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"

namespace
{
    constexpr EWarlockStorySpellSlot GravityFixtureSlot = EWarlockStorySpellSlot::AbilityTwo;

    class FGravityPracticeCheck final : public IAutomationLatentCommand
    {
    public:
        FGravityPracticeCheck(FAutomationTestBase& InTest, AWarlockStoryCharacter& InPlayer,
            AWarlockStoryArcanePhysicsProp& InProp)
            : Test(InTest), Player(&InPlayer), Prop(&InProp), Start(InProp.GetActorLocation()),
              CastPosition(Start.X + 50.0, -70.0, InPlayer.GetActorLocation().Z),
              Deadline(FPlatformTime::Seconds() + (InPlayer.GetNetMode() == NM_ListenServer ? 85.0 : 18.0))
        {
        }

        bool Update() override
        {
            if (!Player.IsValid() || !Prop.IsValid() || FPlatformTime::Seconds() > Deadline)
            {
                Test.AddError(FString::Printf(TEXT("Gravity check timed out at step %d. Displacement: %.1f cm."), Step,
                    Prop.IsValid() ? FVector::Dist2D(Start, Prop->GetActorLocation()) : 0.0));
                return true;
            }
            bHoldFxActive = NiagaraFixtureChecks::ActiveSystems(Player->GetWorld(), ObservedFx).Contains(TEXT("NS_GravityHold"));
            if (Player->GetNetMode() == NM_ListenServer)
            {
                return CheckHost();
            }

            auto* Controller = Cast<APlayerController>(Player->GetController());
            auto* Spells = Player->GetSpellcasting();
            const auto* Gravity = Spells->GetSlotSpell(GravityFixtureSlot);
            if (!Controller || !Gravity)
            {
                return false;
            }
            if (Step == 0)
            {
                Test.TestEqual(TEXT("Gravity is available in the arena's default second ability"), Gravity->GetFName(),
                    FName(TEXT("DA_FixtureGravity")));
                Test.TestTrue(TEXT("Gravity is arena-only and configured as a grab"),
                    Gravity->bPracticeOnly && Gravity->Targeting == EWarlockStorySpellTargeting::PhysicsGrab);
                if (Player->HasAuthority())
                {
                    auto* State = Player->GetPlayerState<AWarlockStoryPlayerState>();
                    Test.TestTrue(TEXT("Choose Withered King for the access check"), State->SetPracticeEntity(TEXT("WitheredKing")));
                    Test.TestNull(TEXT("Withered King cannot use Gravity"), Spells->GetSlotSpell(GravityFixtureSlot));
                    Test.TestTrue(TEXT("Crimson Sovereign can use Gravity"),
                        State->SetPracticeEntity(TEXT("CrimsonSovereign")) && Spells->GetSlotSpell(GravityFixtureSlot) == Gravity);
                    Player->SetActorLocation(CastPosition, false, nullptr, ETeleportType::TeleportPhysics);
                }
                ++Step;
            }
            if (Step == 1 && FVector::Dist2D(Player->GetActorLocation(), CastPosition) < 30.0)
            {
                const FVector Camera = Player->GetFirstPersonCamera()->GetComponentLocation();
                Controller->SetControlRotation((Prop->GetActorLocation() - Camera).Rotation());
                Spells->CastSlot(GravityFixtureSlot);
                ++Step;
            }
            if (Step == 2 && Player->GetResources()->GetMana() == 85.0f && Spells->GetHeldProp() == Prop.Get())
            {
                // Raise the aim while holding. The listen client sends this aim to the authority.
                const FRotator Aim = Controller->GetControlRotation();
                Controller->SetControlRotation(FRotator(2.0, Aim.Yaw, 0.0));
                if (Player->GetNetMode() == NM_Standalone && FParse::Param(FCommandLine::Get(), TEXT("GravityFxPreview")))
                {
                    PreviewEarliest = FPlatformTime::Seconds() + 0.45;
                }
                ++Step;
            }
            if (Step == 3 && Spells->GetHeldProp() == Prop.Get() && Prop->GetActorLocation().Z > Start.Z + 60.0
                && FPlatformTime::Seconds() >= PreviewEarliest)
            {
                if (!bPreviewRequested && Player->GetNetMode() == NM_Standalone && bHoldFxActive
                    && FParse::Param(FCommandLine::Get(), TEXT("GravityFxPreview")))
                {
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("GravityNiagaraHold.png"), false, false);
                    bPreviewRequested = true;
                    return false;
                }
                Test.AddInfo(TEXT("The held stone followed the raised aim before release."));
                Spells->CastSlot(GravityFixtureSlot);
                ++Step;
            }
            if (Step == 4 && Spells->GetHeldProp() == nullptr && Spells->GetSlotCooldownRemaining(GravityFixtureSlot) > 0.0f)
            {
                Spells->CastSlot(GravityFixtureSlot);
                ++Step;
            }
            if (Step == 5 && Spells->GetSlotCooldownRemaining(GravityFixtureSlot) <= 0.0f
                && FVector::Dist2D(Start, Prop->GetActorLocation()) > 45.0)
            {
                CheckGravityEffects();
                Test.TestEqual(TEXT("The rejected cooldown cast spends no extra mana"), Player->GetResources()->GetMana(), 85.0f);
                Test.TestTrue(TEXT("The stone moved away from the caster"), Prop->GetActorLocation().Y < Start.Y - 45.0);
                if (Player->HasAuthority())
                {
                    Prop->Reset();
                    // The irregular stone rolls as it settles. Reset goes to its authored spawn, before settling.
                    Test.TestTrue(TEXT("Reset restores the stone's authored spawn position"),
                        Prop->GetActorLocation().Equals(FVector(-960.0, -300.0, 80.0), 2.0));
                    Player->GetResources()->TrySpendMana(85.0f);
                    const FVector Camera = Player->GetFirstPersonCamera()->GetComponentLocation();
                    Controller->SetControlRotation((Prop->GetActorLocation() - Camera).Rotation());
                    Spells->CastSlot(GravityFixtureSlot);
                    Test.TestNull(TEXT("A player without mana cannot grab the stone"), Spells->GetHeldProp());
                }
                return true;
            }
            return false;
        }

    private:
        void CheckGravityEffects()
        {
            if (NiagaraFixtureChecks::ExpectsRendering())
            {
                Test.TestTrue(TEXT("The grab pulse Niagara system ran"), ObservedFx.Contains(TEXT("NS_GravityGrab")));
                Test.TestTrue(TEXT("The attached hold Niagara system ran"), ObservedFx.Contains(TEXT("NS_GravityHold")));
                Test.TestTrue(TEXT("The directional throw Niagara system ran"), ObservedFx.Contains(TEXT("NS_GravityThrow")));
                Test.TestFalse(TEXT("The hold effect was removed upon throw"), bHoldFxActive);
            }
        }

        bool CheckHost()
        {
            for (TActorIterator<AWarlockStoryCharacter> It(Player->GetWorld()); It; ++It)
            {
                auto* Remote = *It;
                auto* Controller = Cast<APlayerController>(Remote->GetController());
                if (Remote == Player.Get() || !Controller)
                {
                    continue;
                }
                if (Step == 0)
                {
                    Remote->SetActorLocation(CastPosition, false, nullptr, ETeleportType::TeleportPhysics);
                    Controller->ClientSetLocation(CastPosition, FRotator::ZeroRotator);
                    ++Step;
                }
                bObservedHold |= Remote->GetSpellcasting()->GetHeldProp() == Prop.Get();
                if (bObservedHold && Remote->GetSpellcasting()->GetHeldProp() == nullptr
                    && Remote->GetResources()->GetMana() == 85.0f && Prop->GetActorLocation().Y < Start.Y - 45.0)
                {
                    CheckGravityEffects();
                    Test.TestTrue(TEXT("The client request moved the authoritative physics prop"), Prop->HasAuthority());
                    Test.TestEqual(TEXT("Host mana stays full"), Player->GetResources()->GetMana(), 100.0f);
                    return true;
                }
            }
            return false;
        }

        FAutomationTestBase& Test;
        TWeakObjectPtr<AWarlockStoryCharacter> Player;
        TWeakObjectPtr<AWarlockStoryArcanePhysicsProp> Prop;
        FVector Start;
        FVector CastPosition;
        double Deadline;
        double PreviewEarliest = 0.0;
        int32 Step = 0;
        bool bObservedHold = false;
        bool bHoldFxActive = false;
        bool bPreviewRequested = false;
        TSet<FName> ObservedFx;
    };

    bool QueueGravityFixture(FAutomationTestBase& Test, ENetMode Mode)
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (!World || World->WorldType != EWorldType::Game || World->GetNetMode() != Mode
                || World->GetMapName() != TEXT("L_ArcaneTestingGrounds"))
            {
                continue;
            }
            const auto* Controller = World->GetFirstPlayerController();
            auto* Player = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
            AWarlockStoryArcanePhysicsProp* FrontProp = nullptr;
            for (TActorIterator<AWarlockStoryArcanePhysicsProp> It(World); It; ++It)
            {
                if (!FrontProp || It->GetActorLocation().X > FrontProp->GetActorLocation().X)
                {
                    FrontProp = *It;
                }
            }
            if (Player && FrontProp)
            {
                ADD_LATENT_AUTOMATION_COMMAND(FGravityPracticeCheck(Test, *Player, *FrontProp));
                return true;
            }
        }
        Test.AddError(TEXT("Load the Arcane Testing Grounds with the physics stones and a controller."));
        return false;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryGravityStandalone, "WarlockStory.GravityFixture.Standalone",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryGravityStandalone::RunTest(const FString& Parameters) { return QueueGravityFixture(*this, NM_Standalone); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryGravityHost, "WarlockStory.GravityFixture.Host",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryGravityHost::RunTest(const FString& Parameters) { return QueueGravityFixture(*this, NM_ListenServer); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryGravityClient, "WarlockStory.GravityFixture.Client",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryGravityClient::RunTest(const FString& Parameters) { return QueueGravityFixture(*this, NM_Client); }

#endif
