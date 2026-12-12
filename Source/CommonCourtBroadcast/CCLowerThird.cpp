#include "CCLowerThird.h"

#include "CCGraphicsSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCLowerThird, Log, All);

namespace CCLowerThird
{
	// Layers along X, back to front.
	constexpr int32 LayerPlate = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerText = 2;

	// Web QC thresholds (lower-third.json): tag text on the accent must reach 4.5:1 (blocking);
	// the accent bar against the panel should reach 1.5:1 (warning only).
	constexpr float MinTagContrast = 4.5f;
	constexpr float MinBarContrast = 1.5f;

	constexpr float MinScale = 0.001f;

	static bool ParseHex(const FString& In, FColor& Out)
	{
		FString Hex = In;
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

	static FString ToHex(const FColor& C)
	{
		return FString::Printf(TEXT("#%02X%02X%02X"), C.R, C.G, C.B);
	}

	static float TextWidth(const UTextRenderComponent* Text)
	{
		return Text->Text.IsEmpty() ? 0.f : Text->GetTextLocalSize().Y;
	}
}

ACCLowerThird::ACCLowerThird()
{
	// Off-air look of the web template: staged in from the left, about 450 ms.
	TransitionStyle = ECCTransitionStyle::Staged;
	TransitionDirection = ECCTransitionDirection::FromLeft;
	TransitionSeconds = 0.45f;

	TopStrip = MakeBox(TEXT("TopStrip"));
	BottomStrip = MakeBox(TEXT("BottomStrip"));
	AccentBar = MakeBox(TEXT("AccentBar"));
	TagChip = MakeBox(TEXT("TagChip"));

	TagText = MakeText(TEXT("Tag"));
	HeadlineText = MakeText(TEXT("Headline"));
	SubtitleText = MakeText(TEXT("Subtitle"));
	DelayedCaption = MakeText(TEXT("DelayedCaption"));
}

// ---------------------------------------------------------------------------
// Data

void ACCLowerThird::UpdateLowerThird(const FString& Headline, const FString& Subtitle, const FString& Tag, const FString& AccentColor)
{
	const FString CleanHeadline = Headline.TrimStartAndEnd();
	if (CleanHeadline.IsEmpty())
	{
		UE_LOG(LogCCLowerThird, Warning, TEXT("UpdateLowerThird refused: Headline is empty; keeping the current values."));
		return;
	}

	HeadlineValue = TrimField(CleanHeadline, MaxHeadlineLength, TEXT("Headline"), TEXT("MaxHeadlineLength"));
	SubtitleValue = TrimField(Subtitle.TrimStartAndEnd(), MaxSubtitleLength, TEXT("Subtitle"), TEXT("MaxSubtitleLength"));
	TagValue = TrimField(Tag.TrimStartAndEnd(), MaxTagLength, TEXT("Tag"), TEXT("MaxTagLength"));
	AccentColorValue = AccentColor.TrimStartAndEnd();
	ResolveAccent(AccentColorValue, /*bLog*/ true);

	if (bDataDelayed)
	{
		UE_LOG(LogCCLowerThird, Log, TEXT("UpdateLowerThird received while data is delayed: holding the shown values until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}

	RefreshContent();
}

void ACCLowerThird::ApplyDataFromDetails()
{
	UpdateLowerThird(HeadlineValue, SubtitleValue, TagValue, AccentColorValue);
}

FString ACCLowerThird::TrimField(const FString& Value, int32 MaxLen, const TCHAR* Field, const TCHAR* LimitName) const
{
	FString Trimmed;
	if (TrimToLength(Value, MaxLen, Trimmed))
	{
		Trimmed.TrimEndInline();
		UE_LOG(LogCCLowerThird, Warning, TEXT("%s \"%s\" is %d characters; trimmed to \"%s\" (%s = %d)."),
			Field, *Value, Value.Len(), *Trimmed, LimitName, FMath::Max(1, MaxLen));
	}
	return Trimmed;
}

FColor ACCLowerThird::ResolveAccent(const FString& Hex, bool bLog) const
{
	using namespace CCLowerThird;
	const FCCPalette& P = Palette();

	if (Hex.IsEmpty())
	{
		return P.Accent;
	}

	FColor Accent;
	if (!ParseHex(Hex, Accent))
	{
		if (bLog)
		{
			UE_LOG(LogCCLowerThird, Warning, TEXT("AccentColor \"%s\" is not a hex colour (#RRGGBB); using the palette accent %s."), *Hex, *ToHex(P.Accent));
		}
		return P.Accent;
	}

	const float TagContrast = CCColor::ContrastRatio(CCColor::ReadableOn(Accent), Accent);
	if (TagContrast < MinTagContrast)
	{
		if (bLog)
		{
			UE_LOG(LogCCLowerThird, Warning, TEXT("AccentColor \"%s\": tag text contrast %.2f:1 is below %.1f:1; using the palette accent %s."),
				*Hex, TagContrast, MinTagContrast, *ToHex(P.Accent));
		}
		return P.Accent;
	}

	const float BarContrast = CCColor::ContrastRatio(Accent, P.Panel);
	if (bLog && BarContrast < MinBarContrast)
	{
		UE_LOG(LogCCLowerThird, Warning, TEXT("AccentColor \"%s\": accent bar contrast %.2f:1 against the panel is below %.1f:1; it may be hard to see."),
			*Hex, BarContrast, MinBarContrast);
	}
	return Accent;
}

void ACCLowerThird::CommitLatestToShown()
{
	// Values typed into the Details panel are trimmed silently here; UpdateLowerThird is where warnings are logged.
	ShownHeadline = HeadlineValue.Left(FMath::Max(1, MaxHeadlineLength));
	ShownSubtitle = SubtitleValue.Left(FMath::Max(1, MaxSubtitleLength));
	ShownTag = TagValue.Left(FMath::Max(1, MaxTagLength));
	ShownAccentColor = ResolveAccent(AccentColorValue, /*bLog*/ false);
	ShownAccent = CCLowerThird::ToHex(ShownAccentColor);
	bHasShown = true;
}

void ACCLowerThird::RefreshContent()
{
	HeadlineText->SetText(FText::FromString(ShownHeadline));
	SubtitleText->SetText(FText::FromString(ShownSubtitle));
	TagText->SetText(FText::FromString(ShownTag));
	DelayedCaption->SetText(FText::FromString(DelayedText));

	// The accent is data, so its colours change with updates.
	ApplyShapeColor(AccentBar, AccentBarMID, ShownAccentColor);
	ApplyShapeColor(TagChip, TagChipMID, ShownAccentColor);
	ApplyTextStyle(TagText, CCColor::ReadableOn(ShownAccentColor));

	// Width follows the text.
	ApplyLayout();
}

// ---------------------------------------------------------------------------
// Look

void ACCLowerThird::ApplyLook()
{
	const FCCPalette& P = Palette();

	ApplyShapeColor(TopStrip, TopStripMID, P.Panel);
	ApplyShapeColor(BottomStrip, BottomStripMID, P.PanelDeep);
	ApplyShapeColor(AccentBar, AccentBarMID, ShownAccentColor);
	ApplyShapeColor(TagChip, TagChipMID, ShownAccentColor);

	ApplyTextStyle(HeadlineText, P.Text);
	ApplyTextStyle(SubtitleText, P.TextDim);
	ApplyTextStyle(DelayedCaption, P.Delayed);
	ApplyTextStyle(TagText, CCColor::ReadableOn(ShownAccentColor));
}

// ---------------------------------------------------------------------------
// Layout

void ACCLowerThird::PlaceTextScaled(UTextRenderComponent* Text, float X, float Y, float Size, float Amount, bool bVisible) const
{
	PlaceText(Text, X, Y, Size, CCLowerThird::LayerText);
	// Text can't fade with an opaque material, so it unfolds vertically about its centre line.
	Text->SetRelativeScale3D(FVector(1.f, 1.f, FMath::Max(Amount, CCLowerThird::MinScale)));
	Text->SetVisibility(bVisible && Amount > 0.f && IsShowing());
}

void ACCLowerThird::ApplyLayout()
{
	using namespace CCLowerThird;

	// Staged amounts (all 1 when on air and still, all 0 when off air).
	const float BarAmt = StageAmount(0.f, BarEnd);
	const float PlateAmt = StageAmount(PlateStart, PlateEnd);
	const float TextAmt = StageAmount(TextStart, 1.f);

	const bool bHasTag = !ShownTag.IsEmpty();
	const bool bHasSubtitle = !ShownSubtitle.IsEmpty();
	const bool bBottomRow = bHasSubtitle || bDataDelayed;

	const float H = BoxHeight;
	const float StripsH = TopHeight + (bBottomRow ? BottomHeight : 0.f);
	const float TopY = H - StripsH;
	const float BottomY = H - BottomHeight;
	const float BodyX = BarWidth;
	const float MaxBodyW = FMath::Max(0.f, BoxWidth - BarWidth);

	// Measure at full size first (text width depends on font, size and scale).
	for (UTextRenderComponent* Text : { HeadlineText.Get(), SubtitleText.Get(), TagText.Get(), DelayedCaption.Get() })
	{
		Text->SetXScale(1.f);
	}
	HeadlineText->SetWorldSize(HeadlineTextSize);
	SubtitleText->SetWorldSize(SubtitleTextSize);
	TagText->SetWorldSize(TagTextSize);
	DelayedCaption->SetWorldSize(DelayedTextSize);

	const float TagW = bHasTag ? TextWidth(TagText) + 2.f * TagPadX : 0.f;
	const float TagPart = bHasTag ? TagW + Gap : 0.f;
	float HeadlineW = TextWidth(HeadlineText);
	float SubtitleW = bHasSubtitle ? TextWidth(SubtitleText) : 0.f;
	const float DelayedW = bDataDelayed ? TextWidth(DelayedCaption) : 0.f;
	const float DelayedPart = bDataDelayed ? (bHasSubtitle ? Gap : 0.f) + DelayedW : 0.f;

	// A line that still doesn't fit the box after trimming is narrowed (never overflows the plate).
	const float HeadlineRoom = MaxBodyW - PadLeft - TagPart - PadRight;
	if (HeadlineW > HeadlineRoom && HeadlineW > 0.f && HeadlineRoom > 0.f)
	{
		HeadlineText->SetXScale(HeadlineRoom / HeadlineW);
		HeadlineW = HeadlineRoom;
	}
	const float SubtitleRoom = MaxBodyW - PadLeft - DelayedPart - PadRight;
	if (SubtitleW > SubtitleRoom && SubtitleW > 0.f && SubtitleRoom > 0.f)
	{
		SubtitleText->SetXScale(SubtitleRoom / SubtitleW);
		SubtitleW = SubtitleRoom;
	}

	const float TopW = PadLeft + TagPart + HeadlineW + PadRight;
	const float BottomW = bBottomRow ? PadLeft + SubtitleW + DelayedPart + PadRight : 0.f;
	const float BodyW = FMath::Clamp(FMath::Max(TopW, BottomW), FMath::Min(MinPlateWidth, MaxBodyW), MaxBodyW);
	CurrentPlateWidth = BarWidth + BodyW;

	// Bar grows up from the bottom edge; plates grow right from the bar.
	const float BarH = StripsH * BarAmt;
	PlaceBox(AccentBar, 0.f, H - BarH, BarWidth, BarH, LayerBlocks);
	PlaceBox(TopStrip, BodyX, TopY, BodyW * PlateAmt, TopHeight, LayerPlate);
	PlaceBox(BottomStrip, BodyX, BottomY, bBottomRow ? BodyW * PlateAmt : 0.f, BottomHeight, LayerPlate);

	// Top row: [tag] headline, centred on the strip.
	const float TopCentreY = TopY + TopHeight * 0.5f;
	const float TagX = BodyX + PadLeft;
	const float ChipH = TagHeight * TextAmt;
	PlaceBox(TagChip, TagX, TopCentreY - ChipH * 0.5f, bHasTag ? TagW : 0.f, ChipH, LayerBlocks);
	PlaceTextScaled(TagText, TagX + TagW * 0.5f, TopCentreY, TagTextSize, TextAmt, bHasTag);
	TagText->SetHorizontalAlignment(EHTA_Center);

	PlaceTextScaled(HeadlineText, TagX + TagPart, TopCentreY, HeadlineTextSize, TextAmt, true);
	HeadlineText->SetHorizontalAlignment(EHTA_Left);

	// Bottom row: subtitle, then DATA DELAYED.
	const float BottomCentreY = BottomY + BottomHeight * 0.5f;
	PlaceTextScaled(SubtitleText, BodyX + PadLeft, BottomCentreY, SubtitleTextSize, TextAmt, bHasSubtitle);
	SubtitleText->SetHorizontalAlignment(EHTA_Left);

	const float DelayedX = BodyX + PadLeft + SubtitleW + (bHasSubtitle ? Gap : 0.f);
	PlaceTextScaled(DelayedCaption, DelayedX, BottomCentreY, DelayedTextSize, TextAmt, bDataDelayed);
	DelayedCaption->SetHorizontalAlignment(EHTA_Left);
}
