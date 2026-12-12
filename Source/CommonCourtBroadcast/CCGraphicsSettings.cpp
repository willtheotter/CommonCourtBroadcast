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

	bool ParseHex(const FString& In, FColor& Out)
	{
		FString Hex = In.TrimStartAndEnd();
		Hex.RemoveFromStart(TEXT("#"));
		if (Hex.Len() == 3)
		{
			Hex = FString::Printf(TEXT("%c%c%c%c%c%c"), Hex[0], Hex[0], Hex[1], Hex[1], Hex[2], Hex[2]);
		}
		if (Hex.Len() != 6)
		{
			return false;
		}
		for (const TCHAR C : Hex)
		{
			if (!FChar::IsHexDigit(C))
			{
				return false;
			}
		}
		Out = FColor::FromHex(Hex);
		Out.A = 255;
		return true;
	}

	FString ToHex(const FColor& C)
	{
		return FString::Printf(TEXT("#%02X%02X%02X"), C.R, C.G, C.B);
	}

	FColor ReadableOn(const FColor& Background)
	{
		const FCCPalette& P = UCCGraphicsSettings::GetPalette();
		return ContrastRatio(P.InkDark, Background) >= ContrastRatio(P.InkLight, Background) ? P.InkDark : P.InkLight;
	}
}
