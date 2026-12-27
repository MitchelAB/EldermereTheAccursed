#pragma once
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/Paths.h"

namespace WarlockStoryTypography
{
    // Resolve the player's own installed typeface. No Windows font is copied into game content.
    inline FSlateFontInfo Display(FSlateFontInfo Fallback, int32 Size, int32 Tracking = 0)
    {
        static const TSharedPtr<FCompositeFont> Typeface = []() -> TSharedPtr<FCompositeFont>
        {
            const FString Root = FPlatformMisc::GetEnvironmentVariable(TEXT("WINDIR"));
            const FString Path = Root / TEXT("Fonts/georgia.ttf");
            if (Root.IsEmpty() || !FPaths::FileExists(Path)) return nullptr;
            return MakeShared<FCompositeFont>(FName(TEXT("Regular")), Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
        }();
        if (Typeface) Fallback = FSlateFontInfo(Typeface, Size, TEXT("Regular"));
        Fallback.Size = Size;
        Fallback.LetterSpacing = Tracking;
        return Fallback;
    }
}
