#include "CCGraphicsSettings.h"

#include "CCGraphicBase.h"
#include "UObject/UObjectIterator.h"

#if WITH_EDITOR
void UCCGraphicsSettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	// Redraw every placed graphic so a palette or look change shows at once.
	for (TObjectIterator<ACCGraphicBase> It; It; ++It)
	{
		if (!It->IsTemplate() && IsValid(*It))
		{
			It->RefreshGraphic();
		}
	}
}
#endif

namespace CCColor
{
	static float Luminance(const FColor& C)
	{
		auto Channel = [](uint8 V)
		{
			const float S = V / 255.f;
			return S <= 0.03928f ? S / 12.92f : FMath::Pow((S + 0.055f) / 1.055f, 2.4f);
		};
		return 0.2126f * Channel(C.R) + 0.7152f * Channel(C.G) + 0.0722f * Channel(C.B);
	}

	float ContrastRatio(const FColor& A, const FColor& B)
	{
		const float LA = Luminance(A);
		const float LB = Luminance(B);
		return (FMath::Max(LA, LB) + 0.05f) / (FMath::Min(LA, LB) + 0.05f);
	}

	FColor ReadableOn(const FColor& Background)
	{
		const FCCPalette& P = UCCGraphicsSettings::GetPalette();
		return ContrastRatio(P.InkDark, Background) >= ContrastRatio(P.InkLight, Background) ? P.InkDark : P.InkLight;
	}
}
