#include "WarlockStoryHUD.h"
#include "HighlandMagicComponent.h"
#include "TarnHands.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryPlayerController.h"

#include "Engine/Canvas.h"
#include "Components/InputComponent.h"
#include "GameFramework/PlayerController.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryInputBindings.h"
#include "WarlockStoryInteractable.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"

#define LOCTEXT_NAMESPACE "WarlockStoryHUD"

namespace
{
    constexpr int32 SlotCount = static_cast<int32>(EWarlockStorySpellSlot::Count);
}

void AWarlockStoryHUD::OpenSpellLoadout()
{
    APlayerController* Player = GetOwningPlayerController();
    const auto* Character = Cast<AWarlockStoryCharacter>(GetOwningPawn());
    if (!Player || !Character || IsSpellLoadoutOpen() || Character->GetSpellcasting()->GetAvailableSpells().IsEmpty())
    {
        return;
    }

    Character->GetSpellcasting()->CancelChargedCast();
    SelectedSlot = 0;
    SelectEquippedSpell(*Character->GetSpellcasting());
    LoadoutInput = NewObject<UInputComponent>(this);
    LoadoutInput->bBlockInput = true;
    LoadoutInput->Priority = 100;
    for (const FKey& Key : { EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right, EKeys::Enter, EKeys::Escape, EKeys::Tab })
    {
        LoadoutInput->BindKey(Key, IE_Pressed, this, &AWarlockStoryHUD::HandleLoadoutKey);
    }
    const FKey Bound=UWarlockStoryInputBindings::GetBoundKey(Player,UWarlockStoryInputBindings::SpellLoadoutMapping);
    if (Bound.IsValid() && Bound!=EKeys::Tab && Bound!=EKeys::Escape && Bound!=EKeys::Enter
        && Bound!=EKeys::Left && Bound!=EKeys::Right && Bound!=EKeys::Down && Bound!=EKeys::Up)
        LoadoutInput->BindKey(Bound,IE_Pressed,this,&AWarlockStoryHUD::CloseSpellLoadout);
    Player->PushInputComponent(LoadoutInput);
}

void AWarlockStoryHUD::CloseSpellLoadout()
{
    if (LoadoutInput)
    {
        if (APlayerController* Player = GetOwningPlayerController())
        {
            Player->PopInputComponent(LoadoutInput);
            Player->FlushPressedKeys();
        }
        LoadoutInput = nullptr;
    }
}

void AWarlockStoryHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    CloseSpellLoadout();
    Super::EndPlay(EndPlayReason);
}

void AWarlockStoryHUD::SelectEquippedSpell(const UWarlockStorySpellcastingComponent& Spells)
{
    const auto* Equipped = Spells.GetSlotSpell(static_cast<EWarlockStorySpellSlot>(SelectedSlot));
    SelectedSpell = FMath::Max(0, Spells.GetAvailableSpells().IndexOfByKey(Equipped));
    LoadoutStatus = FText::GetEmpty();
}

void AWarlockStoryHUD::HandleLoadoutKey(FKey Key)
{
    auto* Character = Cast<AWarlockStoryCharacter>(GetOwningPawn());
    if (!Character || Key == EKeys::Escape || Key == EKeys::Tab)
    {
        CloseSpellLoadout();
        return;
    }

    UWarlockStorySpellcastingComponent& Spells = *Character->GetSpellcasting();
    const auto& Available = Spells.GetAvailableSpells();
    LoadoutStatus = FText::GetEmpty();
    const bool bPassage=GetWorld()->GetMapName()==TEXT("L_FirstPassage");
    if (bPassage && (Key==EKeys::Up || Key==EKeys::Down))
        Key=Key==EKeys::Up ? EKeys::Left : EKeys::Right;
    if (Key == EKeys::Up || Key == EKeys::Down)
    {
        if (AWarlockStoryCampaignGameMode::IsCampaignStaging(this))
        {
            return;
        }
        SelectedSlot = (SelectedSlot + SlotCount + (Key == EKeys::Up ? -1 : 1)) % SlotCount;
        SelectEquippedSpell(Spells);
    }
    else if ((Key == EKeys::Left || Key == EKeys::Right) && !Available.IsEmpty())
    {
        const int32 Direction = Key == EKeys::Left ? -1 : 1;
        const bool bPractice = AWarlockStoryPlayerController::IsArcanePracticeWorld(this);
        for (int32 Step = 0; Step < Available.Num(); ++Step)
        {
            SelectedSpell = (SelectedSpell + Available.Num() + Direction) % Available.Num();
            if ((!bPractice && !bPassage) || Spells.CanUseSpell(Available[SelectedSpell]))
            {
                break;
            }
        }
    }
    else if (Key == EKeys::Enter && Available.IsValidIndex(SelectedSpell))
    {
        if (!Spells.CanUseSpell(Available[SelectedSpell]))
        {
            LoadoutStatus = LOCTEXT("SpellLocked", "This spell requires a different entity or affinity.");
            return;
        }
        for (int32 Index = 0; Index < SlotCount; ++Index)
        {
            const auto Slot = static_cast<EWarlockStorySpellSlot>(Index);
            if ((Index == SelectedSlot || Spells.GetSlotSpell(Slot) == Available[SelectedSpell])
                && Spells.GetSlotCooldownRemaining(Slot) > 0.0f)
            {
                LoadoutStatus = bPassage ? LOCTEXT("WaitForPrimary", "Your current spell is still cooling down.")
                    : LOCTEXT("WaitForCooldown", "Wait for both slots to finish cooling.");
                return;
            }
        }
        Spells.RequestEquipSpell(static_cast<EWarlockStorySpellSlot>(SelectedSlot), SelectedSpell);
        if (bPassage && Spells.GetPrimarySpell()==Available[SelectedSpell].Get()) CloseSpellLoadout();
    }
}

