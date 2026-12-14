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
	// Placed at canvas y 86 to 890; 30 px up (56 to 860, still in title safe) to clear the credit strip (868 at most).
	LayoutOffset = FVector2D(0.f, -30.f);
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

const TCHAR* ACCPassChart::BandLabelText(int32 Band)
{
	static const TCHAR* BandLabels[] = { TEXT("BEHIND"), TEXT("0-9"), TEXT("10-19"), TEXT("20+") };
	return BandLabels[FMath::Clamp(Band, 0, NumBands - 1)];
}

void ACCPassChart::Transform(const FString& View)
{
	const FString V = View.TrimStartAndEnd();
	if (V.Equals(TEXT("Grid"), ESearchCase::IgnoreCase))
	{
		ViewTarget = 0.f;
		CurrentView = TEXT("Grid");
	}
	else if (V.Equals(TEXT("Depth"), ESearchCase::IgnoreCase))
	{
		ViewTarget = 1.f;
		CurrentView = TEXT("Depth");
	}
	else
	{
		UE_LOG(LogCCPassChart, Warning, TEXT("Transform refused: unknown view '%s' (Grid, Depth); keeping the current view."), *View.Left(40));
		return;
	}
	UE_LOG(LogCCPassChart, Log, TEXT("%s: Transform to %s"), *GetName(), *CurrentView);
	if (!IsShowing())
	{
		ViewAmount = ViewTarget;
		ApplyLayout();
		return;
	}
	StartAnimation();
}

