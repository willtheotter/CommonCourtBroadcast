#include "CCPitchSequence.h"

#include "CCGraphicsSettings.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCPitchSequence, Log, All);

namespace CCPitchSequence
{
	constexpr float CubeSize = 100.f;
	constexpr float Pad = 24.f;
	constexpr float EdgeHeight = 2.f;
	constexpr float BatterY = 40.f;
	constexpr float PitcherY = 76.f;
	constexpr float SituationY = 104.f;
	constexpr float DividerY = 124.f;
	constexpr float FirstRowY = 150.f;
	constexpr float RowStep = 30.f;
	constexpr float ResultY = 404.f;
	constexpr float LegendY = 434.f;
	constexpr float Credit1Y = 461.f;
	constexpr float Credit2Y = 480.f;
	constexpr float TagWidth = 180.f;

	constexpr int32 LayerPanel = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerMarks = 2;
	constexpr int32 LayerText = 3;

	// Count tracker, in the right column.
	constexpr float ZoneX = 352.f;
	constexpr float ZoneY = 146.f;
	constexpr float ZoneW = 104.f;
	constexpr float ZoneH = 132.f;
	constexpr float LightsX = 490.f;     // the B / S / O labels; lights to their right
	constexpr float LightStep = 32.f;
	constexpr float LightSize = 20.f;
	constexpr float LastPitchY = 330.f;
	constexpr float NoteY = 358.f;

	enum EMid { MidPanel, MidEdge, MidDivider, MidBall, MidCalled, MidSwinging, MidFoul, MidInPlay, MidFrame, MidReplay,
		MidZone, MidLightOn, MidLightOff, MidCount };

	FQuat CylinderFacingViewer()
	{
		return FQuat(FVector::YAxisVector, UE_HALF_PI);
	}
}

const ACCPitchSequence::FPitchKind* ACCPitchSequence::KindOf(TCHAR Code)
{
	// Retrosheet's pitch codes. Shape: 0 ball, 1 called strike, 2 swinging strike, 3 foul, 4 in play / hit by pitch.
	static const TMap<TCHAR, FPitchKind> Kinds = {
		{ 'B', { TEXT("BALL"), 0, 'b' } }, { 'I', { TEXT("INTENTIONAL BALL"), 0, 'b' } },
		{ 'P', { TEXT("PITCHOUT"), 0, 'b' } }, { 'V', { TEXT("AUTOMATIC BALL"), 0, 'b' } },
		{ 'C', { TEXT("CALLED STRIKE"), 1, 's' } }, { 'A', { TEXT("AUTOMATIC STRIKE"), 1, 's' } },
		{ 'K', { TEXT("STRIKE"), 1, 's' } },
		{ 'S', { TEXT("SWINGING STRIKE"), 2, 's' } }, { 'M', { TEXT("MISSED BUNT"), 2, 's' } },
		{ 'Q', { TEXT("SWINGING ON PITCHOUT"), 2, 's' } },
		{ 'F', { TEXT("FOUL"), 3, 'f' } }, { 'R', { TEXT("FOUL ON PITCHOUT"), 3, 'f' } },
		{ 'L', { TEXT("FOUL BUNT"), 3, 's' } }, { 'T', { TEXT("FOUL TIP"), 3, 's' } },
		{ 'O', { TEXT("FOUL TIP ON BUNT"), 3, 's' } },
		{ 'X', { TEXT("IN PLAY"), 4, 'e' } }, { 'Y', { TEXT("IN PLAY ON PITCHOUT"), 4, 'e' } },
		{ 'H', { TEXT("HIT BY PITCH"), 4, 'e' } }, { 'U', { TEXT("UNKNOWN"), 4, 'n' } },
	};
	return Kinds.Find(Code);
}

