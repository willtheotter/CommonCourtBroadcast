#include "CCPassChart.h"

#include "CCGraphicsSettings.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCPassChart, Log, All);

namespace CCPassChart
{
	constexpr float CubeSize = 100.f;
	constexpr float Pad = 24.f;
	constexpr float EdgeHeight = 2.f;
	constexpr float GridX0 = 104.f;
	constexpr float HeadY = 44.f;
	constexpr float ColumnHeadY = 98.f;
	constexpr float RowHeight = 108.f;
	constexpr float ZoneGap = 4.f;
	constexpr float FirstRowTop = 116.f;     // rows 20+, 10-19, 0-9 from here
	constexpr float ScrimmageY = 446.f;      // line of scrimmage, between 0-9 and behind
	constexpr float BehindRowTop = 452.f;
	constexpr float LegendY = 592.f;
	constexpr float NoteY = 620.f;
	constexpr float TotalsY = 664.f;
	constexpr float CreditY = 712.f;
	constexpr float MarkerStep = 17.f;
	constexpr int32 MarkersPerRow = 8;
	constexpr float TagWidth = 180.f;

	constexpr int32 LayerPanel = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerMarks = 2;
	constexpr int32 LayerText = 3;

	enum EMid { MidPanel, MidEdge, MidLine, MidZone, MidComplete, MidIncomplete, MidTD, MidINT, MidFrame, MidReplay, MidCount };
}

ACCPassChart::ACCPassChart()
{
	Slot = ECCSlot::Card;
	TransitionStyle = ECCTransitionStyle::WipeAndSlide;
	TransitionDirection = ECCTransitionDirection::Up;
	TransitionSeconds = 0.4f;

	CardPanel = MakeBox(TEXT("CardPanel"));
	TopEdge = MakeBox(TEXT("TopEdge"));
	ScrimmageLine = MakeBox(TEXT("ScrimmageLine"));
	ReplayPlate = MakeBox(TEXT("ReplayPlate"));
	for (int32 i = 0; i < NumZones; ++i)
	{
		ZoneBoxes.Add(MakeBox(*FString::Printf(TEXT("Zone%d"), i)));
		ZoneCountTexts.Add(MakeText(*FString::Printf(TEXT("ZoneCount%d"), i)));
		ZoneYardsTexts.Add(MakeText(*FString::Printf(TEXT("ZoneYards%d"), i)));
	}
	for (int32 i = 0; i < NumBands; ++i)
	{
		BandTexts.Add(MakeText(*FString::Printf(TEXT("Band%d"), i)));
	}
	for (int32 i = 0; i < NumDirections; ++i)
	{
		DirectionTexts.Add(MakeText(*FString::Printf(TEXT("Direction%d"), i)));
	}
	for (int32 i = 0; i < 4; ++i)
	{
		LegendTexts.Add(MakeText(*FString::Printf(TEXT("LegendText%d"), i)));
	}

	CompleteMarks = MakeISM(TEXT("CompleteMarks"));
	IncompleteMarks = MakeISM(TEXT("IncompleteMarks"));
	TDMarks = MakeISM(TEXT("TDMarks"));
	INTMarks = MakeISM(TEXT("INTMarks"));
	Frames = MakeISM(TEXT("Frames"));

	PasserText = MakeText(TEXT("Passer"));
	KickerText = MakeText(TEXT("Kicker"));
	AirYardsText = MakeText(TEXT("AirYards"));
	ScrimmageText = MakeText(TEXT("Scrimmage"));
	NoteText = MakeText(TEXT("Note"));
	TotalsText = MakeText(TEXT("Totals"));
	NoLocationText = MakeText(TEXT("NoLocation"));
	CreditText = MakeText(TEXT("Credit"));
	ReplayText = MakeText(TEXT("Replay"));
}

UInstancedStaticMeshComponent* ACCPassChart::MakeISM(const TCHAR* Name)
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	UInstancedStaticMeshComponent* ISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	ISM->SetupAttachment(Content);
	ISM->SetStaticMesh(CubeFinder.Object);
	ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ISM->SetGenerateOverlapEvents(false);
	ISM->SetCastShadow(false);
	ISM->bReceivesDecals = false;
	return ISM;
}