void AWarlockStoryHUD::DrawSpellLoadout(const UWarlockStorySpellcastingComponent& Spells)
{
    const float Width = FMath::Min(540.0f, Canvas->ClipX - 32.0f);
    const float Left = (Canvas->ClipX - Width) * 0.5f;
    constexpr float Height = 296.0f;
    const float Top = (Canvas->ClipY - Height) * 0.5f;
    const FLinearColor Accent(0.86f, 0.71f, 0.47f);
    DrawRect(FLinearColor(0.025f, 0.025f, 0.035f, 0.97f), Left, Top, Width, Height);
    DrawRect(Accent, Left, Top, Width, 2.0f);
    DrawText(LOCTEXT("LoadoutTitle", "Spell loadout").ToString(), Accent, Left + 18.0f, Top + 14.0f, nullptr, 1.2f);
    const auto* Player = GetOwningPlayerController();
    const auto* State = Player ? Player->GetPlayerState<AWarlockStoryPlayerState>() : nullptr;
    if (const auto* Entity = State ? State->GetActiveEntity() : nullptr)
    {
        DrawText(Entity->DisplayName.ToString(), FLinearColor(0.73f, 0.69f, 0.80f),
            Left + Width * 0.56f, Top + 17.0f);
    }

    const bool bIntro = AWarlockStoryCampaignGameMode::IsCampaignStaging(this);
    const FText Labels[] = { LOCTEXT("LoadoutLeft", "Left hand"), LOCTEXT("LoadoutRight", "Right hand"),
        LOCTEXT("LoadoutAbilityOne", "Ability 1"), LOCTEXT("LoadoutAbilityTwo", "Ability 2") };
    for (int32 Index = 0; Index < (bIntro ? 1 : SlotCount); ++Index)
    {
        const auto Slot = static_cast<EWarlockStorySpellSlot>(Index);
        const auto* Spell = Spells.GetSlotSpell(Slot);
        const float Y = Top + 45.0f + Index * 25.0f;
        if (Index == SelectedSlot)
        {
            DrawRect(FLinearColor(0.17f, 0.13f, 0.09f), Left + 13.0f, Y - 3.0f, Width - 26.0f, 22.0f);
        }
        DrawText(bIntro ? TEXT("Both hands") : Labels[Index].ToString(), Index == SelectedSlot ? Accent : FLinearColor::White, Left + 22.0f, Y);
        DrawText(Spell ? Spell->DisplayName.ToString() : LOCTEXT("EmptySlot", "Empty").ToString(),
            FLinearColor::White, Left + Width * 0.43f, Y);
    }

    const auto& Available = Spells.GetAvailableSpells();
    if (Available.IsValidIndex(SelectedSpell))
    {
        const auto* Spell = Available[SelectedSpell].Get();
        DrawText(FText::Format(LOCTEXT("LoadoutChoice", "<  {0}  >"), Spell->DisplayName).ToString(),
            Accent, Left + 22.0f, Top + 151.0f);
        const auto* SchoolEnum = StaticEnum<EWarlockStoryMagicSchool>();
        DrawText(FText::Format(LOCTEXT("LoadoutSpellStats", "{0}   {1}   {2} mana   {3} s cooldown"),
            SchoolEnum->GetDisplayNameTextByValue(static_cast<int64>(Spell->School)),
            Spell->UltimateId.IsNone() ? LOCTEXT("SpellTier", "Spell") : LOCTEXT("UltimateTier", "Ultimate"),
            FText::AsNumber(Spell->ManaCost), FText::AsNumber(Spell->CooldownSeconds)).ToString(),
            FLinearColor::White, Left + 22.0f, Top + 171.0f);
        if (!Spell->Description.IsEmpty())
        {
            DrawText(Spell->Description.ToString(), FLinearColor(0.79f, 0.77f, 0.80f),
                Left + 22.0f, Top + 200.0f, nullptr, 0.92f);
        }
    }
    DrawText(LoadoutStatus.ToString(), Accent, Left + 22.0f, Top + 229.0f);
    DrawText(bIntro ? TEXT("Left/Right  Choose spell     Enter  Equip     Esc  Close") : LOCTEXT("LoadoutControls", "Up/Down: slot   Left/Right: spell   Enter: equip   Esc: close").ToString(),
        FLinearColor(0.75f, 0.75f, 0.79f), Left + 22.0f, Top + 264.0f);
}