ACCPitchSequence::ACCPitchSequence()
{
	Slot = ECCSlot::Card;
	TransitionStyle = ECCTransitionStyle::WipeAndSlide;
	TransitionDirection = ECCTransitionDirection::Up;
	TransitionSeconds = 0.4f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	CardPanel = MakeBox(TEXT("CardPanel"));
	TopEdge = MakeBox(TEXT("TopEdge"));
	Divider = MakeBox(TEXT("Divider"));
	ReplayPlate = MakeBox(TEXT("ReplayPlate"));
	BallMarks = MakeISM(TEXT("BallMarks"), CubeFinder.Object);
	CalledMarks = MakeISM(TEXT("CalledMarks"), CubeFinder.Object);
	SwingingMarks = MakeISM(TEXT("SwingingMarks"), CubeFinder.Object);
	FoulMarks = MakeISM(TEXT("FoulMarks"), CubeFinder.Object);
	InPlayMarks = MakeISM(TEXT("InPlayMarks"), CylinderFinder.Object);
	Frames = MakeISM(TEXT("Frames"), CubeFinder.Object);
	for (int32 i = 0; i < MaxRows; ++i)
	{
		NumberTexts.Add(MakeText(*FString::Printf(TEXT("Number%d"), i)));
		CodeTexts.Add(MakeText(*FString::Printf(TEXT("Code%d"), i)));
		WhatTexts.Add(MakeText(*FString::Printf(TEXT("What%d"), i)));
		CountTexts.Add(MakeText(*FString::Printf(TEXT("RowCount%d"), i)));
	}
	for (int32 i = 0; i < 5; ++i)
	{
		LegendTexts.Add(MakeText(*FString::Printf(TEXT("LegendText%d"), i)));
	}
	BatterText = MakeText(TEXT("Batter"));
	KickerText = MakeText(TEXT("Kicker"));
	PitcherText = MakeText(TEXT("Pitcher"));
	SituationText = MakeText(TEXT("Situation"));
	EmptyText = MakeText(TEXT("Empty"));
	MoreText = MakeText(TEXT("More"));
	ResultText = MakeText(TEXT("Result"));
	CountText = MakeText(TEXT("Count"));
	CreditText1 = MakeText(TEXT("Credit1"));
	CreditText2 = MakeText(TEXT("Credit2"));
	ReplayText = MakeText(TEXT("Replay"));
	ZoneLines = MakeISM(TEXT("ZoneLines"), CubeFinder.Object);
	LightsOn = MakeISM(TEXT("LightsOn"), CylinderFinder.Object);
	LightsOff = MakeISM(TEXT("LightsOff"), CylinderFinder.Object);
	for (const TCHAR* L : { TEXT("LightLabelB"), TEXT("LightLabelS"), TEXT("LightLabelO") })
	{
		LightLabels.Add(MakeText(L));
	}
	LastPitchText = MakeText(TEXT("LastPitch"));
	// "Source" in the name: a note about the data, drawn at credit size (15 px).
	LocationSourceNote = MakeText(TEXT("LocationSourceNote"));
}

UInstancedStaticMeshComponent* ACCPitchSequence::MakeISM(const TCHAR* Name, UStaticMesh* Mesh)
{
	UInstancedStaticMeshComponent* ISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	ISM->SetupAttachment(Content);
	ISM->SetStaticMesh(Mesh);
	ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ISM->SetGenerateOverlapEvents(false);
	ISM->SetCastShadow(false);
	ISM->bReceivesDecals = false;
	return ISM;
}

FBox2D ACCPitchSequence::GetLayoutBounds() const
{
	return FBox2D(FVector2D(0.f, -ReplayTagHeight - ReplayTagGap), FVector2D(CardWidth, CardHeight));
}

// ---------------------------------------------------------------------------
// Data

FString ACCPitchSequence::TrimNamed(const FString& In, int32 MaxLen, const TCHAR* Field, bool bAtWord) const
{
	FString Out;
	if (bAtWord ? TrimToWord(In, MaxLen, Out) : TrimToLength(In, MaxLen, Out))
	{
		UE_LOG(LogCCPitchSequence, Warning, TEXT("%s \"%s\" is %d characters; trimmed to \"%s\" (max %d)."), Field, *In, In.Len(), *Out, MaxLen);
	}
	return Out;
}