FBox2D ACCPassChart::GetLayoutBounds() const
{
	return FBox2D(FVector2D(0.f, -ReplayTagHeight - ReplayTagGap), FVector2D(CardWidth, CardHeight));
}

// ---------------------------------------------------------------------------
// Data

const TCHAR* ACCPassChart::BandName(int32 Band)
{
	static const TCHAR* Names[] = { TEXT("behind"), TEXT("0-9"), TEXT("10-19"), TEXT("20+") };
	return Names[FMath::Clamp(Band, 0, NumBands - 1)];
}

const TCHAR* ACCPassChart::DirectionName(int32 Direction)
{
	static const TCHAR* Names[] = { TEXT("left"), TEXT("middle"), TEXT("right") };
	return Names[FMath::Clamp(Direction, 0, NumDirections - 1)];
}

bool ACCPassChart::ParseWhole(const FString& In, int32& Out)
{
	const FString S = In.TrimStartAndEnd();
	const int32 Start = S.StartsWith(TEXT("-")) ? 1 : 0;
	if (S.Len() <= Start || S.Len() > Start + 4)
	{
		return false;
	}
	for (int32 i = Start; i < S.Len(); ++i)
	{
		if (!FChar::IsDigit(S[i]))
		{
			return false;
		}
	}
	Out = FCString::Atoi(*S);
	return true;
}

bool ACCPassChart::ParseAttempt(const FString& In, int32 Index, FCCPassAttempt& Out, bool bLog) const
{
	TArray<FString> Parts;
	In.ParseIntoArray(Parts, TEXT("|"), /*CullEmpty*/ false);
	auto Drop = [&](const TCHAR* Why)
	{
		if (bLog)
		{
			UE_LOG(LogCCPassChart, Warning, TEXT("Attempt %d \"%s\" %s; dropped."), Index + 1, *In, Why);
		}
		return false;
	};
	if (Parts.Num() != 5)
	{
		return Drop(TEXT("is not air|direction|result|yards|seq"));
	}
	const FString Air = Parts[0].TrimStartAndEnd();
	const FString Dir = Parts[1].TrimStartAndEnd().ToLower();
	const FString Result = Parts[2].TrimStartAndEnd().ToUpper();
	if (Air.IsEmpty() != Dir.IsEmpty())
	{
		return Drop(TEXT("has air yards or a direction but not both"));
	}
	Out.bHasLocation = !Air.IsEmpty();
	if (Out.bHasLocation)
	{
		int32 AirYards = 0;
		if (!ParseWhole(Air, AirYards))
		{
			return Drop(TEXT("has air yards that aren't a whole number"));
		}
		Out.Band = AirYards < 0 ? 0 : AirYards < 10 ? 1 : AirYards < 20 ? 2 : 3;
		if (Dir == TEXT("left")) { Out.Direction = 0; }
		else if (Dir == TEXT("middle")) { Out.Direction = 1; }
		else if (Dir == TEXT("right")) { Out.Direction = 2; }
		else { return Drop(TEXT("has a direction that isn't left, middle or right")); }
	}
	if (Result.Len() != 1 || FString(TEXT("CTIX")).Find(Result) == INDEX_NONE)
	{
		return Drop(TEXT("has a result that isn't C, T, I or X"));
	}
	Out.Result = Result[0];
	if (!ParseWhole(Parts[3], Out.Yards) || (!Out.IsComplete() && Out.Yards != 0))
	{
		return Drop(TEXT("has yards that aren't a whole number (0 unless complete)"));
	}
	if (!ParseWhole(Parts[4], Out.Seq) || Out.Seq <= 0)
	{
		return Drop(TEXT("has no seq above 0"));
	}
	return true;
}