void AWarlockStoryHUD::DrawHUD()
{
    Super::DrawHUD();

    const AWarlockStoryCharacter* Character = Cast<AWarlockStoryCharacter>(GetOwningPawn());
    if (!Canvas || !Character)
    {
        if (!Character)
        {
            CloseSpellLoadout();
        }
        return;
    }

    if (const auto* PC = Cast<AWarlockStoryCampaignController>(GetOwningPlayerController()); PC && PC->IsAwakening())
    {
        const FString Prompt = PC->AwakeningPrompt();
        if (Prompt.IsEmpty()) return;
        float W, H;
        const float Scale = FMath::Clamp(Canvas->ClipX/1120.f,.85f,1.8f);
        GetTextSize(Prompt, W, H, nullptr, Scale);
        const float X = (Canvas->ClipX-W)*.5f, Y = Canvas->ClipY*.80f;
        DrawRect(FLinearColor(.012f,.008f,.006f,.8f),X-25,Y-10,W+50,H+20);
        DrawRect(FLinearColor(.6f,.38f,.14f),X-25,Y-11,W+50,1);
        DrawText(Prompt,FLinearColor(1,.84f,.61f),X,Y,nullptr,Scale);
        return;
    }
    if (const auto* View=Character->FindComponentByClass<UHighlandMagicComponent>())
    {
        const float X=Canvas->ClipX*.5f,Y=Canvas->ClipY*.5f;
        const FLinearColor Gold(.95f,.75f,.45f);
        DrawRect(Gold,X-1.5f,Y-1.5f,3,3);
        const float S=FMath::Clamp(Canvas->ClipX/1440.f,.85f,1.4f);
        if (View->Adventure())
        {
            // Show the world direction of an actual hit, even when the player turns.
            if (const float Hurt=View->DamageFlash(); Hurt>0.f)
            {
                const double Bearing=(View->DamageSource()-Character->GetActorLocation()).Rotation().Yaw;
                const double Angle=FMath::DegreesToRadians(Bearing-Character->GetViewRotation().Yaw);
                for (int32 K=-12; K<=12; ++K)
                {
                    const double A=Angle+K*.032;
                    const float Fade=1.f-FMath::Abs(K)/13.f;
                    const float Radius=102.f*S;
                    DrawLine(X+Radius*FMath::Sin(A),Y-Radius*FMath::Cos(A),
                        X+Radius*FMath::Sin(A+.034),Y-Radius*FMath::Cos(A+.034),
                        FLinearColor(.85f,.086f,.025f,Hurt*Fade),S*(1.f+4.f*Fade));
                }
            }
            if (const float Impact=View->HitFlash(); Impact>0.f)
            {
                auto Tint=View->KillingBlow() ? Gold : FLinearColor::White;
                Tint.A=Impact;
                for (float DX:{-1.f,1.f})
                    for (float DY:{-1.f,1.f})
                        DrawLine(X+DX*S*6,Y+DY*S*6,X+DX*S*13,Y+DY*S*13,Tint,S*1.7f);
            }
            const FString Hint=View->Notice();
            if (!Hint.IsEmpty())
            {
                float Width=0.f,Height=0.f;
                GetTextSize(Hint,Width,Height,nullptr,S);
                DrawRect(FLinearColor(.012f,.009f,.008f,.83f),X-Width*.5f-12*S,Y+47*S,Width+24*S,Height+12*S);
                DrawText(Hint,Gold,X-Width*.5f,Y+53*S,nullptr,S);
            }
            const float B=Canvas->ClipY-138*S;
            if (const auto* Rig=Character->FindComponentByClass<UTarnHandRig>())
                DrawText(Rig->PreviewLabel(),Gold,22+14*S,B-23*S,nullptr,S);
            const auto* Vitals=Character->GetResources();
            DrawRect(FLinearColor(.008f,.006f,.012f,.8f),22,B,474*S,118*S);
            DrawRect(Gold,22,B,2,118*S);
            DrawText(FString::Printf(TEXT("%s     /     %d HP     %d mana"),*View->Label(),
                FMath::CeilToInt(Vitals->GetHealth()),FMath::FloorToInt(Vitals->GetMana())),
                Gold,22+14*S,B+8*S,nullptr,1.17f*S);
            DrawText(View->Objective(),FLinearColor::White,22+14*S,B+39*S,nullptr,S);
            DrawText(TEXT("Wheel   Switch      LMB   Cast      Q   Raise dead      G   Dismiss"),
                Gold,22+14*S,B+66*S,nullptr,S);
            DrawText(View->Learned() ? TEXT("1   Pulse    2   Repulsion    3   Bone Spear    R   Restart") :
                TEXT("1   Pulse    2   Repulsion    RMB   Inspect    R   Restart"),Gold,22+14*S,B+90*S,nullptr,S);
            return;
        }
        const float Top=Canvas->ClipY-114*S;
        DrawRect(FLinearColor(.008f,.006f,.012f,.78f),22,Top,442*S,92*S);
        DrawRect(Gold,22,Top,2,92*S);
        DrawText(TEXT("T   Reset targets     1   Void Pulse     2   Force Repulsion"),
            Gold,22+14*S,Top+63*S,nullptr,S);
        DrawText(FString::Printf(TEXT("%s    /    %s study"),*View->Label(),
            View->GetIndex()<6 ? TEXT("Accursed") : TEXT("Conventional")),Gold,22+14*S,Top+8*S,nullptr,1.23f*S);
        DrawText(View->HasServant() ? TEXT("Wheel   Change     LMB   Cast     RMB   Inspect     G   Dismiss") :
            TEXT("Wheel or arrows   Change     LMB   Cast     Hold RMB   Inspect"),
            FLinearColor::White,22+14*S,Top+39*S,nullptr,S);
        return;
    }
    if (GetWorld()->GetMapName()==TEXT("L_FirstPassage"))
    {
        if (IsSpellLoadoutOpen()) DrawPassageSpells(*Character->GetSpellcasting());
        else DrawPassagePanel(*Character);
    }
    else DrawStandardPanel(Character);
    if (IsSpellLoadoutOpen()) return;
    const float CenterX = Canvas->ClipX * 0.5f;
    const float CenterY = Canvas->ClipY * 0.5f;
    DrawRect(FLinearColor(0, 0, 0, 0.75f), CenterX - 3.0f, CenterY - 3.0f, 6.0f, 6.0f);
    DrawRect(FLinearColor::White, CenterX - 1.0f, CenterY - 1.0f, 2.0f, 2.0f);

    if (AActor* Target = Character->FindInteractionTarget())
    {
        const FText Action = IWarlockStoryInteractable::Execute_GetInteractionPrompt(Target);
        if (!Action.IsEmpty())
        {
            const FKey Key = UWarlockStoryInputBindings::GetBoundKey(GetOwningPlayerController(),
                UWarlockStoryInputBindings::InteractMapping);
            const FString Prompt = Key.IsValid()
                ? FText::Format(LOCTEXT("Prompt", "[{0}] {1}"), Key.GetDisplayName(), Action).ToString()
                : Action.ToString();
            float Width = 0.0f;
            float Height = 0.0f;
            const float PromptScale = FMath::Clamp(Canvas->ClipX / 1260.f, 1.f, 1.45f);
            GetTextSize(Prompt, Width, Height, nullptr, PromptScale);
            const float Left = CenterX - Width * 0.5f;
            const float Top = CenterY + 24.0f;
            DrawRect(FLinearColor(0, 0, 0, 0.72f), Left - 8.0f, Top - 4.0f, Width + 16.0f, Height + 8.0f);
            DrawText(Prompt, FLinearColor::White, Left, Top, nullptr, PromptScale);
        }
    }
}

