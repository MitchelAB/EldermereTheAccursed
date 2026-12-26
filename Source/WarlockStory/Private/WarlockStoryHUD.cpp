#include "WarlockStoryHUD.h"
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

    SelectedSlot = 0;
    SelectEquippedSpell(*Character->GetSpellcasting());
    LoadoutInput = NewObject<UInputComponent>(this);
    LoadoutInput->bBlockInput = true;
    LoadoutInput->Priority = 100;
    for (const FKey& Key : { EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right, EKeys::Enter, EKeys::Escape, EKeys::Tab })
    {
        LoadoutInput->BindKey(Key, IE_Pressed, this, &AWarlockStoryHUD::HandleLoadoutKey);
    }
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
    if (Key == EKeys::Up || Key == EKeys::Down)
    {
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
            if (!bPractice || Spells.CanUseSpell(Available[SelectedSpell]))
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
                LoadoutStatus = LOCTEXT("WaitForCooldown", "Wait for both slots to finish cooling.");
                return;
            }
        }
        Spells.RequestEquipSpell(static_cast<EWarlockStorySpellSlot>(SelectedSlot), SelectedSpell);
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

    const FText Labels[] = { LOCTEXT("LoadoutLeft", "Left hand"), LOCTEXT("LoadoutRight", "Right hand"),
        LOCTEXT("LoadoutAbilityOne", "Ability 1"), LOCTEXT("LoadoutAbilityTwo", "Ability 2") };
    for (int32 Index = 0; Index < SlotCount; ++Index)
    {
        const auto Slot = static_cast<EWarlockStorySpellSlot>(Index);
        const auto* Spell = Spells.GetSlotSpell(Slot);
        const float Y = Top + 45.0f + Index * 25.0f;
        if (Index == SelectedSlot)
        {
            DrawRect(FLinearColor(0.17f, 0.13f, 0.09f), Left + 13.0f, Y - 3.0f, Width - 26.0f, 22.0f);
        }
        DrawText(Labels[Index].ToString(), Index == SelectedSlot ? Accent : FLinearColor::White, Left + 22.0f, Y);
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
    DrawText(LOCTEXT("LoadoutControls", "Up/Down: slot   Left/Right: spell   Enter: equip   Esc: close").ToString(),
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

    const UWarlockStoryResourcesComponent* Resources = Character->GetResources();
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
        DrawText(Line.ToString(), FLinearColor::White, 24.0f, Y);
    };
    DrawSlot(EWarlockStorySpellSlot::LeftHand, LOCTEXT("LeftHand", "Left hand"),
        UWarlockStoryInputBindings::CastPrimaryMapping, Canvas->ClipY - 179.0f);
    DrawSlot(EWarlockStorySpellSlot::RightHand, LOCTEXT("RightHand", "Right hand"),
        UWarlockStoryInputBindings::CastRightHandMapping, Canvas->ClipY - 159.0f);
    DrawSlot(EWarlockStorySpellSlot::AbilityOne, LOCTEXT("AbilityOne", "Ability 1"),
        UWarlockStoryInputBindings::CastAbilityOneMapping, Canvas->ClipY - 139.0f);
    DrawSlot(EWarlockStorySpellSlot::AbilityTwo, LOCTEXT("AbilityTwo", "Ability 2"),
        UWarlockStoryInputBindings::CastAbilityTwoMapping, Canvas->ClipY - 119.0f);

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
            GetTextSize(Prompt, Width, Height);
            const float Left = CenterX - Width * 0.5f;
            const float Top = CenterY + 24.0f;
            DrawRect(FLinearColor(0, 0, 0, 0.72f), Left - 8.0f, Top - 4.0f, Width + 16.0f, Height + 8.0f);
            DrawText(Prompt, FLinearColor::White, Left, Top);
        }
    }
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

#undef LOCTEXT_NAMESPACE
