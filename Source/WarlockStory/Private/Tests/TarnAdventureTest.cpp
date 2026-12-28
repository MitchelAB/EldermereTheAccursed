#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimationAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "TarnBeastMotion.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HighlandMagicComponent.h"
#include "HighlandServant.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStoryTestEnemy.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTarnAdventureTest, "WarlockStory.Terrain.TarnAdventure",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTarnAdventureTest::RunTest(const FString&)
{
    for (const auto& Context : GEngine->GetWorldContexts())
    {
        auto* World = Context.World();
        if (!World || Context.WorldType != EWorldType::Game || World->GetNetMode() != NM_Standalone
            || World->GetMapName() != TEXT("L_TarnTrail_WP")) continue;
        auto* PC = World->GetFirstPlayerController();
        auto* Pawn = PC ? Cast<AWarlockStoryCharacter>(PC->GetPawn()) : nullptr;
        auto* View = Pawn ? Pawn->FindComponentByClass<UHighlandMagicComponent>() : nullptr;
        if (!TestNotNull(TEXT("Outdoor magic component"), View)) return false;
        const bool bCapture = !FParse::Param(FCommandLine::Get(), TEXT("HighlandNoCapture"));
        const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Artifacts"));
        const auto Road = [](double X)
        {
            return 10.*FMath::Sin(.052*(X+112.)) - 4.*FMath::Sin(.114*(X+112.));
        };
        const FVector Book(23000., -1260., 445.);
        const double Begin = FPlatformTime::Seconds();
        const float InitialHealth = Pawn->GetResources()->GetHealth();
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this, Stage = 0, Frame = 0,
            Next = 0., Report = 0., EvadeAt = 0., SawRun = false, ExitPoint = 0, Target = TWeakObjectPtr<AWarlockStoryTestEnemy>(), LastFoe = FVector::ZeroVector]() mutable
        {
            if (!IsValid(PC) || !IsValid(Pawn) || !IsValid(View) || PC->GetPawn() != Pawn)
            {
                AddError(TEXT("Lost the outdoor player during the encounter."));
                return true;
            }
            const double Seconds = FPlatformTime::Seconds() - Begin;
            if (Seconds < 1.5) return false;
            const double Now = World->GetTimeSeconds();
            const FVector Pos = Pawn->GetActorLocation();
            const double X = Pos.X / 100.;
            const float Health = Pawn->GetResources()->GetHealth();
            if (Seconds>Report)
            {
                if (auto* Rig=Pawn->FindComponentByClass<UHighlandWalkerBody>())
                    UE_LOG(LogTemp,Display,TEXT("Servant %s opponent %s"),*Rig->Ground.ToString(),
                        Target.IsValid() ? *Target->GetActorLocation().ToString() : TEXT("none"));
                Report=Seconds+4.;
                UE_LOG(LogTemp,Display,TEXT("Trail stage %d %s hp %.0f target %.0f strikes %d"),Stage,*Pos.ToString(),
                    Health,Target.IsValid() ? Target->GetHealth() : -1.f,View->GetStrikes());
            }
            if (Seconds > 85. || Health <= 0.f || Pos.Z < -1000.)
            {
                AddError(FString::Printf(TEXT("Tarn stage %d stopped at %s, HP %.1f, mana %.1f, target %.1f, strikes %d."),
                    Stage, *Pos.ToCompactString(), Health, Pawn->GetResources()->GetMana(),
                    Target.IsValid() ? Target->GetHealth() : -1.f, int32(View->GetStrikes())));
                return true;
            }
            const TCHAR* Images[] = { TEXT("TarnForest.png"), TEXT("TarnMinionCombat.png"),
                TEXT("TarnRuin.png"), TEXT("TarnEnd.png") };
            const auto Shot = [&](int32 Index)
            {
                if (Frame != Index) return;
                if (bCapture) FScreenshotRequest::RequestScreenshot(Folder / Images[Index], false, false);
                ++Frame;
            };
            const auto Aim = [&](FVector Point)
            {
                FVector Eye;
                FRotator Rotation;
                PC->GetPlayerViewPoint(Eye, Rotation);
                PC->SetControlRotation((Point-Eye).Rotation());
            };
            const auto Walk = [&]()
            {
                // Keep a shoulder clear of the previous foe's fallen capsule.
                const double Gap = FMath::Abs(Pos.X-LastFoe.X);
                const double Side = LastFoe.Y > Road(LastFoe.X/100.)*100. ? -1. : 1.;
                const FVector Step(170., Road(X+1.7)*100.-Pos.Y + Side*135.*(1.-FMath::SmoothStep(80.,350.,Gap)), 0.);
                Pawn->AddMovementInput(Step.GetSafeNormal());
                PC->SetControlRotation(FRotator(-3., Step.Rotation().Yaw*.6, 0.));
            };
            if (Stage == 0)
            {
                TestTrue(TEXT("Arrival on the forest track"), FMath::Abs(X-147.) < 1.5);
                TestFalse(TEXT("Bone Spear starts locked"), View->Learned());
                TestEqual(TEXT("Starts with Void"), View->GetIndex(), 0);
                Stage = 1;
            }
            if (Stage == 1 && X >= 155.) Shot(0);
            if (Stage == 4)
            {
                if (FVector::Dist(Pos, Book) > 205.)
                {
                    Walk();
                    if (X >= 220.) Aim(Book + FVector(0,0,90));
                    if (X >= 216.) Shot(2);
                    return false;
                }
                Aim(Book);
                Stage = 5;
                Next = Now + .22;
                return false;
            }
            if (Stage == 5)
            {
                Aim(Book);
                if (Now < Next) return false;
                if (!TestTrue(TEXT("In reading range"), FVector::Dist(Pos, Book) < 250.)) return true;
                TInlineComponentArray<UAudioComponent*> Layers(Pawn);
                TSet<FName> Loops;
                for (auto* Layer : Layers)
                    if (const auto* Wave = Cast<USoundWave>(Layer->GetSound()); Wave && Wave->bLooping)
                        Loops.Add(Wave->GetFName());
                TestTrue(TEXT("Both ambient loops attached"), Loops.Contains(TEXT("A_TarnWind")) && Loops.Contains(TEXT("A_TarnWater")));
                int32 Trees = 0, Blocked = 0, Clear = 0;
                for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
                {
                    auto* Mesh = It->GetStaticMeshComponent();
                    if (!Mesh->GetStaticMesh() || Mesh->GetStaticMesh()->GetFName() != TEXT("SM_TarnFir")) continue;
                    ++Trees;
                    const auto Transform = Mesh->GetComponentTransform();
                    auto Sweep = [&](double Y)
                    {
                        FHitResult Hit;
                        return Mesh->SweepComponent(Hit,Transform.TransformPosition(FVector(-180,Y,200)),
                            Transform.TransformPosition(FVector(180,Y,200)),FQuat::Identity,FCollisionShape::MakeCapsule(42.f,96.f));
                    };
                    if (Mesh->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block && Sweep(0)) ++Blocked;
                    if (!Sweep(125)) ++Clear;
                }
                AddInfo(FString::Printf(TEXT("Fir sweeps loaded=%d blocked=%d clear=%d"), Trees,Blocked,Clear));
                TestTrue(TEXT("Trunks block player capsules with room under branches"), Trees>0 && Blocked==Trees && Clear==Trees);
                View->ReadBook();
                if (!TestTrue(TEXT("The book unlocks Bone Spear"), View->Learned())) return true;
                Stage = 6;
                Next = Now;
            }
            // The east window has a solid sill. Retrace the west doorway and pass the north wall.
            if (Stage == 6)
            {
                const FVector Exit[] = { FVector(21950,-1260,0), FVector(21950,-570,0),
                    FVector(23550,-570,0), FVector(23800,-720,0) };
                while (ExitPoint < 4 && FVector::Dist2D(Pos, Exit[ExitPoint]) < 70.) ++ExitPoint;
                if (ExitPoint < 4)
                {
                    const FVector Step = (Exit[ExitPoint] - Pos).GetSafeNormal2D();
                    PC->SetControlRotation(Step.Rotation());
                    Pawn->AddMovementInput(Step);
                    Next = Now + .24;
                    return false;
                }
            }
            if (Stage == 7 && bCapture && Now>=Next && !FScreenshotRequest::IsScreenshotRequested())
            {
                PC->SetControlRotation(FRotator(-40.,0.,0.));
                Stage=8;
                Next=Now+.3;
                return false;
            }
            if (Stage==8 || Stage==9)
            {
                if (Now<Next) return false;
                if (Stage==8)
                {
                    View->Step(4);
                    View->Fire();
                    Stage=9;
                    Next=Now+1.7;
                    return false;
                }
                auto* Rig=Pawn->FindComponentByClass<UHighlandWalkerBody>();
                if (!TestNotNull(TEXT("Articulated summon"),Rig)) return true;
                TestTrue(TEXT("Exposed bones rig"),Rig->GetStaticMesh()->GetPathName().Contains(TEXT("/Ossuary/")));
                Aim(Rig->Ground+FVector(0,0,133));
                Next=Now+.4;
                Stage=10;
                return false;
            }
            if (Stage==10)
            {
                if (Now<Next) return false;
                FScreenshotRequest::RequestScreenshot(Folder / TEXT("TarnSkeleton.png"),false,false);
                Next=Now+.35;
                Stage=11;
                return false;
            }
            if (Stage == 11 || Stage==7)
            {
                if (Now < Next || (bCapture && FScreenshotRequest::IsScreenshotRequested())) return false;
                TestTrue(TEXT("Completed the outdoor encounter"), View->Complete());
                TestEqual(TEXT("Visited all capture points"), Frame, 4);
                if (bCapture)
                    for (const TCHAR* Name : Images) TestTrue(Name, FPaths::FileExists(Folder / Name));
                AddInfo(FString::Printf(TEXT("Tarn adventure completed in %.2f s."), Seconds));
                return true;
            }

            const double SpawnX = Stage <= 2 ? 180. : Stage == 3 ? 209. : 246.;
            if (!Target.IsValid())
            {
                for (auto* Foe : TActorRange<AWarlockStoryTestEnemy>(World))
                {
                    if (Foe->ActorHasTag(TEXT("TarnHostile")) && Foe->GetHealth() > 0.f
                        && FMath::Abs(Foe->GetActorLocation().X/100.-SpawnX) < 12.)
                    {
                        Target = Foe;
                        break;
                    }
                }
            }
            if (Stage == 6 && View->Complete())
            {
                Shot(3);
                Next = Now + .3;
                Stage = 7;
                return false;
            }
            if (!Target.IsValid())
            {
                if (X < SpawnX-2.) Walk();
                return false;
            }
            const FVector Foe = Target->GetActorLocation();
            const double Range = FVector::Dist2D(Pos, Foe);
            const auto Playing=[&](const TCHAR* Clip)
            {
                auto* Instance=Target->GetMesh()->GetSingleNodeInstance();
                return Instance && Instance->GetCurrentAsset() && Instance->GetCurrentAsset()->GetName().EndsWith(Clip);
            };
            if (Stage == 1)
            {
                if (Range<620. && Range>300. && !SawRun && Playing(TEXT("_Run")))
                {
                    SawRun=true;
                    if (bCapture) FScreenshotRequest::RequestScreenshot(Folder / TEXT("TarnHunt.png"),false,false);
                }
                if (EvadeAt==0. && Playing(TEXT("_Attack")))
                {
                    EvadeAt=Now;
                    TestEqual(TEXT("No immediate damage at windup"),Health,InitialHealth);
                }
                if (EvadeAt>0. && Now-EvadeAt<.6)
                {
                    Aim(Foe);
                    Pawn->AddMovementInput((Pos-Foe).GetSafeNormal2D());
                    return false;
                }
                if (EvadeAt>0.)
                {
                    TestEqual(TEXT("A miss gives no damage warning"),View->DamageFlash(),0.f);
                    TestEqual(TEXT("Leaving reach avoids the committed strike"),Health,InitialHealth);
                    EvadeAt=-1.;
                    if (bCapture) FScreenshotRequest::RequestScreenshot(Folder / TEXT("TarnSwing.png"),false,false);
                }
                if (Health >= InitialHealth)
                {
                    if (Range > 240.) Walk();
                    if (Range < 650.) Aim(Foe);
                    return false;
                }
                TestEqual(TEXT("First challenger uses scarred rig"),GetNameSafe(Target->GetMesh()->GetSkeletalMeshAsset()),FString(TEXT("SK_TarnScarred")));
                TestTrue(TEXT("Beast rig is present"),Target->FindComponentByClass<UTarnBeastMotion>()!=nullptr);
                TestTrue(TEXT("Observed run and evaded one attack"),SawRun && EvadeAt<0.);
                TestTrue(TEXT("An actual hit raises the directional warning"),View->DamageFlash()>0.f);
                if (bCapture) FScreenshotRequest::RequestScreenshot(Folder / TEXT("TarnWound.png"),false,false);
                TestTrue(TEXT("The first foe damaged the player"), Health < InitialHealth);
                View->Step(4);
                // Place the servant beside the enemy rather than directly behind its capsule.
                PC->SetControlRotation(FRotator(-12., (Foe-Pos).Rotation().Yaw+55., 0.));
                View->Fire();
                if (!TestTrue(TEXT("Raise the Dead summoned a servant"), View->HasServant())) return true;
                Stage = 2;
                Next = Now + .95;
                return false;
            }
            if (Stage == 2)
            {
                Aim(Foe);
                if (Range < 330. && Now<Next-.5) Pawn->AddMovementInput((Pos-Foe).GetSafeNormal2D());
                if (View->GetStrikes() > 0 && Now >= Next) Shot(1);
                if (Target->GetHealth() > 0.f) return false;
                TestTrue(TEXT("Confirmed lethal hit"),View->HitFlash()>0.f && View->KillingBlow());
                TestTrue(TEXT("Defeat started collapse"),Playing(TEXT("_Death")));
                TestTrue(TEXT("Servant struck and defeated the first hostile"), View->GetStrikes() > 0);
                Shot(1);
                View->Dismiss();
                View->Step(-4);
                TestEqual(TEXT("Switched back to Void"), View->GetIndex(), 0);
                LastFoe = Foe;
                Target.Reset();
                Stage = 3;
                Next = Now + .3;
                return false;
            }
            if (Stage == 3 && Target->GetHealth() <= 0.f)
            {
                TestTrue(TEXT("Void defeated the second hostile"), !View->HasServant());
                LastFoe = Foe;
                Target.Reset();
                Stage = 4;
                return false;
            }
            if (Range > (Stage == 3 ? 825. : 930.))
            {
                Walk();
                Next = Now + .2;
                return false;
            }
            Aim(Foe);
            if (Now >= Next)
            {
                if (Stage == 3) View->Fire();
                else View->Spear();
                Next = Now + (Stage == 3 ? 1. : 1.25);
            }
            return false;
        }));
        return true;
    }
    AddError(TEXT("Launch L_TarnTrail_WP in standalone with -HighlandMagic -TarnAdventure."));
    return false;
}
#endif