void AWarlockStoryHUD::DrawStandardPanel(const AWarlockStoryCharacter* Character)
{
    const UWarlockStoryResourcesComponent* Resources = Character->GetResources();
    if (const auto* Campaign = Cast<AWarlockStoryCampaignController>(GetOwningPlayerController()))
    {
        const FText Objective = Campaign->GetTutorialObjective();
        if (!Objective.IsEmpty())
        {
            const float Size = FMath::Clamp(Canvas->ClipX / 1210.f, 0.94f, 1.55f);
            float Width = 0, Height = 0;
            GetTextSize(Objective.ToString(), Width, Height, nullptr, Size);
            DrawRect(FLinearColor(0.005f, 0.004f, 0.006f, 0.74f), 16, 16, Width + 32, Height + 18);
            DrawRect(FLinearColor(0.62f, 0.39f, 0.16f), 16, 16, 2, Height + 18);
            DrawText(Objective.ToString(), FLinearColor(0.94f, 0.81f, 0.59f), 32, 24, nullptr, Size);
        }
    }
    if (AWarlockStoryPlayerController::IsArcanePracticeWorld(this))
    {
        DrawText(LOCTEXT("ArcaneHelp", "Arcane Testing Grounds | Console: Arcane help").ToString(),
            FLinearColor(0.70f, 0.63f, 0.83f), 24.0f, 24.0f);
        const FKey GravityKey = UWarlockStoryInputBindings::GetBoundKey(GetOwningPlayerController(),
            UWarlockStoryInputBindings::CastAbilityTwoMapping);
        const auto* AbilityTwo = Character->GetSpellcasting()->GetSlotSpell(EWarlockStorySpellSlot::AbilityTwo);
        if (GravityKey.IsValid() && (Character->GetSpellcasting()->GetHeldProp()
            || (AbilityTwo && AbilityTwo->Targeting == EWarlockStorySpellTargeting::PhysicsGrab)))
        {
            const FText Hint = Character->GetSpellcasting()->GetHeldProp()
                ? LOCTEXT("GravityHolding", "Holding a stone | [{0}] Throw where you aim")
                : LOCTEXT("GravityHelp", "West arch: physics stones | [{0}] Grab a stone");
            DrawText(FText::Format(Hint,
                GravityKey.GetDisplayName()).ToString(), FLinearColor(0.70f, 0.63f, 0.83f), 24.0f, 43.0f);
        }
    }
    DrawResource(LOCTEXT("Health", "Health"), Resources->GetHealth(), Resources->GetMaxHealth(),
        FLinearColor(0.78f, 0.17f, 0.15f), Canvas->ClipY - 90.0f);
    DrawResource(LOCTEXT("Mana", "Mana"), Resources->GetMana(), Resources->GetMaxMana(),
        FLinearColor(0.19f, 0.52f, 0.91f), Canvas->ClipY - 54.0f);
    const auto* State = Character->GetPlayerState<AWarlockStoryPlayerState>();
    if (const auto* Entity = State ? State->GetActiveEntity() : nullptr;
        Entity && !Entity->CorruptionEventDeltas.IsEmpty())
    {
        DrawResource(LOCTEXT("Corruption", "Corruption"), State->GetCorruption(), AWarlockStoryPlayerState::MaxCorruption,
            FLinearColor(0.59f, 0.30f, 0.72f), Canvas->ClipY - 27.0f);
    }

    const UWarlockStorySpellcastingComponent* Spellcasting = Character->GetSpellcasting();
    if (const double Remaining = Spellcasting->GetEmpowermentRemaining(); Remaining > 0.0)
    {
        const auto* Active = Spellcasting->GetEmpowerment();
        DrawText(FText::Format(LOCTEXT("ActiveForm", "{0}   {1}s"), Active->DisplayName,
            FText::AsNumber(FMath::CeilToInt(Remaining))).ToString(),
            FLinearColor(0.94f, 0.74f, 0.48f), 24.0f, 64.0f);
    }
    if (IsSpellLoadoutOpen())
    {
        DrawSpellLoadout(*Spellcasting);
        return;
    }

    const FKey LoadoutKey = UWarlockStoryInputBindings::GetBoundKey(GetOwningPlayerController(),
        UWarlockStoryInputBindings::SpellLoadoutMapping);
    if (LoadoutKey.IsValid())
    {
        DrawText(FText::Format(LOCTEXT("LoadoutPrompt", "[{0}] Spell loadout"), LoadoutKey.GetDisplayName()).ToString(),
            FLinearColor(0.84f, 0.81f, 0.72f), 24.0f, Canvas->ClipY - 199.0f);
    }
    const auto DrawSlot = [&](EWarlockStorySpellSlot Slot, const FText& SlotLabel, FName Mapping, float Y)
    {
        const UWarlockStorySpellDefinition* Spell = Spellcasting->GetSlotSpell(Slot);
        if (!Spell)
        {
            return;
        }

        const FKey Key = UWarlockStoryInputBindings::GetBoundKey(GetOwningPlayerController(), Mapping);
        const float Cooldown = Spellcasting->GetSlotCooldownRemaining(Slot);
        FNumberFormattingOptions TimeFormat;
        TimeFormat.SetMinimumFractionalDigits(1).SetMaximumFractionalDigits(1);
        const FText Status = Cooldown > 0.0f
            ? FText::Format(LOCTEXT("Cooldown", "{0} s"), FText::AsNumber(Cooldown, &TimeFormat))
            : Resources->GetMana() < Spell->ManaCost ? LOCTEXT("LowMana", "Low mana") : LOCTEXT("Ready", "Ready");
        const FText Summary = FText::Format(LOCTEXT("SpellSlotSummary", "{0}  {1} ({2} mana)  {3}"),
            SlotLabel, Spell->DisplayName, FText::AsNumber(Spell->ManaCost), Status);
        const FText Line = Key.IsValid()
            ? FText::Format(LOCTEXT("SpellKey", "[{0}] {1}"), Key.GetDisplayName(), Summary) : Summary;
        DrawText(Line.ToString(), FLinearColor::White, 24.0f, Y, nullptr,
            AWarlockStoryCampaignGameMode::IsCampaignStaging(this) ? FMath::Clamp(Canvas->ClipX / 1300.f, 1.f, 1.36f) : 1.f);
    };
    if (Spellcasting->IsCharging())
    {
        DrawText(TEXT("Raising the dead   ·   Release to cancel"), FLinearColor(0.90f, 0.76f, 0.57f),
            Canvas->ClipX * 0.5f - 110, Canvas->ClipY * 0.58f);
    }
    DrawSlot(EWarlockStorySpellSlot::LeftHand, AWarlockStoryCampaignGameMode::IsCampaignStaging(this)
        ? LOCTEXT("TwoHanded", "Both hands") : LOCTEXT("LeftHand", "Left hand"),
        UWarlockStoryInputBindings::CastPrimaryMapping, Canvas->ClipY - 179.0f);
    DrawSlot(EWarlockStorySpellSlot::RightHand, LOCTEXT("RightHand", "Right hand"),
        UWarlockStoryInputBindings::CastRightHandMapping, Canvas->ClipY - 159.0f);
    DrawSlot(EWarlockStorySpellSlot::AbilityOne, LOCTEXT("AbilityOne", "Ability 1"),
        UWarlockStoryInputBindings::CastAbilityOneMapping, Canvas->ClipY - 139.0f);
    DrawSlot(EWarlockStorySpellSlot::AbilityTwo, LOCTEXT("AbilityTwo", "Ability 2"),
        UWarlockStoryInputBindings::CastAbilityTwoMapping, Canvas->ClipY - 119.0f);

}

