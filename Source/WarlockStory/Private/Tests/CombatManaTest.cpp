#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryTestEnemy.h"

namespace
{
    constexpr float Spent = 30.0f;
    constexpr auto NetworkSlot = EWarlockStorySpellSlot::LeftHand;

    class FCombatManaCheck final : public IAutomationLatentCommand
    {
    public:
        FCombatManaCheck(FAutomationTestBase& InTest, UWorld& InWorld)
            : Test(InTest), World(&InWorld), Timeout(FPlatformTime::Seconds() + 35.0)
        {
        }

        bool Update() override
        {
            if (!World.IsValid() || FPlatformTime::Seconds() >= Timeout)
            {
                Test.AddError(FString::Printf(TEXT("Combat mana timed out at step %d."), Step));
                return true;
            }

            const auto* Controller = World->GetFirstPlayerController();
            auto* Local = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
            if (!Local)
            {
                return false;
            }
            switch (World->GetNetMode())
            {
            case NM_Client:
                return CheckClient(*Local);
            case NM_ListenServer:
                for (TActorIterator<AWarlockStoryCharacter> It(World.Get()); It; ++It)
                {
                    if (*It != Local && It->IsPlayerControlled())
                    {
                        return CheckAuthority(**It, Local);
                    }
                }
                return false;
            default:
                return CheckAuthority(*Local, nullptr);
            }
        }

    private:
        bool CheckClient(AWarlockStoryCharacter& Caster)
        {
            auto* Resources = Caster.GetResources();
            auto* Spells = Caster.GetSpellcasting();
            const auto* Spell = Spells->GetSlotSpell(NetworkSlot);
            if (!Spell)
            {
                return false;
            }
            const float AfterCost = Resources->GetMaxMana() - Spell->ManaCost;
            if (Step == 0 && Resources->GetMana() == Resources->GetMaxMana())
            {
                Caster.GetController()->SetControlRotation(FRotator(80, 0, 0));
                Spells->CastSlot(NetworkSlot);
                ++Step;
            }
            if (Step == 1 && FMath::IsNearlyEqual(Resources->GetMana(), AfterCost))
            {
                Test.TestFalse(TEXT("A client cannot spend mana locally"), Resources->TrySpendMana(10.0f));
                Resources->RestoreMana(10.0f);
                Resources->NotifyCombatActivity();
                Test.TestEqual(TEXT("Client-side resource calls leave replicated mana unchanged"), Resources->GetMana(), AfterCost);
                ++Step;
            }
            return Step == 2 && Resources->GetMana() > AfterCost + 2.0f;
        }

        bool CheckAuthority(AWarlockStoryCharacter& Caster, AWarlockStoryCharacter* Host)
        {
            auto* Resources = Caster.GetResources();
            const auto* Spell = Caster.GetSpellcasting()->GetSlotSpell(NetworkSlot);
            if (Host && !Spell)
            {
                return false;
            }
            const float AfterCost = Resources->GetMaxMana() - (Host ? Spell->ManaCost : Spent);
            const double Now = World->GetTimeSeconds();
            if (Step == 0)
            {
                if (!Host)
                {
                    Resources->RestoreMana(Resources->GetMaxMana());
                    Test.TestTrue(TEXT("Authority can spend mana"), Resources->TrySpendMana(Spent));
                }
                else if (!FMath::IsNearlyEqual(Resources->GetMana(), AfterCost))
                {
                    return false;
                }
                HitAt = Now + 0.8;
                ++Step;
            }
            if (Step == 1 && Now >= HitAt)
            {
                Test.TestEqual(TEXT("Mana remains spent before entering combat"), Resources->GetMana(), AfterCost);
                auto* Enemy = World->SpawnActor<AWarlockStoryTestEnemy>(
                    Caster.GetActorLocation() + FVector(0, 0, 1200), FRotator::ZeroRotator);
                if (!Test.TestNotNull(TEXT("Live enemy spawned"), Enemy))
                {
                    return true;
                }
                Test.TestTrue(TEXT("Authoritative damage enters combat"),
                    UGameplayStatics::ApplyDamage(Enemy, 8.0f, Caster.GetController(), &Caster, nullptr) > 0.0f);
                Enemy->Destroy();
                HitAt = Now;
                ++Step;
            }
            if (Step == 2 && Now >= HitAt + 0.3)
            {
                Test.TestEqual(TEXT("Mana recovery respects the post-spend delay"), Resources->GetMana(), AfterCost);
                ++Step;
            }
            if (Step == 3 && Resources->GetMana() > AfterCost + 2.0f)
            {
                Test.TestTrue(TEXT("Mana returns during combat"), Now < HitAt + 8.0);
                if (Host)
                {
                    Test.TestEqual(TEXT("Remote combat leaves host mana alone"), Host->GetResources()->GetMana(),
                        Host->GetResources()->GetMaxMana());
                    return true;
                }
                Test.TestTrue(TEXT("Authority can spend fresh mana"), Resources->TrySpendMana(45.0f));
                ++Step;
            }
            if (Step == 4 && Now >= HitAt + 8.5)
            {
                AfterCombat = Resources->GetMana();
                Test.TestTrue(TEXT("Regen leaves room under the mana cap for the expiry check"),
                    AfterCombat < Resources->GetMaxMana());
                ++Step;
            }
            if (Step == 5 && Now >= HitAt + 9.5)
            {
                Test.TestEqual(TEXT("Mana stops regenerating after combat"), Resources->GetMana(), AfterCombat);
                return true;
            }
            return false;
        }

        FAutomationTestBase& Test;
        TWeakObjectPtr<UWorld> World;
        double Timeout;
        double HitAt = 0.0;
        float AfterCombat = 0.0f;
        int32 Step = 0;
    };

    bool QueueCombatMana(FAutomationTestBase& Test, ENetMode Mode)
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (World && World->WorldType == EWorldType::Game && World->GetNetMode() == Mode
                && World->GetMapName() == TEXT("L_ArcaneTestingGrounds"))
            {
                ADD_LATENT_AUTOMATION_COMMAND(FCombatManaCheck(Test, *World));
                return true;
            }
        }
        Test.AddError(TEXT("Launch the Arcane Testing Grounds in the expected network mode."));
        return false;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryCombatManaStandalone, "WarlockStory.CombatMana.Standalone",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryCombatManaStandalone::RunTest(const FString& Parameters) { return QueueCombatMana(*this, NM_Standalone); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryCombatManaHost, "WarlockStory.CombatMana.Host",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryCombatManaHost::RunTest(const FString& Parameters) { return QueueCombatMana(*this, NM_ListenServer); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryCombatManaClient, "WarlockStory.CombatMana.Client",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryCombatManaClient::RunTest(const FString& Parameters) { return QueueCombatMana(*this, NM_Client); }

#endif