void ACCPitchSequence::UpdatePitchSequence(const FString& Batter, const FString& BatterTeam, const FString& Pitcher, const FString& PitcherTeam,
	const FString& Situation, const TArray<FString>& Pitches, const FString& Count, const FString& Result, const FString& Credit,
	int32 Outs)
{
	auto Refuse = [](const FString& Why)
	{
		UE_LOG(LogCCPitchSequence, Warning, TEXT("UpdatePitchSequence refused: %s; keeping the current card."), *Why);
	};
	const FString B = Batter.TrimStartAndEnd();
	const FString P = Pitcher.TrimStartAndEnd();
	const FString Line = Credit.TrimStartAndEnd();
	if (B.IsEmpty() || P.IsEmpty())
	{
		Refuse(B.IsEmpty() ? TEXT("Batter is empty") : TEXT("Pitcher is empty"));
		return;
	}
	if (Line.IsEmpty())
	{
		Refuse(TEXT("Credit is empty (the data's notice must appear on air)"));
		return;
	}

	// Work the count out pitch by pitch; refuse anything after the at-bat was over.
	TArray<FString> Rows;
	int32 Balls = 0, Strikes = 0;
	bool bOver = false;
	for (int32 i = 0; i < Pitches.Num(); ++i)
	{
		const FString Code = Pitches[i].TrimStartAndEnd().ToUpper();
		const FPitchKind* Kind = Code.Len() == 1 ? KindOf(Code[0]) : nullptr;
		if (!Kind)
		{
			Refuse(FString::Printf(TEXT("pitch %d \"%s\" is not a known pitch code"), i + 1, *Pitches[i]));
			return;
		}
		if (bOver)
		{
			Refuse(FString::Printf(TEXT("pitch %d comes after the at-bat was over (%d-%d)"), i + 1, Balls, Strikes));
			return;
		}
		switch (Kind->Effect)
		{
		case 'b': ++Balls; break;
		case 's': ++Strikes; break;
		case 'f': Strikes += Strikes < 2 ? 1 : 0; break;
		case 'e': bOver = true; break;
		default: break;
		}
		bOver |= Balls >= 4 || Strikes >= 3;
		Rows.Add(FString::Printf(TEXT("%d|%s|%s|%d-%d"), i + 1, *Code, Kind->What, Balls, Strikes));
	}
	if (Outs < 0 || Outs > 2)
	{
		Refuse(FString::Printf(TEXT("Outs %d isn't 0-2 (outs when the at-bat began)"), Outs));
		return;
	}
	const FString Worked = FString::Printf(TEXT("%d-%d"), Balls, Strikes);
	if (Count.TrimStartAndEnd() != Worked)
	{
		Refuse(FString::Printf(TEXT("Count \"%s\" doesn't match the pitches (they make %s)"), *Count, *Worked));
		return;
	}

	BatterValue = TrimNamed(B, MaxNameLength, TEXT("Batter"), true);
	PitcherValue = TrimNamed(P, MaxNameLength, TEXT("Pitcher"), true);
	LatestBatterTeam = BatterTeam.TrimStartAndEnd().Left(4);
	LatestPitcherTeam = PitcherTeam.TrimStartAndEnd().Left(4);
	LatestSituation = TrimNamed(Situation.TrimStartAndEnd(), MaxSituationLength, TEXT("Situation"), false);
	ResultValue = TrimNamed(Result.TrimStartAndEnd(), MaxResultLength, TEXT("Result"), false);
	LatestCredit = TrimNamed(Line, MaxCreditLength, TEXT("Credit"), false);
	LatestCount = Worked;
	LatestOuts = Outs;
	LatestRows = MoveTemp(Rows);
	PitchesValue = LatestRows.Num();

	if (bDataDelayed)
	{
		UE_LOG(LogCCPitchSequence, Log, TEXT("UpdatePitchSequence received while data is delayed: holding the shown card until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}
	RefreshContent();
}

void ACCPitchSequence::CommitLatestToShown()
{
	ShownBatter = BatterValue;
	ShownBatterTeam = LatestBatterTeam;
	ShownPitcher = PitcherValue + TEXT("|") + LatestPitcherTeam;
	ShownSituation = LatestSituation;
	ShownPitches = LatestRows;
	ShownCount = LatestCount;
	ShownOuts = LatestOuts;
	ShownResult = ResultValue;
	ShownCredit = LatestCredit;
	ShownShapes.Reset();
	for (const FString& Row : ShownPitches)
	{
		TArray<FString> Parts;
		Row.ParseIntoArray(Parts, TEXT("|"), false);
		const FPitchKind* Kind = Parts.Num() == 4 && Parts[1].Len() == 1 ? KindOf(Parts[1][0]) : nullptr;
		ShownShapes.Add(Kind ? Kind->Shape : 4);
	}
	bHasShown = true;
}

// ---------------------------------------------------------------------------
// Look and layout

void ACCPitchSequence::ApplyLook()
{
	using namespace CCPitchSequence;
	const FCCPalette& Pal = Palette();
	MIDs.SetNum(MidCount);
	ApplyShapeColor(CardPanel, MIDs[MidPanel], Pal.Panel);
	ApplyShapeColor(TopEdge, MIDs[MidEdge], bDataDelayed ? Pal.Delayed : Pal.Edge);
	ApplyShapeColor(Divider, MIDs[MidDivider], Pal.Edge);
	ApplyShapeColor(BallMarks, MIDs[MidBall], Pal.TextDim);
	ApplyShapeColor(CalledMarks, MIDs[MidCalled], Pal.Text);
	ApplyShapeColor(SwingingMarks, MIDs[MidSwinging], Pal.Text);
	ApplyShapeColor(FoulMarks, MIDs[MidFoul], Pal.Text);
	ApplyShapeColor(InPlayMarks, MIDs[MidInPlay], Pal.Accent);
	ApplyShapeColor(Frames, MIDs[MidFrame], Pal.Accent);
	ApplyShapeColor(ReplayPlate, MIDs[MidReplay], Pal.PanelDeep);
	ApplyShapeColor(ZoneLines, MIDs[MidZone], Pal.TextDim);
	ApplyShapeColor(LightsOn, MIDs[MidLightOn], Pal.Text);
	ApplyShapeColor(LightsOff, MIDs[MidLightOff], Pal.Edge);
	for (UTextRenderComponent* T : LightLabels) { ApplyTextStyle(T, Pal.TextDim); }
	ApplyTextStyle(LastPitchText, Pal.Text);
	ApplyTextStyle(LocationSourceNote, Pal.TextDim);
	LastPitchText->SetHorizSpacingAdjust(1.f);

	for (UTextRenderComponent* T : NumberTexts) { ApplyTextStyle(T, Pal.TextDim); }
	for (UTextRenderComponent* T : CodeTexts) { ApplyTextStyle(T, Pal.Text); }
	for (UTextRenderComponent* T : WhatTexts) { ApplyTextStyle(T, Pal.Text); T->SetHorizSpacingAdjust(1.f); }
	for (UTextRenderComponent* T : CountTexts) { ApplyTextStyle(T, Pal.Text); }
	for (UTextRenderComponent* T : LegendTexts) { ApplyTextStyle(T, Pal.TextDim); T->SetHorizSpacingAdjust(1.f); }
	ApplyTextStyle(BatterText, Pal.Text);
	ApplyTextStyle(KickerText, bDataDelayed ? Pal.Delayed : Pal.TextDim);
	ApplyTextStyle(PitcherText, Pal.TextDim);
	ApplyTextStyle(SituationText, Pal.TextDim);
	ApplyTextStyle(EmptyText, Pal.TextDim);
	ApplyTextStyle(MoreText, Pal.TextDim);
	ApplyTextStyle(ResultText, Pal.AccentInk);
	ApplyTextStyle(CountText, Pal.Text);
	ApplyTextStyle(CreditText1, Pal.TextDim);
	ApplyTextStyle(CreditText2, Pal.TextDim);
	ApplyTextStyle(ReplayText, Pal.Text);
	BatterText->SetHorizSpacingAdjust(1.f);
	KickerText->SetHorizSpacingAdjust(2.f);
	PitcherText->SetHorizSpacingAdjust(1.5f);
	SituationText->SetHorizSpacingAdjust(1.f);
	ResultText->SetHorizSpacingAdjust(1.5f);
	ReplayText->SetHorizSpacingAdjust(3.f);
}

void ACCPitchSequence::RefreshContent()
{
	BatterText->SetText(FText::FromString(ShownBatter.ToUpper()));
	KickerText->SetText(FText::FromString(bDataDelayed ? DelayedText
		: (ShownBatterTeam.IsEmpty() ? FString(TEXT("AT BAT")) : ShownBatterTeam + TEXT("  AT BAT"))));
	FString PName, PTeam;
	ShownPitcher.Split(TEXT("|"), &PName, &PTeam);
	PitcherText->SetText(FText::FromString(PName.IsEmpty() ? FString() : FString::Printf(TEXT("VS %s%s%s"), *PName.ToUpper(), PTeam.IsEmpty() ? TEXT("") : TEXT("  "), *PTeam)));
	SituationText->SetText(FText::FromString(ShownSituation));
	for (int32 i = 0; i < MaxRows; ++i)
	{
		TArray<FString> Parts;
		if (i < ShownPitches.Num())
		{
			ShownPitches[i].ParseIntoArray(Parts, TEXT("|"), false);
		}
		const bool bRow = Parts.Num() == 4;
		NumberTexts[i]->SetText(FText::FromString(bRow ? Parts[0] : FString()));
		CodeTexts[i]->SetText(FText::FromString(bRow ? Parts[1] : FString()));
		WhatTexts[i]->SetText(FText::FromString(bRow ? Parts[2] : FString()));
		CountTexts[i]->SetText(FText::FromString(bRow ? Parts[3] : FString()));
	}
	RowsNotDrawn = FMath::Max(0, ShownPitches.Num() - MaxRows);
	MoreText->SetText(FText::FromString(RowsNotDrawn > 0 ? FString::Printf(TEXT("+%d MORE"), RowsNotDrawn) : FString()));
	EmptyText->SetText(FText::FromString(bHasShown && ShownPitches.Num() == 0 ? TEXT("NO PITCHES YET") : TEXT("")));
	ResultText->SetText(FText::FromString(ShownResult));
	CountText->SetText(FText::FromString(ShownCount.IsEmpty() ? FString() : TEXT("COUNT ") + ShownCount));
	static const TCHAR* LegendLabels[] = { TEXT("BALL"), TEXT("CALLED STRIKE"), TEXT("SWINGING"), TEXT("FOUL"), TEXT("IN PLAY / HBP") };
	for (int32 i = 0; i < 5; ++i) { LegendTexts[i]->SetText(FText::FromString(LegendLabels[i])); }

	// The notice on two lines, split at the space nearest the middle.
	FString L1 = ShownCredit, L2;
	if (ShownCredit.Len() > 90)
	{
		const int32 Mid = ShownCredit.Len() / 2;
		int32 Best = INDEX_NONE;
		for (int32 i = 0; i < ShownCredit.Len(); ++i)
		{
			if (ShownCredit[i] == ' ' && (Best == INDEX_NONE || FMath::Abs(i - Mid) < FMath::Abs(Best - Mid)))
			{
				Best = i;
			}
		}
		if (Best != INDEX_NONE)
		{
			L1 = ShownCredit.Left(Best);
			L2 = ShownCredit.Mid(Best + 1);
		}
	}
	CreditText1->SetText(FText::FromString(L1));
	CreditText2->SetText(FText::FromString(L2));
	ReplayText->SetText(FText::FromString(ReplayTagText));
	const bool bTracker = bHasShown && ShownPitches.Num() <= RowsPerColumn;
	static const TCHAR* LightNames[] = { TEXT("B"), TEXT("S"), TEXT("O") };
	for (int32 i = 0; i < 3; ++i) { LightLabels[i]->SetText(FText::FromString(bTracker ? LightNames[i] : TEXT(""))); }
	FString LastWhat;
	if (ShownPitches.Num() > 0)
	{
		TArray<FString> Parts;
		ShownPitches.Last().ParseIntoArray(Parts, TEXT("|"), false);
		LastWhat = Parts.Num() == 4 ? Parts[2] : FString();
	}
	LastPitchText->SetText(FText::FromString(bTracker ? (LastWhat.IsEmpty() ? FString(TEXT("FIRST PITCH TO COME")) : TEXT("LAST: ") + LastWhat) : FString()));
	LocationSourceNote->SetText(FText::FromString(bTracker ? TEXT("Pitch locations not in the data.") : TEXT("")));
	ApplyLook();
	ApplyLayout();
}

void ACCPitchSequence::PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size, EHorizTextAligment Align) const
{
	PlaceText(Text, X, Y, Size, CCPitchSequence::LayerText);
	Text->SetHorizontalAlignment(Align);
	Text->SetVisibility(IsShowing() && !Text->Text.IsEmpty());
}

void ACCPitchSequence::AddSquare(UInstancedStaticMeshComponent* ISM, float CX, float CY, float Side, float AngleDeg) const
{
	const FQuat Rotation(FVector::XAxisVector, FMath::DegreesToRadians(AngleDeg));
	ISM->AddInstance(FTransform(Rotation, ToLocal(CX, CY, CCPitchSequence::LayerMarks), FVector(0.5f, Side, Side) / CCPitchSequence::CubeSize));
}

void ACCPitchSequence::AddSegment(UInstancedStaticMeshComponent* ISM, float X0, float Y0, float X1, float Y1, float Width) const
{
	const FVector A = ToLocal(X0, Y0, CCPitchSequence::LayerMarks);
	const FVector B = ToLocal(X1, Y1, CCPitchSequence::LayerMarks);
	const FVector D = B - A;
	const float Length = FMath::Sqrt(D.Y * D.Y + D.Z * D.Z);
	if (Length <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	const FQuat Rotation(FVector::XAxisVector, FMath::Atan2(D.Z, D.Y));
	ISM->AddInstance(FTransform(Rotation, (A + B) * 0.5f, FVector(0.5f, Length + Width * 0.5f, Width) / CCPitchSequence::CubeSize));
}

void ACCPitchSequence::AddFrame(float X, float Y, float W, float H, float Width) const
{
	const float L = X + Width * 0.5f, R = X + W - Width * 0.5f, T = Y + Width * 0.5f, Bm = Y + H - Width * 0.5f;
	AddSegment(Frames, L, T, R, T, Width);
	AddSegment(Frames, R, T, R, Bm, Width);
	AddSegment(Frames, R, Bm, L, Bm, Width);
	AddSegment(Frames, L, Bm, L, T, Width);
}

void ACCPitchSequence::AddMarker(int32 Shape, float CX, float CY) const
{
	const float S = MarkerSize;
	const float H = S * 0.5f;
	switch (Shape)
	{
	case 0: // ball: open square
		AddSegment(BallMarks, CX - H + 1.f, CY - H + 1.f, CX + H - 1.f, CY - H + 1.f, 2.f);
		AddSegment(BallMarks, CX + H - 1.f, CY - H + 1.f, CX + H - 1.f, CY + H - 1.f, 2.f);
		AddSegment(BallMarks, CX + H - 1.f, CY + H - 1.f, CX - H + 1.f, CY + H - 1.f, 2.f);
		AddSegment(BallMarks, CX - H + 1.f, CY + H - 1.f, CX - H + 1.f, CY - H + 1.f, 2.f);
		break;
	case 1: // called strike: filled square
		AddSquare(CalledMarks, CX, CY, S * 0.85f, 0.f);
		break;
	case 2: // swinging strike: filled diamond
		AddSquare(SwingingMarks, CX, CY, S * 0.78f, 45.f);
		break;
	case 3: // foul: a cross
		AddSegment(FoulMarks, CX - H + 1.f, CY - H + 1.f, CX + H - 1.f, CY + H - 1.f, 3.f);
		AddSegment(FoulMarks, CX - H + 1.f, CY + H - 1.f, CX + H - 1.f, CY - H + 1.f, 3.f);
		break;
	default: // in play / hit by pitch: accent disc
		InPlayMarks->AddInstance(FTransform(CCPitchSequence::CylinderFacingViewer(), ToLocal(CX, CY, CCPitchSequence::LayerMarks),
			FVector(S, S, 0.5f) / CCPitchSequence::CubeSize));
		break;
	}
}

void ACCPitchSequence::ApplyLayout()
{
	using namespace CCPitchSequence;
	const float W = CardWidth;
	const float H = CardHeight;
	const bool bShow = IsShowing();

	PlaceBox(CardPanel, 0.f, 0.f, W, H, LayerPanel);
	PlaceBox(TopEdge, 0.f, 0.f, W, EdgeHeight, LayerBlocks);
	PlaceBox(Divider, Pad, DividerY, W - 2.f * Pad, 2.f, LayerBlocks);

	BatterText->SetWorldSize(30.f);
	FitTextWidth(BatterText, W * 0.62f);
	PlaceLabel(BatterText, Pad, BatterY, 30.f, EHTA_Left);
	KickerText->SetWorldSize(18.f);
	FitTextWidth(KickerText, W * 0.32f);
	PlaceLabel(KickerText, W - Pad, BatterY, 18.f, EHTA_Right);
	PitcherText->SetWorldSize(18.f);
	FitTextWidth(PitcherText, W - 2.f * Pad);
	PlaceLabel(PitcherText, Pad, PitcherY, 18.f, EHTA_Left);
	SituationText->SetWorldSize(18.f);
	FitTextWidth(SituationText, W - 2.f * Pad);
	PlaceLabel(SituationText, Pad, SituationY, 18.f, EHTA_Left);

	for (UInstancedStaticMeshComponent* ISM : { BallMarks.Get(), CalledMarks.Get(), SwingingMarks.Get(), FoulMarks.Get(), InPlayMarks.Get(), Frames.Get(),
		ZoneLines.Get(), LightsOn.Get(), LightsOff.Get() })
	{
		ISM->ClearInstances();
		ISM->SetVisibility(bShow);
	}

	// Rows: eight per column, a second column past eight.
	const float ColW = (W - 2.f * Pad) * 0.5f;
	int32 Drawn[5] = {};
	const int32 Rows = FMath::Min(ShownPitches.Num(), MaxRows);
	for (int32 i = 0; i < MaxRows; ++i)
	{
		const int32 Col = i / RowsPerColumn;
		const float X = Pad + Col * (ColW + 8.f);
		const float Y = FirstRowY + (i % RowsPerColumn) * RowStep;
		PlaceLabel(NumberTexts[i], X + 18.f, Y, 18.f, EHTA_Right);
		PlaceLabel(CodeTexts[i], X + 54.f, Y, 18.f, EHTA_Left);
		WhatTexts[i]->SetWorldSize(18.f);
		FitTextWidth(WhatTexts[i], ColW - 130.f);
		PlaceLabel(WhatTexts[i], X + 74.f, Y, 18.f, EHTA_Left);
		PlaceLabel(CountTexts[i], X + ColW - 8.f, Y, 18.f, EHTA_Right);
		if (i < Rows)
		{
			if (bShow)
			{
				AddMarker(ShownShapes.IsValidIndex(i) ? ShownShapes[i] : 4, X + 36.f, Y);
				if (i == Rows - 1)
				{
					AddFrame(X - 4.f, Y - RowStep * 0.5f + 1.f, ColW, RowStep - 2.f, 2.f);
				}
			}
			++Drawn[ShownShapes.IsValidIndex(i) ? ShownShapes[i] : 4];
		}
	}
	PlaceTracker(bShow);
	PlaceLabel(EmptyText, Pad, FirstRowY, 18.f, EHTA_Left);
	PlaceLabel(MoreText, W - Pad, FirstRowY + RowsPerColumn * RowStep, 18.f, EHTA_Right);

	ResultText->SetWorldSize(22.f);
	FitTextWidth(ResultText, W * 0.66f);
	PlaceLabel(ResultText, Pad, ResultY, 22.f, EHTA_Left);
	PlaceLabel(CountText, W - Pad, ResultY, 20.f, EHTA_Right);

	// Legend: the same shapes as the rows.
	static const float LegendX[] = { 0.f, 84.f, 236.f, 352.f, 430.f };
	for (int32 i = 0; i < 5; ++i)
	{
		if (bShow)
		{
			AddMarker(i, Pad + LegendX[i] + 8.f, LegendY);
		}
		PlaceLabel(LegendTexts[i], Pad + LegendX[i] + 22.f, LegendY, 18.f, EHTA_Left);
	}

	for (UTextRenderComponent* C : { CreditText1.Get(), CreditText2.Get() })
	{
		C->SetWorldSize(15.f);
		FitTextWidth(C, W - 2.f * Pad);
	}
	PlaceLabel(CreditText1, Pad, Credit1Y, 15.f, EHTA_Left);
	PlaceLabel(CreditText2, Pad, Credit2Y, 15.f, EHTA_Left);

	// REPLAY tag above the card's top-right corner: always drawn with the card.
	const float TagX = W - TagWidth;
	const float TagY = -ReplayTagHeight - ReplayTagGap;
	PlaceBox(ReplayPlate, TagX, TagY, TagWidth, ReplayTagHeight, LayerBlocks);
	if (bShow)
	{
		AddFrame(TagX, TagY, TagWidth, ReplayTagHeight, 2.f);
	}
	ReplayText->SetWorldSize(22.f);
	FitTextWidth(ReplayText, TagWidth - 30.f);
	PlaceLabel(ReplayText, TagX + TagWidth * 0.5f, TagY + ReplayTagHeight * 0.5f, 22.f, EHTA_Center);

	MarkersBall = Drawn[0];
	MarkersCalled = Drawn[1];
	MarkersSwinging = Drawn[2];
	MarkersFoul = Drawn[3];
	MarkersInPlay = Drawn[4];
}

void ACCPitchSequence::PlaceTracker(bool bShow)
{
	using namespace CCPitchSequence;
	const bool bTracker = bHasShown && ShownPitches.Num() <= RowsPerColumn;
	ZoneMarks = 0;   // nothing is ever drawn inside the zone
	if (!bTracker)
	{
		ShownTracker.Reset();
		for (UTextRenderComponent* T : LightLabels) { PlaceLabel(T, LightsX, ZoneY, 18.f, EHTA_Left); }
		PlaceLabel(LastPitchText, ZoneX, LastPitchY, 18.f, EHTA_Left);
		PlaceLabel(LocationSourceNote, ZoneX, NoteY, 15.f, EHTA_Left);
		return;
	}
	int32 Balls = 0, Strikes = 0;
	{
		FString BS, SS;
		if (ShownCount.Split(TEXT("-"), &BS, &SS))
		{
			Balls = FMath::Clamp(FCString::Atoi(*BS), 0, 3);   // ball four and strike three end the at-bat: the result says so
			Strikes = FMath::Clamp(FCString::Atoi(*SS), 0, 2);
		}
	}
	const int32 On[3] = { Balls, Strikes, ShownOuts };
	const int32 Of[3] = { 3, 2, 2 };
	if (bShow)
	{
		// The zone: an outline only, and a plate under it.
		const float L = ZoneX, R = ZoneX + ZoneW, T = ZoneY, B = ZoneY + ZoneH, Wd = 2.f;
		AddSegment(ZoneLines, L, T, R, T, Wd);
		AddSegment(ZoneLines, R, T, R, B, Wd);
		AddSegment(ZoneLines, R, B, L, B, Wd);
		AddSegment(ZoneLines, L, B, L, T, Wd);
		const float PlateY = B + 14.f, PL = L + ZoneW * 0.2f, PR = R - ZoneW * 0.2f, PM = (L + R) * 0.5f;
		AddSegment(ZoneLines, PL, PlateY, PR, PlateY, Wd);
		AddSegment(ZoneLines, PR, PlateY, PR, PlateY + 6.f, Wd);
		AddSegment(ZoneLines, PL, PlateY, PL, PlateY + 6.f, Wd);
		AddSegment(ZoneLines, PR, PlateY + 6.f, PM, PlateY + 14.f, Wd);
		AddSegment(ZoneLines, PL, PlateY + 6.f, PM, PlateY + 14.f, Wd);
		for (int32 Row = 0; Row < 3; ++Row)
		{
			const float Y = ZoneY + 20.f + Row * LightStep;
			for (int32 k = 0; k < Of[Row]; ++k)
			{
				UInstancedStaticMeshComponent* ISM = k < On[Row] ? LightsOn.Get() : LightsOff.Get();
				ISM->AddInstance(FTransform(CylinderFacingViewer(), ToLocal(LightsX + 34.f + k * 28.f, Y, LayerMarks),
					FVector(LightSize, LightSize, 0.5f) / CubeSize));
			}
		}
	}
	for (int32 Row = 0; Row < 3; ++Row)
	{
		PlaceLabel(LightLabels[Row], LightsX, ZoneY + 20.f + Row * LightStep, 18.f, EHTA_Left);
	}
	LastPitchText->SetWorldSize(18.f);
	FitTextWidth(LastPitchText, CardWidth - Pad - ZoneX);
	PlaceLabel(LastPitchText, ZoneX, LastPitchY, 18.f, EHTA_Left);
	LocationSourceNote->SetWorldSize(15.f);
	FitTextWidth(LocationSourceNote, CardWidth - Pad - ZoneX);
	PlaceLabel(LocationSourceNote, ZoneX, NoteY, 15.f, EHTA_Left);
	FString Last = LastPitchText->Text.ToString();
	Last.RemoveFromStart(TEXT("LAST: "));
	ShownTracker = FString::Printf(TEXT("B%d S%d O%d|%s"), Balls, Strikes, ShownOuts, *Last);
}