void AWarlockStoryHUD::DrawResource(const FText& Label, float Current, float Max, FLinearColor Color, float Y)
{
    constexpr float Left = 24.0f;
    constexpr float Width = 180.0f;
    const FString Value = FText::Format(LOCTEXT("ResourceValue", "{0}  {1}/{2}"),
        Label, FMath::RoundToInt(Current), FMath::RoundToInt(Max)).ToString();
    DrawText(Value, FLinearColor::White, Left, Y);
    DrawRect(FLinearColor(0.03f, 0.03f, 0.04f, 0.8f), Left, Y + 17.0f, Width, 8.0f);
    DrawRect(Color, Left, Y + 17.0f, Width * FMath::Clamp(Current / Max, 0.0f, 1.0f), 8.0f);
}

// Keep the reading area inside a centred 2:1 frame on ultrawide screens.
// World-space reticle and interaction prompts remain on the true view centre.
void AWarlockStoryHUD::DrawPassagePanel(const AWarlockStoryCharacter& Hero)
{
    const auto* PC=Cast<AWarlockStoryCampaignController>(GetOwningPlayerController());
    if (!PC || !PC->HasCampaign()) return;
    const float S=FMath::Clamp(FMath::Min(Canvas->ClipX/1280.f,Canvas->ClipY/850.f),.8f,2.5f);
    const float X=FMath::RoundToFloat(FMath::Max(0.f,(Canvas->ClipX-Canvas->ClipY*2.f)*.5f)+26*S);
    const FLinearColor Ink(.008f,.006f,.009f,.81f),Gold(.88f,.61f,.30f),Paper(.98f,.91f,.78f);
    const FString Goal=PC->GetTutorialObjective().ToString();
    if (!Goal.IsEmpty())
    {
        float W,H;
        GetTextSize(Goal,W,H,nullptr,1.f);
        const float FontScale=FMath::Min(S*1.25f,(Canvas->ClipX-2*X-40*S)/FMath::Max(1.f,W));
        DrawRect(Ink,X,24*S,W*FontScale+32*S,H*FontScale+20*S);
        DrawRect(Gold,X,24*S,2*S,H*FontScale+20*S);
        DrawText(Goal,Paper,X+16*S,33*S,nullptr,FontScale);
    }

    const auto* Casts=Hero.GetSpellcasting();
    const auto* Spell=Casts->GetPrimarySpell();
    const auto* Vitals=Hero.GetResources();
    const auto* State=Hero.GetPlayerState<AWarlockStoryPlayerState>();
    const auto* Entity=State ? State->GetActiveEntity() : nullptr;
    const bool Corruption=Entity && !Entity->CorruptionEventDeltas.IsEmpty();
    const float Top=Canvas->ClipY-(Corruption ? 189.f : 161.f)*S;
    const float Left=X+15*S;
    DrawRect(Ink,X,Top,334*S,(Corruption?162.f:134.f)*S);
    DrawRect(Gold,X,Top,334*S,S);
    const auto Key=[PC](FName Mapping)
    {
        const auto Bound=UWarlockStoryInputBindings::GetBoundKey(PC,Mapping);
        return Bound.IsValid() ? Bound.GetDisplayName().ToString() : FString(TEXT("Unbound"));
    };
    const FString CastKey=Key(UWarlockStoryInputBindings::CastPrimaryMapping);
    const FString BookKey=Key(UWarlockStoryInputBindings::SpellLoadoutMapping);
    const FString Title=Spell ? Spell->DisplayName.ToString() : TEXT("Choose a spell");
    const FString Book=FString::Printf(TEXT("[%s]  Spells"),*BookKey);
    float TextWidth,TextHeight;
    GetTextSize(Book,TextWidth,TextHeight,nullptr,1.f);
    const float BookScale=FMath::Min(1.f,122.f/FMath::Max(TextWidth,1.f));
    const float BookWidth=TextWidth*BookScale;
    DrawText(Book,Gold,X+(319.f-BookWidth)*S,Top+13*S,nullptr,S*BookScale);
    GetTextSize(Title,TextWidth,TextHeight,nullptr,1.f);
    DrawText(Title,Paper,Left,Top+9*S,nullptr,S*FMath::Min(1.35f,(292.f-BookWidth)/FMath::Max(TextWidth,1.f)));
    if (Spell)
    {
        const float Wait=Casts->GetPrimaryCooldownRemaining();
        const bool Low=Vitals->GetMana()<Spell->ManaCost;
        const FString Status=Casts->IsCharging() ? TEXT("Release to cancel") : Wait>0.f ?
            FString::Printf(TEXT("%.1f s"),Wait) : Low ? TEXT("Low mana") : TEXT("Ready");
        const FString Line=FString::Printf(TEXT("[%s]    %g mana    /    %s"),*CastKey,Spell->ManaCost,*Status);
        GetTextSize(Line,TextWidth,TextHeight,nullptr,1.f);
        DrawText(Line,Low ? FLinearColor(1.f,.51f,.33f) : Paper,Left,Top+36*S,nullptr,
            S*FMath::Min(1.06f,304.f/FMath::Max(1.f,TextWidth)));
    }
    const auto Meter=[&](const TCHAR* Name,float Value,float Maximum,FLinearColor Color,int32 Row)
    {
        const float Y=Top+(62.f+28.f*Row)*S;
        const float Fill=Maximum>0 ? FMath::Clamp(Value/Maximum,0.f,1.f) : 0.f;
        DrawText(Name,Paper,Left,Y,nullptr,S);
        DrawRect(FLinearColor(.074f,.061f,.066f),Left+88*S,Y+5*S,137*S,7*S);
        DrawRect(Color,Left+88*S,Y+5*S,137*S*Fill,7*S);
        const FString Readout=FString::Printf(TEXT("%d / %d"),FMath::RoundToInt(Value),FMath::RoundToInt(Maximum));
        GetTextSize(Readout,TextWidth,TextHeight,nullptr,S);
        DrawText(Readout,Paper,X+319*S-TextWidth,Y,nullptr,S);
    };
    Meter(TEXT("Health"),Vitals->GetHealth(),Vitals->GetMaxHealth(),FLinearColor(.69f,.102f,.073f),0);
    Meter(TEXT("Mana"),Vitals->GetMana(),Vitals->GetMaxMana(),FLinearColor(.115f,.39f,.73f),1);
    if (Corruption) Meter(TEXT("Corruption"),State->GetCorruption(),AWarlockStoryPlayerState::MaxCorruption,
        FLinearColor(.49f,.17f,.61f),2);
}

