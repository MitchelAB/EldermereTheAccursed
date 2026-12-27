#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStorySpellProjectile.h"
#include "WarlockStoryTargetDummy.h"

namespace
{
    const FVector CastPosition(260.0, -540.0, 96.0);
    const FVector TargetPosition(260.0, 130.0, 96.0);
    const FVector HostPosition(-310.0, -540.0, 96.0);
    constexpr auto ShotSlot = EWarlockStorySpellSlot::LeftHand;

    UWorld* FindArena(ENetMode Mode)
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (World && Context.WorldType == EWorldType::Game && World->GetNetMode() == Mode
                && World->GetMapName() == TEXT("L_ArcaneTestingGrounds"))
            {
                return World;
            }
        }
        return nullptr;
    }

    AWarlockStoryTargetDummy* FindShotTarget(UWorld& World)
    {
        for (TActorIterator<AWarlockStoryTargetDummy> It(&World); It; ++It)
        {
            if (It->GetActorLocation().Equals(TargetPosition, 10.0))
            {
                return *It;
            }
        }
        return nullptr;
    }

    const AWarlockStorySpellProjectile* FindProjectile(const AWarlockStoryCharacter& Player)
    {
        for (TActorIterator<AWarlockStorySpellProjectile> It(Player.GetWorld()); It; ++It)
        {
            if (It->GetInstigator() == &Player)
            {
                return *It;
            }
        }
        return nullptr;
    }

    AWarlockStoryTargetDummy* SpawnShotTarget(UWorld& World)
    {
        return World.SpawnActor<AWarlockStoryTargetDummy>(TargetPosition, FRotator::ZeroRotator);
    }

    AActor* SpawnShotCover(UWorld& World)
    {
        auto* Cover = World.SpawnActor<AActor>();
        if (!Cover)
        {
            return nullptr;
        }
        auto* Collision = NewObject<UBoxComponent>(Cover);
        Collision->SetBoxExtent(FVector(65.0, 12.0, 110.0));
        Collision->SetCollisionProfileName(TEXT("BlockAll"));
        Collision->SetCanEverAffectNavigation(false);
        Cover->SetRootComponent(Collision);
        Collision->RegisterComponent();
        Cover->SetActorLocation(FVector(260.0, -165.0, 110.0));
        return Cover;
    }

    class FCheckProjectileCasts final : public IAutomationLatentCommand
    {
    public:
        FCheckProjectileCasts(FAutomationTestBase& InTest, UWorld& InWorld, bool bInClient)
            : Test(InTest), World(&InWorld), Deadline(FPlatformTime::Seconds() + 28.0), bClient(bInClient),
              bTakeScreenshots(!bInClient && FParse::Param(FCommandLine::Get(), TEXT("WarlockStage6Shots")))
        {
        }

        bool Update() override
        {
            if (!World.IsValid() || FPlatformTime::Seconds() >= Deadline)
            {
                Test.AddError(FString::Printf(TEXT("Projectile checks timed out for shot %d at step %d."), Shot, Step));
                return true;
            }
            auto* Controller = World->GetFirstPlayerController();
            auto* Player = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
            auto* State = Player ? Player->GetPlayerState<AWarlockStoryPlayerState>() : nullptr;
            if (!Player || !State)
            {
                return false;
            }
            if (!bClient && !Target.IsValid())
            {
                Target = SpawnShotTarget(*World.Get());
                Cover = SpawnShotCover(*World.Get());
                if (!Test.TestTrue(TEXT("The test target and cover spawned"), Target.IsValid() && Cover.IsValid()))
                {
                    return true;
                }
                Player->SetActorLocation(CastPosition, false, nullptr, ETeleportType::TeleportPhysics);
            }
            else if (bClient && !Target.IsValid())
            {
                Target = FindShotTarget(*World.Get());
            }
            if (!Target.IsValid() || (Step < 2 && FVector::Dist2D(Player->GetActorLocation(), CastPosition) > 30.0))
            {
                return false;
            }

            const FName SpellId(Shot == 2 ? TEXT("BloodLance") : TEXT("VoidBolt"));
            const FName EntityId(Shot == 2 ? TEXT("CrimsonSovereign") : TEXT("UnboundVoid"));
            auto* Casting = Player->GetSpellcasting();
            auto* Resources = Player->GetResources();
            const auto& Spells = Casting->GetAvailableSpells();
            const int32 Index = Spells.IndexOfByPredicate([SpellId](const auto& Spell)
                { return Spell && Spell->CatalogueId == SpellId; });
            if (!Test.TestTrue(TEXT("The projectile definition is offered in Arcane Testing Grounds"), Spells.IsValidIndex(Index)))
            {
                return true;
            }
            const auto* Spell = Spells[Index].Get();
            if (Step == 0)
            {
                if (!bClient)
                {
                    const FName OtherEntity(Shot == 2 ? TEXT("UnboundVoid") : TEXT("WitheredKing"));
                    State->SetPracticeEntity(OtherEntity);
                    Casting->RequestEquipSpell(ShotSlot, Index);
                    Test.TestFalse(TEXT("The projectile is locked to its approved entity"), Casting->CanUseSpell(Spell));
                    Test.TestTrue(TEXT("Choose the approved practice binding"), State->SetPracticeEntity(EntityId));
                    Casting->ResetPracticeCooldowns();
                    Resources->RestoreMana(Resources->GetMaxMana());
                }
                if (!Casting->CanUseSpell(Spell))
                {
                    return false;
                }
                Casting->RequestEquipSpell(ShotSlot, Index);
                ++Step;
            }
            if (Step == 1 && Casting->GetSlotSpell(ShotSlot) == Spell)
            {
                const FVector Aim = Target->GetActorLocation() + FVector(0, 0, 37);
                Controller->SetControlRotation((Aim - Player->GetFirstPersonCamera()->GetComponentLocation()).Rotation());
                ManaBefore = Resources->GetMana();
                HealthBefore = Target->GetHealth();
                Casting->CastSlot(ShotSlot);
                if (!bClient)
                {
                    Test.TestTrue(TEXT("A successful cast spends mana and starts cooldown"), Resources->GetMana() == ManaBefore - Spell->ManaCost
                        && Casting->GetSlotCooldownRemaining(ShotSlot) > 0.0f);
                    Test.TestEqual(TEXT("A travelling projectile does not apply instant damage"), Target->GetHealth(), HealthBefore);
                    Casting->CastSlot(ShotSlot);
                    Test.TestEqual(TEXT("Triggering the slot again during cooldown costs no mana"), Resources->GetMana(), ManaBefore - Spell->ManaCost);
                }
                ++Step;
            }
            if (Step == 2)
            {
                const auto* Projectile = FindProjectile(*Player);
                bSawFlight |= Projectile != nullptr;
                if (Projectile && bTakeScreenshots && Shot != 0 && !bCapturedShot
                    && FVector::Dist2D(Projectile->GetActorLocation(), CastPosition) >= 250.0)
                {
                    // Offset the actual player camera to show the projectile's silhouette during flight.
                    Player->SetActorLocation(CastPosition + FVector(110, 0, 0), false, nullptr, ETeleportType::TeleportPhysics);
                    const FVector Camera = Player->GetFirstPersonCamera()->GetComponentLocation();
                    Controller->SetControlRotation((Projectile->GetActorLocation() - Camera).Rotation());
                    const TCHAR* Filename = Shot == 1 ? TEXT("Stage6VoidBoltFirstPerson.png")
                        : TEXT("Stage6BloodLanceFirstPerson.png");
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Artifacts") / Filename, false, false);
                    bCapturedShot = true;
                }
                if (!bSawFlight || Projectile)
                {
                    return false;
                }
                const bool bBlocked = !bClient && Shot == 0;
                const float ExpectedHealth = bBlocked ? HealthBefore : HealthBefore - Spell->Damage;
                if (bClient && (Resources->GetMana() == ManaBefore || Target->GetHealth() == HealthBefore))
                {
                    return false;
                }
                Test.TestEqual(bBlocked ? TEXT("World collision protects the target behind cover")
                    : TEXT("The projectile applies one hit"), Target->GetHealth(), ExpectedHealth);
                Test.TestEqual(TEXT("One cast enforces one mana spend"), Resources->GetMana(), ManaBefore - Spell->ManaCost);
                if (bTakeScreenshots && !bBlocked)
                {
                    Test.TestTrue(TEXT("A first-person screenshot was requested during unobstructed flight"), bCapturedShot);
                    Player->SetActorLocation(CastPosition, false, nullptr, ETeleportType::TeleportPhysics);
                }
                if (bClient || Shot == 2)
                {
                    if (!bClient)
                    {
                        Target->Destroy();
                    }
                    return true;
                }
                if (Cover.IsValid())
                {
                    Cover->Destroy();
                }
                ++Shot;
                Step = 0;
                bSawFlight = false;
                bCapturedShot = false;
            }
            return false;
        }

    private:
        FAutomationTestBase& Test;
        TWeakObjectPtr<UWorld> World;
        TWeakObjectPtr<AWarlockStoryTargetDummy> Target;
        TWeakObjectPtr<AActor> Cover;
        double Deadline;
        bool bClient;
        bool bTakeScreenshots;
        bool bSawFlight = false;
        bool bCapturedShot = false;
        int32 Shot = 0;
        int32 Step = 0;
        float ManaBefore = 0.0f;
        float HealthBefore = 0.0f;
    };

    class FCheckProjectileHost final : public IAutomationLatentCommand
    {
    public:
        FCheckProjectileHost(FAutomationTestBase& InTest, UWorld& InWorld)
            : Test(InTest), World(&InWorld), Deadline(FPlatformTime::Seconds() + 75.0)
        {
        }

        bool Update() override
        {
            if (!World.IsValid() || FPlatformTime::Seconds() >= Deadline)
            {
                Test.AddError(TEXT("The host did not observe the listen client's projectile hit."));
                return true;
            }
            auto* HostController = World->GetFirstPlayerController();
            auto* Host = HostController ? Cast<AWarlockStoryCharacter>(HostController->GetPawn()) : nullptr;
            for (TActorIterator<AWarlockStoryCharacter> It(World.Get()); It; ++It)
            {
                auto* Remote = *It;
                auto* RemoteController = Cast<APlayerController>(Remote->GetController());
                if (!Host || Remote == Host || Remote->IsLocallyControlled() || !RemoteController)
                {
                    continue;
                }
                if (!Target.IsValid())
                {
                    Target = SpawnShotTarget(*World.Get());
                    if (!Test.TestTrue(TEXT("The host spawned an authoritative test target"), Target.IsValid()))
                    {
                        return true;
                    }
                    Host->SetActorLocation(HostPosition, false, nullptr, ETeleportType::TeleportPhysics);
                    Remote->SetActorLocation(CastPosition, false, nullptr, ETeleportType::TeleportPhysics);
                    RemoteController->ClientSetLocation(CastPosition, FRotator(0.0, 90.0, 0.0));
                }
                const bool bInFlight = FindProjectile(*Remote) != nullptr;
                bSawFlight |= bInFlight;
                if (bSawFlight && !bInFlight && Target->GetHealth() < Target->GetMaxHealth())
                {
                    const auto* Spell = Remote->GetSpellcasting()->GetSlotSpell(ShotSlot);
                    if (Test.TestNotNull(TEXT("The authority sees the client's equipped definition"), Spell))
                    {
                        Test.TestEqual(TEXT("Client-equipped authoritative spell"), Spell->CatalogueId, FName(TEXT("VoidBolt")));
                        Test.TestEqual(TEXT("Authority applied one damage instance"), Target->GetHealth(), Target->GetMaxHealth() - Spell->Damage);
                        Test.TestEqual(TEXT("Authority spent only the casting peer's mana"), Remote->GetResources()->GetMana(),
                            Remote->GetResources()->GetMaxMana() - Spell->ManaCost);
                    }
                    Test.TestEqual(TEXT("Host mana remained full"), Host->GetResources()->GetMana(), Host->GetResources()->GetMaxMana());
                    return true;
                }
            }
            return false;
        }

    private:
        FAutomationTestBase& Test;
        TWeakObjectPtr<UWorld> World;
        TWeakObjectPtr<AWarlockStoryTargetDummy> Target;
        double Deadline;
        bool bSawFlight = false;
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryIntroProjectiles, "WarlockStory.IntroProjectiles.Standalone",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryIntroProjectiles::RunTest(const FString& Parameters)
{
    if (UWorld* World = FindArena(NM_Standalone); TestNotNull(TEXT("Standalone Arcane Testing Grounds"), World))
    {
        ADD_LATENT_AUTOMATION_COMMAND(FCheckProjectileCasts(*this, *World, false));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryIntroProjectilesHost, "WarlockStory.IntroProjectiles.Host",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryIntroProjectilesHost::RunTest(const FString& Parameters)
{
    if (UWorld* World = FindArena(NM_ListenServer); TestNotNull(TEXT("Listen-server Arcane Testing Grounds"), World))
    {
        ADD_LATENT_AUTOMATION_COMMAND(FCheckProjectileHost(*this, *World));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryIntroProjectilesClient, "WarlockStory.IntroProjectiles.Client",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryIntroProjectilesClient::RunTest(const FString& Parameters)
{
    if (UWorld* World = FindArena(NM_Client); TestNotNull(TEXT("Listen client in Arcane Testing Grounds"), World))
    {
        ADD_LATENT_AUTOMATION_COMMAND(FCheckProjectileCasts(*this, *World, true));
    }
    return true;
}

#endif
