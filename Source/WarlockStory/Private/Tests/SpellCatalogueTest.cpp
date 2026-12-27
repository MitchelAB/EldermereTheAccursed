#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "WarlockStorySpellCatalogue.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryIntroSpellCatalogue, "WarlockStory.MagicCatalogue.Introductory",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryIntroSpellCatalogue::RunTest(const FString& Parameters)
{
    const auto* Catalogue = LoadObject<UWarlockStorySpellCatalogue>(nullptr,
        TEXT("/Game/WarlockStory/Campaign/Spells/DA_IntroSpellCatalogue.DA_IntroSpellCatalogue"));
    if (!TestNotNull(TEXT("The approved introductory catalogue loads"), Catalogue))
    {
        return false;
    }

    const FName VoidEntity(TEXT("UnboundVoid"));
    const FName King(TEXT("WitheredKing"));
    const FName Sovereign(TEXT("CrimsonSovereign"));
    using School = EWarlockStoryMagicSchool;
    using Mode = EWarlockStorySpellCastMode;
    using Resource = EWarlockStorySpellResourcePolicy;
    struct FExpectedSpell
    {
        FName Id;
        School MagicSchool;
        Mode CastMode;
        Resource ResourcePolicy;
        TArray<FName> IntroductoryEntities;
        TArray<FName> VariationEntities;
    };
    const FExpectedSpell Approved[] = {
        {FName(TEXT("SoulStrike")), School::Soul, Mode::Instant, Resource::AccursedMana,
            {VoidEntity, King, Sovereign}, {VoidEntity, King, Sovereign}},
        {FName(TEXT("VoidBolt")), School::Void, Mode::Instant, Resource::AccursedMana, {VoidEntity}, {}},
        {FName(TEXT("GravitationalPull")), School::Gravity, Mode::Instant, Resource::AccursedMana,
            {VoidEntity}, {VoidEntity, Sovereign}},
        {FName(TEXT("RaiseTheDead")), School::Necromancy, Mode::Charged, Resource::AccursedMana, {King}, {}},
        {FName(TEXT("ShadowLash")), School::Shadow, Mode::Instant, Resource::AccursedMana, {King}, {}},
        {FName(TEXT("BloodLance")), School::Blood, Mode::Instant, Resource::AccursedManaAndCorruptHealth, {Sovereign}, {}},
    };
    TestEqual(TEXT("Exactly six approved introductory spells"), Catalogue->Entries.Num(), static_cast<int32>(UE_ARRAY_COUNT(Approved)));

    const auto CheckEntitlement = [this](FName EntityId, School MagicSchool)
    {
        const FString Path = FString::Printf(TEXT("/Game/WarlockStory/Entities/DA_%s.DA_%s"),
            *EntityId.ToString(), *EntityId.ToString());
        const auto* Entity = LoadObject<UWarlockStoryAncientEntity>(nullptr, *Path);
        TestTrue(FString::Printf(TEXT("%s binding permits the catalogue school"), *EntityId.ToString()),
            Entity && Entity->AllowsSchool(MagicSchool));
    };

    TSet<FName> VerifiedIds;
    for (const auto& Expected : Approved)
    {
        const auto* Entry = Catalogue->Entries.FindByPredicate(
            [&Expected](const auto& Candidate) { return Candidate.SpellId == Expected.Id; });
        const FString Id = Expected.Id.ToString();
        if (!TestNotNull(FString::Printf(TEXT("Catalogue contains %s"), *Id), Entry))
        {
            continue;
        }
        VerifiedIds.Add(Entry->SpellId);
        TestEqual(FString::Printf(TEXT("%s school"), *Id), Entry->School, Expected.MagicSchool);
        TestEqual(FString::Printf(TEXT("%s casting mode"), *Id), Entry->CastMode, Expected.CastMode);
        TestEqual(FString::Printf(TEXT("%s resource policy"), *Id), Entry->ResourcePolicy, Expected.ResourcePolicy);
        TestTrue(FString::Printf(TEXT("%s provides display, function and corruption text"), *Id),
            !Entry->DisplayName.IsEmpty() && !Entry->CoreBehavior.IsEmpty() && !Entry->CorruptionBehavior.IsEmpty());
        TestTrue(FString::Printf(TEXT("%s introductory grants match the approved set"), *Id),
            Entry->IntroductoryEntities.Num() == Expected.IntroductoryEntities.Num()
            && !Expected.IntroductoryEntities.ContainsByPredicate([Entry](FName EntityId)
                { return !Entry->IntroductoryEntities.Contains(EntityId); }));
        for (FName EntityId : Entry->IntroductoryEntities)
        {
            CheckEntitlement(EntityId, Entry->School);
        }

        TestEqual(FString::Printf(TEXT("%s variation count"), *Id), Entry->Variations.Num(), Expected.VariationEntities.Num());
        for (FName EntityId : Expected.VariationEntities)
        {
            const auto* Variation = Entry->Variations.FindByPredicate(
                [EntityId](const auto& Candidate) { return Candidate.EntityId == EntityId; });
            TestTrue(FString::Printf(TEXT("%s has a distinct variation for %s"), *Id, *EntityId.ToString()),
                Variation && !Variation->Behavior.IsEmpty());
            CheckEntitlement(EntityId, Entry->School);
        }
    }
    TestEqual(TEXT("Catalogue entries have unique approved IDs"), VerifiedIds.Num(), Catalogue->Entries.Num());
    return true;
}

#endif
