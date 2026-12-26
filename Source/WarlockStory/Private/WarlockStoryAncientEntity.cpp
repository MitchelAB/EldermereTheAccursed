#include "WarlockStoryAncientEntity.h"

bool UWarlockStoryAncientEntity::AllowsSchool(EWarlockStoryMagicSchool School, bool bPrimaryOnly) const
{
    // Keep NPC-only schools unavailable to the Accursed even if a definition is misconfigured.
    if (School != EWarlockStoryMagicSchool::Void && School != EWarlockStoryMagicSchool::Gravity
        && School != EWarlockStoryMagicSchool::Soul && School != EWarlockStoryMagicSchool::Necromancy
        && School != EWarlockStoryMagicSchool::Shadow && School != EWarlockStoryMagicSchool::Blood)
    {
        return false;
    }
    return School == PrimarySchool || (!bPrimaryOnly && SecondarySchools.Contains(School));
}