void ACCPassChart::UpdatePassChart(const FString& Passer, const FString& Team, const TArray<FString>& Attempts, int32 Latest,
	const FString& CmpAtt, int32 Yards, int32 TD, int32 INT, const FString& Credit)
{
	auto Refuse = [](const FString& Why)
	{
		UE_LOG(LogCCPassChart, Warning, TEXT("UpdatePassChart refused: %s; keeping the current chart."), *Why);
	};
	const FString Name = Passer.TrimStartAndEnd();
	const FString Line = Credit.TrimStartAndEnd();
	if (Name.IsEmpty())
	{
		Refuse(TEXT("Passer is empty"));
		return;
	}
	if (Line.IsEmpty())
	{
		Refuse(TEXT("Credit is empty (the data's licence needs it on air)"));
		return;
	}
	FString CmpS, AttS;
	int32 OfficialCmp = 0, OfficialAtt = 0;
	if (!CmpAtt.TrimStartAndEnd().Split(TEXT("-"), &CmpS, &AttS) || !ParseWhole(CmpS, OfficialCmp) || !ParseWhole(AttS, OfficialAtt)
		|| OfficialCmp < 0 || OfficialCmp > OfficialAtt)
	{
		Refuse(FString::Printf(TEXT("CmpAtt \"%s\" is not completions-attempts"), *CmpAtt));
		return;
	}

	TArray<FCCPassAttempt> Parsed;
	for (int32 i = 0; i < Attempts.Num(); ++i)
	{
		FCCPassAttempt A;
		if (ParseAttempt(Attempts[i], i, A, /*bLog*/ true))
		{
			Parsed.Add(A);
		}
	}
	int32 Plotted = 0, NoLocation = 0, Cmp = 0, Yds = 0, TDs = 0, INTs = 0;
	for (const FCCPassAttempt& A : Parsed)
	{
		(A.bHasLocation ? Plotted : NoLocation)++;
		Cmp += A.IsComplete();
		Yds += A.IsComplete() ? A.Yards : 0;
		TDs += A.Result == 'T';
		INTs += A.Result == 'X';
	}
	if (Plotted + NoLocation != OfficialAtt || Cmp != OfficialCmp || Yds != Yards || TDs != TD || INTs != INT)
	{
		Refuse(FString::Printf(TEXT("attempts don't add up to the official totals: plotted %d + no location %d = %d att, %d cmp, %d yds, %d TD, %d INT; official %d-%d, %d yds, %d TD, %d INT"),
			Plotted, NoLocation, Plotted + NoLocation, Cmp, Yds, TDs, INTs, OfficialCmp, OfficialAtt, Yards, TD, INT));
		return;
	}
	if (Latest != 0 && !Parsed.ContainsByPredicate([Latest](const FCCPassAttempt& A) { return A.Seq == Latest; }))
	{
		UE_LOG(LogCCPassChart, Warning, TEXT("Latest %d is not one of the attempts; no zone is outlined."), Latest);
		Latest = 0;
	}

	FString Trimmed;
	if (TrimToLength(Name, MaxPasserLength, Trimmed))
	{
		UE_LOG(LogCCPassChart, Warning, TEXT("Passer \"%s\" is %d characters; trimmed to \"%s\" (max %d)."), *Name, Name.Len(), *Trimmed, MaxPasserLength);
	}
	PasserValue = Trimmed;
	TeamValue = Team.TrimStartAndEnd().Left(4);
	if (TrimToLength(Line, MaxCreditLength, Trimmed))
	{
		UE_LOG(LogCCPassChart, Warning, TEXT("Credit is %d characters; trimmed to %d."), Line.Len(), MaxCreditLength);
	}
	CreditValue = Trimmed;
	LatestAttempts = MoveTemp(Parsed);
	LatestSeq = Latest;
	LatestTotals = FString::Printf(TEXT("%d/%d|%d|%d|%d"), OfficialCmp, OfficialAtt, Yards, TD, INT);
	AttemptsValue = LatestAttempts.Num();

	if (bDataDelayed)
	{
		UE_LOG(LogCCPassChart, Log, TEXT("UpdatePassChart received while data is delayed: holding the shown chart until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}
	RefreshContent();
}

void ACCPassChart::CommitLatestToShown()
{
	ShownPasser = PasserValue;
	ShownTeam = TeamValue;
	ShownAttempts = LatestAttempts;
	ShownLatestSeq = LatestSeq;
	ShownTotals = LatestTotals;
	ShownCredit = CreditValue;

	int32 ZoneCmp[NumZones] = {}, ZoneAtt[NumZones] = {}, ZoneYds[NumZones] = {};
	ShownNoLocation = 0;
	ShownLatestZone.Reset();
	for (const FCCPassAttempt& A : ShownAttempts)
	{
		if (!A.bHasLocation)
		{
			++ShownNoLocation;
			if (A.Seq == ShownLatestSeq) { ShownLatestZone = TEXT("no location"); }
			continue;
		}
		const int32 Z = A.Band * NumDirections + A.Direction;
		++ZoneAtt[Z];
		ZoneCmp[Z] += A.IsComplete();
		ZoneYds[Z] += A.IsComplete() ? A.Yards : 0;
		if (A.Seq == ShownLatestSeq) { ShownLatestZone = FString::Printf(TEXT("%s|%s"), BandName(A.Band), DirectionName(A.Direction)); }
	}
	ShownZones.Reset();
	for (int32 Band = NumBands - 1; Band >= 0; --Band)
	{
		for (int32 Dir = 0; Dir < NumDirections; ++Dir)
		{
			const int32 Z = Band * NumDirections + Dir;
			ShownZones.Add(FString::Printf(TEXT("%s|%s|%d/%d|%d"), BandName(Band), DirectionName(Dir), ZoneCmp[Z], ZoneAtt[Z], ZoneYds[Z]));
		}
	}
	bHasShown = true;
}

// ---------------------------------------------------------------------------
// Look and layout

void ACCPassChart::ApplyLook()
{
	using namespace CCPassChart;
	const FCCPalette& P = Palette();
	MIDs.SetNum(MidCount);
	ApplyShapeColor(CardPanel, MIDs[MidPanel], P.Panel);
	ApplyShapeColor(TopEdge, MIDs[MidEdge], bDataDelayed ? P.Delayed : P.Edge);
	ApplyShapeColor(ScrimmageLine, MIDs[MidLine], P.Text);
	for (UStaticMeshComponent* Zone : ZoneBoxes)
	{
		ApplyShapeColor(Zone, MIDs[MidZone], P.PanelAlt);
	}
	ApplyShapeColor(CompleteMarks, MIDs[MidComplete], P.Text);
	ApplyShapeColor(IncompleteMarks, MIDs[MidIncomplete], P.TextDim);
	ApplyShapeColor(TDMarks, MIDs[MidTD], P.Accent);
	ApplyShapeColor(INTMarks, MIDs[MidINT], P.Text);
	ApplyShapeColor(Frames, MIDs[MidFrame], P.Accent);
	ApplyShapeColor(ReplayPlate, MIDs[MidReplay], P.PanelDeep);

	for (UTextRenderComponent* T : ZoneCountTexts) { ApplyTextStyle(T, P.Text); }
	for (UTextRenderComponent* T : ZoneYardsTexts) { ApplyTextStyle(T, P.TextDim); }
	for (UTextRenderComponent* T : BandTexts) { ApplyTextStyle(T, P.TextDim); T->SetHorizSpacingAdjust(1.f); }
	for (UTextRenderComponent* T : DirectionTexts) { ApplyTextStyle(T, P.TextDim); T->SetHorizSpacingAdjust(2.f); }
	for (UTextRenderComponent* T : LegendTexts) { ApplyTextStyle(T, P.TextDim); T->SetHorizSpacingAdjust(1.f); }
	ApplyTextStyle(PasserText, P.Text);
	ApplyTextStyle(KickerText, bDataDelayed ? P.Delayed : P.TextDim);
	ApplyTextStyle(AirYardsText, P.TextDim);
	ApplyTextStyle(ScrimmageText, P.Text);
	ApplyTextStyle(NoteText, P.TextDim);
	ApplyTextStyle(TotalsText, P.Text);
	ApplyTextStyle(NoLocationText, P.TextDim);
	ApplyTextStyle(CreditText, P.TextDim);
	ApplyTextStyle(ReplayText, P.Text);
	PasserText->SetHorizSpacingAdjust(1.f);
	KickerText->SetHorizSpacingAdjust(2.f);
	AirYardsText->SetHorizSpacingAdjust(2.f);
	ScrimmageText->SetHorizSpacingAdjust(2.f);
	ReplayText->SetHorizSpacingAdjust(3.f);
}

void ACCPassChart::RefreshContent()
{
	PasserText->SetText(FText::FromString(ShownPasser.ToUpper()));
	KickerText->SetText(FText::FromString(bDataDelayed ? DelayedText
		: (ShownTeam.IsEmpty() ? FString(TEXT("PASS CHART")) : ShownTeam + TEXT("  PASS CHART"))));
	AirYardsText->SetText(FText::FromString(TEXT("AIR YDS")));
	ScrimmageText->SetText(FText::FromString(TEXT("LOS")));
	static const TCHAR* BandLabels[] = { TEXT("BEHIND"), TEXT("0-9"), TEXT("10-19"), TEXT("20+") };
	static const TCHAR* DirLabels[] = { TEXT("LEFT"), TEXT("MIDDLE"), TEXT("RIGHT") };
	static const TCHAR* LegendLabels[] = { TEXT("COMPLETE"), TEXT("INCOMPLETE"), TEXT("TD"), TEXT("INT") };
	for (int32 i = 0; i < NumBands; ++i) { BandTexts[i]->SetText(FText::FromString(BandLabels[i])); }
	for (int32 i = 0; i < NumDirections; ++i) { DirectionTexts[i]->SetText(FText::FromString(DirLabels[i])); }
	for (int32 i = 0; i < 4; ++i) { LegendTexts[i]->SetText(FText::FromString(LegendLabels[i])); }

	// Zone numbers come from ShownZones (rows top to bottom), so the screen and the read-back agree.
	for (int32 Row = 0; Row < ShownZones.Num() && Row < NumZones; ++Row)
	{
		TArray<FString> Parts;
		ShownZones[Row].ParseIntoArray(Parts, TEXT("|"), false);
		const int32 Band = NumBands - 1 - Row / NumDirections;
		const int32 Z = Band * NumDirections + Row % NumDirections;
		const bool bAny = Parts.Num() == 4 && !Parts[2].EndsWith(TEXT("/0"));
		ZoneCountTexts[Z]->SetText(FText::FromString(bAny ? Parts[2] : FString(TEXT("-"))));
		ZoneYardsTexts[Z]->SetText(FText::FromString(bAny ? Parts[3] + TEXT(" YDS") : FString()));
	}

	TArray<FString> Totals;
	ShownTotals.ParseIntoArray(Totals, TEXT("|"), false);
	TotalsText->SetText(FText::FromString(Totals.Num() == 4
		? FString::Printf(TEXT("CMP/ATT %s   YDS %s   TD %s   INT %s"), *Totals[0], *Totals[1], *Totals[2], *Totals[3]) : FString()));
	NoLocationText->SetText(FText::FromString(FString::Printf(TEXT("NO LOCATION %d"), ShownNoLocation)));
	NoteText->SetText(FText::FromString(LegendNote));
	CreditText->SetText(FText::FromString(ShownCredit));
	ReplayText->SetText(FText::FromString(ReplayTagText));
	ApplyLook();
	ApplyLayout();
}

void ACCPassChart::PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size, EHorizTextAligment Align) const
{
	PlaceText(Text, X, Y, Size, CCPassChart::LayerText);
	Text->SetHorizontalAlignment(Align);
	Text->SetVisibility(IsShowing() && !Text->Text.IsEmpty());
}

void ACCPassChart::AddSquare(UInstancedStaticMeshComponent* ISM, float CX, float CY, float Side, float AngleDeg) const
{
	const FQuat Rotation(FVector::XAxisVector, FMath::DegreesToRadians(AngleDeg));
	ISM->AddInstance(FTransform(Rotation, ToLocal(CX, CY, CCPassChart::LayerMarks), FVector(0.5f, Side, Side) / CCPassChart::CubeSize));
}

void ACCPassChart::AddSegment(UInstancedStaticMeshComponent* ISM, float X0, float Y0, float X1, float Y1, float Width) const
{
	const FVector A = ToLocal(X0, Y0, CCPassChart::LayerMarks);
	const FVector B = ToLocal(X1, Y1, CCPassChart::LayerMarks);
	const FVector D = B - A;
	const float Length = FMath::Sqrt(D.Y * D.Y + D.Z * D.Z);
	if (Length <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	const FQuat Rotation(FVector::XAxisVector, FMath::Atan2(D.Z, D.Y));
	ISM->AddInstance(FTransform(Rotation, (A + B) * 0.5f, FVector(0.5f, Length + Width * 0.5f, Width) / CCPassChart::CubeSize));
}

void ACCPassChart::AddFrame(float X, float Y, float W, float H, float Width) const
{
	const float L = X + Width * 0.5f, R = X + W - Width * 0.5f, T = Y + Width * 0.5f, B = Y + H - Width * 0.5f;
	AddSegment(Frames, L, T, R, T, Width);
	AddSegment(Frames, R, T, R, B, Width);
	AddSegment(Frames, R, B, L, B, Width);
	AddSegment(Frames, L, B, L, T, Width);
}

void ACCPassChart::AddMarker(TCHAR Result, float CX, float CY) const
{
	const float S = MarkerSize;
	const float H = S * 0.5f;
	switch (Result)
	{
	case 'C': // filled square
		AddSquare(CompleteMarks, CX, CY, S, 0.f);
		break;
	case 'I': // open square
		AddSegment(IncompleteMarks, CX - H + 1.f, CY - H + 1.f, CX + H - 1.f, CY - H + 1.f, 2.f);
		AddSegment(IncompleteMarks, CX + H - 1.f, CY - H + 1.f, CX + H - 1.f, CY + H - 1.f, 2.f);
		AddSegment(IncompleteMarks, CX + H - 1.f, CY + H - 1.f, CX - H + 1.f, CY + H - 1.f, 2.f);
		AddSegment(IncompleteMarks, CX - H + 1.f, CY + H - 1.f, CX - H + 1.f, CY - H + 1.f, 2.f);
		break;
	case 'T': // eight-point star: two squares, one turned 45 degrees
		AddSquare(TDMarks, CX, CY, S * 0.78f, 0.f);
		AddSquare(TDMarks, CX, CY, S * 0.78f, 45.f);
		break;
	default: // 'X': interception, a cross
		AddSegment(INTMarks, CX - H, CY - H, CX + H, CY + H, 3.f);
		AddSegment(INTMarks, CX - H, CY + H, CX + H, CY - H, 3.f);
		break;
	}
}

void ACCPassChart::ApplyLayout()
{
	using namespace CCPassChart;
	const float W = CardWidth;
	const float H = CardHeight;
	const bool bShow = IsShowing();
	const float ColW = (W - Pad - GridX0) / NumDirections;

	PlaceBox(CardPanel, 0.f, 0.f, W, H, LayerPanel);
	PlaceBox(TopEdge, 0.f, 0.f, W, EdgeHeight, LayerBlocks);

	PasserText->SetWorldSize(34.f);
	FitTextWidth(PasserText, W * 0.6f);
	PlaceLabel(PasserText, Pad, HeadY, 34.f, EHTA_Left);
	KickerText->SetWorldSize(18.f);
	FitTextWidth(KickerText, W * 0.35f);
	PlaceLabel(KickerText, W - Pad, HeadY, 18.f, EHTA_Right);

	PlaceLabel(AirYardsText, Pad, ColumnHeadY, 18.f, EHTA_Left);
	for (int32 Dir = 0; Dir < NumDirections; ++Dir)
	{
		PlaceLabel(DirectionTexts[Dir], GridX0 + ColW * (Dir + 0.5f), ColumnHeadY, 18.f, EHTA_Center);
	}

	for (UInstancedStaticMeshComponent* ISM : { CompleteMarks.Get(), IncompleteMarks.Get(), TDMarks.Get(), INTMarks.Get(), Frames.Get() })
	{
		ISM->ClearInstances();
		ISM->SetVisibility(bShow);
	}
	int32 Drawn[4] = {}; // C, I, T, X
	int32 NotDrawn = 0;

	for (int32 Band = 0; Band < NumBands; ++Band)
	{
		const float RowTop = Band == 0 ? BehindRowTop : FirstRowTop + (NumBands - 1 - Band) * RowHeight;
		PlaceLabel(BandTexts[Band], Pad, RowTop + RowHeight * 0.5f - ZoneGap * 0.5f, 18.f, EHTA_Left);
		for (int32 Dir = 0; Dir < NumDirections; ++Dir)
		{
			const int32 Z = Band * NumDirections + Dir;
			const float X = GridX0 + ColW * Dir + ZoneGap * 0.5f;
			const float Y = RowTop;
			const float ZW = ColW - ZoneGap;
			const float ZH = RowHeight - ZoneGap;
			const float CX = X + ZW * 0.5f;
			PlaceBox(ZoneBoxes[Z], X, Y, ZW, ZH, LayerBlocks);
			PlaceLabel(ZoneCountTexts[Z], CX, Y + 28.f, 30.f, EHTA_Center);
			PlaceLabel(ZoneYardsTexts[Z], CX, Y + 56.f, 18.f, EHTA_Center);

			// Counted whether or not the chart is showing, so the read-backs work off air too.
			int32 N = 0;
			bool bLatestHere = false;
			for (const FCCPassAttempt& A : ShownAttempts)
			{
				if (!A.bHasLocation || A.Band != Band || A.Direction != Dir)
				{
					continue;
				}
				bLatestHere |= A.Seq == ShownLatestSeq;
				if (N >= MarkersPerZone)
				{
					++NotDrawn;
					continue;
				}
				const int32 Row = N / MarkersPerRow;
				const int32 Col = N % MarkersPerRow;
				const float Left = CX - (MarkersPerRow - 1) * MarkerStep * 0.5f;
				if (bShow)
				{
					AddMarker(A.Result, Left + Col * MarkerStep, Y + 77.f + Row * MarkerStep);
				}
				++Drawn[A.Result == 'C' ? 0 : A.Result == 'I' ? 1 : A.Result == 'T' ? 2 : 3];
				++N;
			}
			if (bShow && bLatestHere && ShownLatestSeq != 0)
			{
				AddFrame(X, Y, ZW, ZH, 3.f);
			}
		}
	}

	// Line of scrimmage, between 0-9 and behind.
	PlaceBox(ScrimmageLine, GridX0, ScrimmageY - 1.5f, W - Pad - GridX0, 3.f, LayerMarks);
	PlaceLabel(ScrimmageText, Pad, ScrimmageY, 18.f, EHTA_Left);

	// Legend: the same shapes as on the field.
	static const float LegendX[] = { 0.f, 130.f, 290.f, 360.f };
	static const TCHAR LegendKind[] = { 'C', 'I', 'T', 'X' };
	for (int32 i = 0; i < 4; ++i)
	{
		if (bShow)
		{
			AddMarker(LegendKind[i], Pad + LegendX[i] + MarkerSize * 0.5f, LegendY);
		}
		PlaceLabel(LegendTexts[i], Pad + LegendX[i] + MarkerSize + 8.f, LegendY, 18.f, EHTA_Left);
	}
	PlaceLabel(NoteText, Pad, NoteY, 18.f, EHTA_Left);

	TotalsText->SetWorldSize(24.f);
	FitTextWidth(TotalsText, W * 0.68f);
	PlaceLabel(TotalsText, Pad, TotalsY, 24.f, EHTA_Left);
	PlaceLabel(NoLocationText, W - Pad, TotalsY, 18.f, EHTA_Right);
	CreditText->SetWorldSize(15.f);
	FitTextWidth(CreditText, W - 2.f * Pad);
	PlaceLabel(CreditText, Pad, CreditY, 15.f, EHTA_Left);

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

	MarkersComplete = Drawn[0];
	MarkersIncomplete = Drawn[1];
	MarkersTD = Drawn[2];
	MarkersINT = Drawn[3];
	MarkersNotDrawn = NotDrawn;
}