void AWarlockStoryHUD::DrawPassageSpells(const UWarlockStorySpellcastingComponent& Spells)
{
    const auto& Options=Spells.GetAvailableSpells();
    if (!Options.IsValidIndex(SelectedSpell) || !Options[SelectedSpell]) { CloseSpellLoadout(); return; }
    const auto* Focus=Options[SelectedSpell].Get();
    const auto* Equipped=Spells.GetPrimarySpell();
    const auto* State=GetOwningPlayerController()->GetPlayerState<AWarlockStoryPlayerState>();
    const auto* Entity=State ? State->GetActiveEntity() : nullptr;
    const float S=FMath::Clamp(FMath::Min(Canvas->ClipY/790.f,Canvas->ClipX/1100.f),.65f,2.5f);
    const float X=Canvas->ClipX*.5f-324*S,Y=Canvas->ClipY*.5f-203*S;
    const FLinearColor Gold(.93f,.65f,.33f),Ivory(.94f,.883f,.77f),Muted(.63f,.57f,.50f);
    auto Label=[&](const FString& Value,float U,float V,float FontSize,FLinearColor Color,float Width)
    {
        float W,H;
        GetTextSize(Value,W,H,nullptr,1.f);
        DrawText(Value,Color,X+U*S,Y+V*S,nullptr,S*FMath::Min(FontSize,Width/FMath::Max(W,1.f)));
    };
    DrawRect(FLinearColor(.004f,.003f,.006f,.38f),0,0,Canvas->ClipX,Canvas->ClipY);
    DrawRect(FLinearColor(.016f,.012f,.014f,.98f),X,Y,648*S,406*S);
    for (float V:{0.f,404.f}) DrawRect(Gold,X,Y+V*S,648*S,2*S);
    Label(TEXT("Spellbook"),28,20,1.85f,Gold,280);
    if (Entity) Label(Entity->DisplayName.ToString(),374,26,1.24f,Ivory,244);
    const int32 First=FMath::Clamp(SelectedSpell-2,0,FMath::Max(0,Options.Num()-5));
    for (int32 I=First;I<Options.Num() && I<First+5;++I)
    {
        const auto* Item=Options[I].Get();
        if (!Item) continue;
        const float V=72.f+41.f*(I-First);
        const bool Chosen=I==SelectedSpell;
        if (Chosen)
        {
            DrawRect(FLinearColor(.16f,.092f,.047f),X+20*S,Y+V*S,608*S,37*S);
            DrawRect(Gold,X+20*S,Y+V*S,2*S,37*S);
        }
        const auto* Schools=StaticEnum<EWarlockStoryMagicSchool>();
        Label(Item->DisplayName.ToString(),35,V+8,1.24f,Chosen ? Gold : Ivory,238);
        Label(Schools->GetDisplayNameTextByValue(static_cast<int64>(Item->School)).ToString(),282,V+9,1.05f,Muted,154);
        if (Item==Equipped) Label(TEXT("Equipped"),486,V+9,1.08f,Gold,126);
    }
    const FString Stats=FString::Printf(TEXT("%g mana     /     %g s cooldown"),Focus->ManaCost,Focus->CooldownSeconds);
    Label(Stats,30,283,1.14f,Gold,570);
    Label(LoadoutStatus.IsEmpty()?Focus->Description.ToString():LoadoutStatus.ToString(),30,313,1.06f,Ivory,586);
    DrawRect(FLinearColor(.25f,.16f,.09f),X+28*S,Y+351*S,592*S,S);
    Label(TEXT("Arrow keys   Choose        Enter   Equip        Esc   Close"),30,367,1.1f,Ivory,580);
}

#undef LOCTEXT_NAMESPACE