bool ACCPassChart::TickAnimation(float DeltaSeconds)
{
	const float Step = DeltaSeconds / FMath::Max(TransformSeconds, 0.1f);
	ViewAmount = ViewTarget > ViewAmount ? FMath::Min(ViewTarget, ViewAmount + Step) : FMath::Max(ViewTarget, ViewAmount - Step);
	ApplyLayout();
	return ViewAmount != ViewTarget;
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
	// The credit is listed in the credit strip above the ticker, not on the card.
	CreditText->SetText(FText::GetEmpty());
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

	// Grid -> Depth (Transform): the zones of each air-yards band merge into one band, SHORT (behind the line and
	// 0-9), MEDIUM (10-19), DEEP (20+); boxes widen, markers move into the band's rows, the middle numbers count
	// from the zone's to the band's. V is the eased amount (0 grid, 1 depth).
	const float V = ViewAmount <= 0.f ? 0.f : ViewAmount >= 1.f ? 1.f : ViewAmount * ViewAmount * (3.f - 2.f * ViewAmount);
	auto RowTopOf = [&](int32 Band) { return Band == 0 ? BehindRowTop : FirstRowTop + (NumBands - 1 - Band) * RowHeight; };
	auto GroupOf = [](int32 Band) { return Band <= 1 ? 0 : Band - 1; };   // 0 short, 1 medium, 2 deep
	const float FullW = W - Pad - GridX0 - ZoneGap;
	FBox2D GroupRect[3];
	GroupRect[0] = FBox2D(FVector2D(GridX0 + ZoneGap * 0.5f, RowTopOf(1)), FVector2D(GridX0 + ZoneGap * 0.5f + FullW, BehindRowTop + RowHeight - ZoneGap));
	GroupRect[1] = FBox2D(FVector2D(GridX0 + ZoneGap * 0.5f, RowTopOf(2)), FVector2D(GridX0 + ZoneGap * 0.5f + FullW, RowTopOf(2) + RowHeight - ZoneGap));
	GroupRect[2] = FBox2D(FVector2D(GridX0 + ZoneGap * 0.5f, RowTopOf(3)), FVector2D(GridX0 + ZoneGap * 0.5f + FullW, RowTopOf(3) + RowHeight - ZoneGap));

	// The zones' numbers (from ShownZones, as on screen) and each band's sums.
	int32 ZC[NumZones] = {}, ZA[NumZones] = {}, ZY[NumZones] = {};
	for (int32 Row = 0; Row < ShownZones.Num() && Row < NumZones; ++Row)
	{
		TArray<FString> Parts;
		ShownZones[Row].ParseIntoArray(Parts, TEXT("|"), false);
		const int32 Band = NumBands - 1 - Row / NumDirections;
		const int32 Z = Band * NumDirections + Row % NumDirections;
		FString C, A;
		if (Parts.Num() == 4 && Parts[2].Split(TEXT("/"), &C, &A))
		{
			ZC[Z] = FCString::Atoi(*C);
			ZA[Z] = FCString::Atoi(*A);
			ZY[Z] = FCString::Atoi(*Parts[3]);
		}
	}
	int32 GC[3] = {}, GA[3] = {}, GY[3] = {};
	for (int32 Z = 0; Z < NumZones; ++Z)
	{
		const int32 G = GroupOf(Z / NumDirections);
		GC[G] += ZC[Z];
		GA[G] += ZA[Z];
		GY[G] += ZY[Z];
	}
	static const TCHAR* GroupNames[] = { TEXT("SHORT"), TEXT("MEDIUM"), TEXT("DEEP") };
	ShownDepth.Reset();
	for (int32 G = 2; G >= 0; --G)
	{
		ShownDepth.Add(FString::Printf(TEXT("%s|%d/%d|%d"), GroupNames[G], GC[G], GA[G], GY[G]));
	}

	// Where each attempt's marker sits in the band view: rows of DepthPerRow across the band, in order.
	constexpr int32 DepthPerRow = 24;
	TMap<int32, int32> DepthSlot; // seq -> index within its band
	{
		int32 Next[3] = {};
		for (const FCCPassAttempt& A : ShownAttempts)
		{
			if (A.bHasLocation)
			{
				DepthSlot.Add(A.Seq, Next[GroupOf(A.Band)]++);
			}
		}
	}

	for (int32 Band = 0; Band < NumBands; ++Band)
	{
		const float RowTop = RowTopOf(Band);
		const int32 G = GroupOf(Band);
		const FBox2D& GR = GroupRect[G];
		// Band labels: the grid's air yards until halfway, then the band's name (the merged rows have one).
		const float BandY = FMath::Lerp(RowTop + RowHeight * 0.5f - ZoneGap * 0.5f, GR.GetCenter().Y, V);
		BandTexts[Band]->SetText(FText::FromString(V < 0.5f ? FString(BandLabelText(Band)) : (Band == 0 ? FString() : FString(GroupNames[G]))));
		PlaceLabel(BandTexts[Band], Pad, BandY, 18.f, EHTA_Left);
		for (int32 Dir = 0; Dir < NumDirections; ++Dir)
		{
			const int32 Z = Band * NumDirections + Dir;
			const float GX = GridX0 + ColW * Dir + ZoneGap * 0.5f;
			const float GW = ColW - ZoneGap;
			const float GH = RowHeight - ZoneGap;
			const float X = FMath::Lerp(GX, GR.Min.X, V);
			const float Y = FMath::Lerp(RowTop, GR.Min.Y, V);
			const float ZW = FMath::Lerp(GW, GR.GetSize().X, V);
			const float ZH = FMath::Lerp(GH, GR.GetSize().Y, V);
			const float CX = GX + GW * 0.5f;
			PlaceBox(ZoneBoxes[Z], X, Y, ZW, ZH, LayerBlocks);

			// Numbers: the middle zone of a band's top row counts to the band's; the others slide in and go.
			const bool bLead = Dir == 1 && Band != 0;
			const FVector2D LeadAt(GR.GetCenter().X, GR.Min.Y + 28.f);
			const FVector2D From(CX, RowTop + 28.f);
			const FVector2D CountAt = FMath::Lerp(From, LeadAt, V);
			{
				const float L = bLead ? V : 0.f;
				const int32 C = FMath::RoundToInt(FMath::Lerp(float(ZC[Z]), float(GC[G]), L));
				const int32 A = FMath::RoundToInt(FMath::Lerp(float(ZA[Z]), float(GA[G]), L));
				const int32 Yd = FMath::RoundToInt(FMath::Lerp(float(ZY[Z]), float(GY[G]), L));
				ZoneCountTexts[Z]->SetText(FText::FromString(A > 0 ? FString::Printf(TEXT("%d/%d"), C, A) : FString(TEXT("-"))));
				ZoneYardsTexts[Z]->SetText(FText::FromString(A > 0 ? FString::Printf(TEXT("%d YDS"), Yd) : FString()));
			}
			PlaceLabel(ZoneCountTexts[Z], CountAt.X, CountAt.Y, 30.f, EHTA_Center);
			PlaceLabel(ZoneYardsTexts[Z], CountAt.X, CountAt.Y + 28.f, 18.f, EHTA_Center);
			if (!bLead && V >= 0.5f)
			{
				ZoneCountTexts[Z]->SetVisibility(false);
				ZoneYardsTexts[Z]->SetVisibility(false);
			}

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
				const FVector2D GridAt(Left + Col * MarkerStep, RowTop + 77.f + Row * MarkerStep);
				const int32 K = DepthSlot.FindRef(A.Seq);
				const FVector2D DepthAt(GR.GetCenter().X - (DepthPerRow - 1) * MarkerStep * 0.5f + (K % DepthPerRow) * MarkerStep,
					GR.Min.Y + 77.f + (K / DepthPerRow) * MarkerStep);
				const FVector2D At = FMath::Lerp(GridAt, DepthAt, V);
				if (bShow)
				{
					AddMarker(A.Result, At.X, At.Y);
				}
				++Drawn[A.Result == 'C' ? 0 : A.Result == 'I' ? 1 : A.Result == 'T' ? 2 : 3];
				++N;
			}
			if (bShow && bLatestHere && ShownLatestSeq != 0 && V <= 0.f)
			{
				AddFrame(X, Y, ZW, ZH, 3.f);
			}
		}
	}
	for (int32 Dir = 0; Dir < NumDirections; ++Dir)
	{
		if (V >= 0.5f)
		{
			DirectionTexts[Dir]->SetVisibility(false);
		}
	}

	// Line of scrimmage, between 0-9 and behind: it closes up as SHORT takes in both.
	PlaceBox(ScrimmageLine, GridX0, ScrimmageY - 1.5f, (W - Pad - GridX0) * (1.f - V), 3.f, LayerMarks);
	PlaceLabel(ScrimmageText, Pad, ScrimmageY, 18.f, EHTA_Left);
	if (V >= 0.5f)
	{
		ScrimmageText->SetVisibility(false);
	}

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
