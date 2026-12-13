#include "CCSprayChart.h"

#include "CCGraphicsSettings.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCSprayChart, Log, All);

namespace CCSprayChart
{
	constexpr float CubeSize = 100.f;
	constexpr float Pad = 24.f;
	constexpr float EdgeHeight = 2.f;
	constexpr float HeadY = 44.f;
	constexpr float ScaleY = 192.f;
	constexpr float LegendY = 618.f;
	constexpr float NoteY = 645.f;
	constexpr float TotalsY = 676.f;
	constexpr float Credit1Y = 704.f;
	constexpr float Credit2Y = 723.f;
	constexpr float TagWidth = 180.f;
	constexpr int32 ArcSegments = 36;
	constexpr float LineAngle = 45.f;

	constexpr int32 LayerPanel = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerLines = 2;
	constexpr int32 LayerMarks = 3;
	constexpr int32 LayerText = 4;

	enum EMid { MidPanel, MidEdge, MidLines, MidSingle, MidDouble, MidTriple, MidHomeRun, MidOpen, MidFrame, MidReplay, MidChip, MidCount };

	FQuat CylinderFacingViewer()
	{
		// Engine cylinder: axis along local Z. Turn it to face +X (the viewer).
		return FQuat(FVector::YAxisVector, UE_HALF_PI);
	}
}

ACCSprayChart::ACCSprayChart()
{
	Slot = ECCSlot::Card;
	TransitionStyle = ECCTransitionStyle::WipeAndSlide;
	TransitionDirection = ECCTransitionDirection::Up;
	TransitionSeconds = 0.4f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	CylinderMesh = CylinderFinder.Object;

	CardPanel = MakeBox(TEXT("CardPanel"));
	TopEdge = MakeBox(TEXT("TopEdge"));
	ReplayPlate = MakeBox(TEXT("ReplayPlate"));
	FieldLines = MakeISM(TEXT("FieldLines"), CubeFinder.Object);
	SingleMarks = MakeISM(TEXT("SingleMarks"), CubeFinder.Object);
	DoubleMarks = MakeISM(TEXT("DoubleMarks"), CubeFinder.Object);
	TripleMarks = MakeISM(TEXT("TripleMarks"), CubeFinder.Object);
	HomeRunMarks = MakeISM(TEXT("HomeRunMarks"), CylinderFinder.Object);
	OutMarks = MakeISM(TEXT("OutMarks"), CubeFinder.Object);
	Frames = MakeISM(TEXT("Frames"), CubeFinder.Object);
	for (int32 i = 0; i < MaxLabels; ++i)
	{
		BallLabels.Add(MakeText(*FString::Printf(TEXT("BallLabel%d"), i)));
		BallChips.Add(MakeBox(*FString::Printf(TEXT("BallChip%d"), i)));
	}
	for (int32 i = 0; i < 5; ++i)
	{
		TypeTexts.Add(MakeText(*FString::Printf(TEXT("TypeTotal%d"), i)));
	}
	for (int32 i = 0; i < 5; ++i)
	{
		LegendTexts.Add(MakeText(*FString::Printf(TEXT("LegendText%d"), i)));
	}
	TitleText = MakeText(TEXT("Title"));
	KickerText = MakeText(TEXT("Kicker"));
	ScaleText = MakeText(TEXT("Scale"));
	NoteText = MakeText(TEXT("Note"));
	TotalsText = MakeText(TEXT("Totals"));
	NoLocationText = MakeText(TEXT("NoLocation"));
	CreditText1 = MakeText(TEXT("Credit1"));
	CreditText2 = MakeText(TEXT("Credit2"));
	ReplayText = MakeText(TEXT("Replay"));
}

UInstancedStaticMeshComponent* ACCSprayChart::MakeISM(const TCHAR* Name, UStaticMesh* Mesh)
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

FBox2D ACCSprayChart::GetLayoutBounds() const
{
	return FBox2D(FVector2D(0.f, -ReplayTagHeight - ReplayTagGap), FVector2D(CardWidth, CardHeight));
}

// ---------------------------------------------------------------------------
// Data

bool ACCSprayChart::ParseNumber(const FString& In, float& Out)
{
	const FString S = In.TrimStartAndEnd();
	if (S.IsEmpty() || S.Len() > 8 || !S.IsNumeric())
	{
		return false;
	}
	Out = FCString::Atof(*S);
	return true;
}

bool ACCSprayChart::ParseBall(const FString& In, int32 Index, FCCBattedBall& Out, bool bLog) const
{
	TArray<FString> Parts;
	In.ParseIntoArray(Parts, TEXT("|"), /*CullEmpty*/ false);
	auto Drop = [&](const TCHAR* Why)
	{
		if (bLog)
		{
			UE_LOG(LogCCSprayChart, Warning, TEXT("Ball %d \"%s\" %s; dropped."), Index + 1, *In, Why);
		}
		return false;
	};
	if (Parts.Num() != 6)
	{
		return Drop(TEXT("is not batter|result|angle|depth|zone|seq"));
	}
	Out.Batter = Parts[0].TrimStartAndEnd();
	Out.Result = Parts[1].TrimStartAndEnd().ToUpper();
	const FString Angle = Parts[2].TrimStartAndEnd();
	const FString Depth = Parts[3].TrimStartAndEnd();
	Out.Zone = Parts[4].TrimStartAndEnd();
	if (Out.Batter.IsEmpty())
	{
		return Drop(TEXT("has no batter"));
	}
	static const TCHAR* Results[] = { TEXT("1B"), TEXT("2B"), TEXT("3B"), TEXT("HR"), TEXT("OUT"), TEXT("FC"), TEXT("E") };
	bool bKnown = false;
	for (const TCHAR* R : Results)
	{
		bKnown |= Out.Result == R;
	}
	if (!bKnown)
	{
		return Drop(TEXT("has a result that isn't 1B, 2B, 3B, HR, OUT, FC or E"));
	}
	if (Angle.IsEmpty() != Depth.IsEmpty())
	{
		return Drop(TEXT("has an angle or a depth but not both"));
	}
	Out.bHasLocation = !Angle.IsEmpty();
	if (Out.bHasLocation)
	{
		if (!ParseNumber(Angle, Out.Angle) || Out.Angle < -60.f || Out.Angle > 60.f)
		{
			return Drop(TEXT("has an angle that isn't a number from -60 to 60"));
		}
		if (!ParseNumber(Depth, Out.Depth) || Out.Depth < -0.1f || Out.Depth > 1.2f)
		{
			return Drop(TEXT("has a depth that isn't a number from -0.1 to 1.2"));
		}
	}
	float Seq = 0.f;
	if (!ParseNumber(Parts[5], Seq) || Seq < 1.f || Seq != FMath::FloorToFloat(Seq))
	{
		return Drop(TEXT("has no whole seq above 0"));
	}
	Out.Seq = static_cast<int32>(Seq);
	return true;
}

void ACCSprayChart::UpdateSprayChart(const FString& Team, const FString& Batter, const TArray<FString>& Balls, int32 Latest,
	int32 BIP, int32 Singles, int32 Doubles, int32 Triples, int32 HomeRuns, const FString& Credit)
{
	auto Refuse = [](const FString& Why)
	{
		UE_LOG(LogCCSprayChart, Warning, TEXT("UpdateSprayChart refused: %s; keeping the current chart."), *Why);
	};
	const FString Line = Credit.TrimStartAndEnd();
	const FString Filter = Batter.TrimStartAndEnd();
	if (Line.IsEmpty())
	{
		Refuse(TEXT("Credit is empty (the data's notice must appear on air)"));
		return;
	}
	if (BIP < 0 || Singles < 0 || Doubles < 0 || Triples < 0 || HomeRuns < 0)
	{
		Refuse(TEXT("a total is negative"));
		return;
	}

	TArray<FCCBattedBall> Parsed;
	int32 Dropped = 0;
	for (int32 i = 0; i < Balls.Num(); ++i)
	{
		FCCBattedBall B;
		if (!ParseBall(Balls[i], i, B, /*bLog*/ true))
		{
			++Dropped;
			continue;
		}
		if (Filter.IsEmpty() || B.Batter.Equals(Filter, ESearchCase::IgnoreCase))
		{
			Parsed.Add(B);
		}
	}
	int32 Plotted = 0, NoLocation = 0, N1 = 0, N2 = 0, N3 = 0, NHR = 0;
	for (const FCCBattedBall& B : Parsed)
	{
		(B.bHasLocation ? Plotted : NoLocation)++;
		N1 += B.Result == TEXT("1B");
		N2 += B.Result == TEXT("2B");
		N3 += B.Result == TEXT("3B");
		NHR += B.Result == TEXT("HR");
	}
	if (Dropped > 0 || Plotted + NoLocation != BIP || N1 != Singles || N2 != Doubles || N3 != Triples || NHR != HomeRuns)
	{
		Refuse(FString::Printf(TEXT("balls don't add up to the totals%s: plotted %d + no location %d = %d BIP, %d 1B, %d 2B, %d 3B, %d HR; totals %d BIP, %d 1B, %d 2B, %d 3B, %d HR"),
			Dropped > 0 ? *FString::Printf(TEXT(" (%d dropped)"), Dropped) : TEXT(""),
			Plotted, NoLocation, Plotted + NoLocation, N1, N2, N3, NHR, BIP, Singles, Doubles, Triples, HomeRuns));
		return;
	}
	if (Latest != 0 && !Parsed.ContainsByPredicate([Latest](const FCCBattedBall& B) { return B.Seq == Latest; }))
	{
		UE_LOG(LogCCSprayChart, Warning, TEXT("Latest %d is not one of the balls shown; none is outlined."), Latest);
		Latest = 0;
	}

	TeamValue = Team.TrimStartAndEnd().Left(4);
	FString Trimmed;
	if (TrimToWord(Filter, MaxTitleLength, Trimmed))
	{
		UE_LOG(LogCCSprayChart, Warning, TEXT("Batter \"%s\" is %d characters; trimmed to \"%s\" (max %d)."), *Filter, Filter.Len(), *Trimmed, MaxTitleLength);
	}
	BatterValue = Trimmed;
	if (TrimToLength(Line, MaxCreditLength, Trimmed))
	{
		UE_LOG(LogCCSprayChart, Warning, TEXT("Credit is %d characters; trimmed to %d."), Line.Len(), MaxCreditLength);
	}
	CreditValue = Trimmed;
	LatestBalls = MoveTemp(Parsed);
	LatestSeq = Latest;
	LatestCounts = FString::Printf(TEXT("%d|%d|%d|%d|%d|%d"), BIP, Singles, Doubles, Triples, HomeRuns, BIP - Singles - Doubles - Triples - HomeRuns);
	BallsValue = Balls.Num();

	if (bDataDelayed)
	{
		UE_LOG(LogCCSprayChart, Log, TEXT("UpdateSprayChart received while data is delayed: holding the shown chart until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}
	RefreshContent();
}

void ACCSprayChart::CommitLatestToShown()
{
	ShownTeam = TeamValue;
	ShownTitle = !BatterValue.IsEmpty() ? BatterValue.ToUpper()
		: !TeamValue.IsEmpty() ? TeamValue + TEXT(" BATTERS") : FString(TEXT("ALL BATTERS"));
	ShownBalls = LatestBalls;
	ShownLatestSeq = LatestSeq;
	ShownCounts = LatestCounts;
	ShownCredit = CreditValue;
	ShownNoLocation = 0;
	ShownLatestBall.Reset();
	for (const FCCBattedBall& B : ShownBalls)
	{
		ShownNoLocation += !B.bHasLocation;
		if (B.Seq == ShownLatestSeq)
		{
			ShownLatestBall = FString::Printf(TEXT("%s|%s|%s"), *B.Batter, *B.Result, B.bHasLocation ? *B.Zone : TEXT("no location"));
		}
	}
	TArray<FString> C;
	ShownCounts.ParseIntoArray(C, TEXT("|"), false);
	ShownTotalsLine = C.Num() == 6
		? FString::Printf(TEXT("BIP %s   H %d   1B %s  2B %s  3B %s  HR %s"), *C[0],
			FCString::Atoi(*C[1]) + FCString::Atoi(*C[2]) + FCString::Atoi(*C[3]) + FCString::Atoi(*C[4]), *C[1], *C[2], *C[3], *C[4])
		: FString();
	bHasShown = true;
}

// ---------------------------------------------------------------------------
// Look and layout

void ACCSprayChart::ApplyLook()
{
	using namespace CCSprayChart;
	const FCCPalette& P = Palette();
	MIDs.SetNum(MidCount);
	ApplyShapeColor(CardPanel, MIDs[MidPanel], P.Panel);
	ApplyShapeColor(TopEdge, MIDs[MidEdge], bDataDelayed ? P.Delayed : P.Edge);
	ApplyShapeColor(FieldLines, MIDs[MidLines], P.CourtLine);
	ApplyShapeColor(SingleMarks, MIDs[MidSingle], P.Text);
	ApplyShapeColor(DoubleMarks, MIDs[MidDouble], P.Text);
	ApplyShapeColor(TripleMarks, MIDs[MidTriple], P.Text);
	ApplyShapeColor(HomeRunMarks, MIDs[MidHomeRun], P.Accent);
	ApplyShapeColor(OutMarks, MIDs[MidOpen], P.TextDim);
	ApplyShapeColor(Frames, MIDs[MidFrame], P.Accent);
	for (UStaticMeshComponent* C : BallChips) { ApplyShapeColor(C, MIDs[MidChip], P.PanelDeep); }
	for (UTextRenderComponent* T : TypeTexts) { ApplyTextStyle(T, P.Text); T->SetHorizSpacingAdjust(1.f); }
	ApplyShapeColor(ReplayPlate, MIDs[MidReplay], P.PanelDeep);

	for (UTextRenderComponent* T : BallLabels) { ApplyTextStyle(T, P.Text); }
	for (UTextRenderComponent* T : LegendTexts) { ApplyTextStyle(T, P.TextDim); T->SetHorizSpacingAdjust(1.f); }
	ApplyTextStyle(TitleText, P.Text);
	ApplyTextStyle(KickerText, bDataDelayed ? P.Delayed : P.TextDim);
	ApplyTextStyle(ScaleText, P.TextDim);
	ApplyTextStyle(NoteText, P.TextDim);
	ApplyTextStyle(TotalsText, P.Text);
	ApplyTextStyle(NoLocationText, P.TextDim);
	ApplyTextStyle(CreditText1, P.TextDim);
	ApplyTextStyle(CreditText2, P.TextDim);
	ApplyTextStyle(ReplayText, P.Text);
	TitleText->SetHorizSpacingAdjust(1.f);
	KickerText->SetHorizSpacingAdjust(2.f);
	ScaleText->SetHorizSpacingAdjust(2.f);
	ReplayText->SetHorizSpacingAdjust(3.f);
}

void ACCSprayChart::RefreshContent()
{
	TitleText->SetText(FText::FromString(ShownTitle));
	KickerText->SetText(FText::FromString(bDataDelayed ? DelayedText
		: (!BatterValue.IsEmpty() && !ShownTeam.IsEmpty() ? ShownTeam + TEXT("  SPRAY CHART") : FString(TEXT("SPRAY CHART")))));
	ScaleText->SetText(FText::FromString(ScaleNote));
	static const TCHAR* LegendLabels[] = { TEXT("1B"), TEXT("2B"), TEXT("3B"), TEXT("HR"), TEXT("OUT") };
	for (int32 i = 0; i < 5; ++i) { LegendTexts[i]->SetText(FText::FromString(LegendLabels[i])); }
	NoteText->SetText(FText::FromString(LegendNote));
	TotalsText->SetText(FText::FromString(ShownTotalsLine));
	NoLocationText->SetText(FText::FromString(FString::Printf(TEXT("NO LOCATION %d"), ShownNoLocation)));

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
	ApplyLook();
	ApplyLayout();
}

void ACCSprayChart::PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size, EHorizTextAligment Align) const
{
	PlaceText(Text, X, Y, Size, CCSprayChart::LayerText);
	Text->SetHorizontalAlignment(Align);
	Text->SetVisibility(IsShowing() && !Text->Text.IsEmpty());
}

void ACCSprayChart::AddSquare(UInstancedStaticMeshComponent* ISM, float CX, float CY, float Side, float AngleDeg) const
{
	const FQuat Rotation(FVector::XAxisVector, FMath::DegreesToRadians(AngleDeg));
	ISM->AddInstance(FTransform(Rotation, ToLocal(CX, CY, CCSprayChart::LayerMarks), FVector(0.5f, Side, Side) / CCSprayChart::CubeSize));
}

void ACCSprayChart::AddSegment(UInstancedStaticMeshComponent* ISM, float X0, float Y0, float X1, float Y1, float Width) const
{
	const int32 Layer = ISM == FieldLines.Get() ? CCSprayChart::LayerLines : CCSprayChart::LayerMarks;
	const FVector A = ToLocal(X0, Y0, Layer);
	const FVector B = ToLocal(X1, Y1, Layer);
	const FVector D = B - A;
	const float Length = FMath::Sqrt(D.Y * D.Y + D.Z * D.Z);
	if (Length <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	const FQuat Rotation(FVector::XAxisVector, FMath::Atan2(D.Z, D.Y));
	ISM->AddInstance(FTransform(Rotation, (A + B) * 0.5f, FVector(0.5f, Length + Width * 0.5f, Width) / CCSprayChart::CubeSize));
}

void ACCSprayChart::AddFrame(float X, float Y, float W, float H, float Width) const
{
	const float L = X + Width * 0.5f, R = X + W - Width * 0.5f, T = Y + Width * 0.5f, B = Y + H - Width * 0.5f;
	AddSegment(Frames, L, T, R, T, Width);
	AddSegment(Frames, R, T, R, B, Width);
	AddSegment(Frames, R, B, L, B, Width);
	AddSegment(Frames, L, B, L, T, Width);
}

int32 ACCSprayChart::TypeIndex(const FString& Result)
{
	return Result == TEXT("1B") ? 0 : Result == TEXT("2B") ? 1 : Result == TEXT("3B") ? 2 : Result == TEXT("HR") ? 3 : 4;
}

void ACCSprayChart::Transform(const FString& View)
{
	const FString V = View.TrimStartAndEnd();
	if (V.Equals(TEXT("Balls"), ESearchCase::IgnoreCase))
	{
		ViewTarget = 0.f;
		CurrentView = TEXT("Balls");
	}
	else if (V.Equals(TEXT("Totals"), ESearchCase::IgnoreCase))
	{
		ViewTarget = 1.f;
		CurrentView = TEXT("Totals");
	}
	else
	{
		UE_LOG(LogCCSprayChart, Warning, TEXT("Transform refused: unknown view '%s' (Balls, Totals); keeping the current view."), *View.Left(40));
		return;
	}
	UE_LOG(LogCCSprayChart, Log, TEXT("%s: Transform to %s"), *GetName(), *CurrentView);
	if (!IsShowing())
	{
		ViewAmount = ViewTarget;
		ApplyLayout();
		return;
	}
	StartAnimation();
}

bool ACCSprayChart::TickAnimation(float DeltaSeconds)
{
	const float StepT = DeltaSeconds / FMath::Max(TransformSeconds, 0.1f);
	ViewAmount = ViewTarget > ViewAmount ? FMath::Min(ViewTarget, ViewAmount + StepT) : FMath::Max(ViewTarget, ViewAmount - StepT);
	ApplyLayout();
	return ViewAmount != ViewTarget;
}

int32 ACCSprayChart::AddMarker(const FString& Result, float CX, float CY) const
{
	const float S = MarkerSize;
	const float H = S * 0.5f;
	if (Result == TEXT("1B")) // filled square
	{
		AddSquare(SingleMarks, CX, CY, S * 0.9f, 0.f);
		return 0;
	}
	if (Result == TEXT("2B")) // filled diamond
	{
		AddSquare(DoubleMarks, CX, CY, S * 0.85f, 45.f);
		return 1;
	}
	if (Result == TEXT("3B")) // eight-point star
	{
		AddSquare(TripleMarks, CX, CY, S * 0.8f, 0.f);
		AddSquare(TripleMarks, CX, CY, S * 0.8f, 45.f);
		return 2;
	}
	if (Result == TEXT("HR")) // filled disc, accent
	{
		HomeRunMarks->AddInstance(FTransform(CCSprayChart::CylinderFacingViewer(), ToLocal(CX, CY, CCSprayChart::LayerMarks),
			FVector(S * 1.15f, S * 1.15f, 0.5f) / CCSprayChart::CubeSize));
		return 3;
	}
	// Not a hit: open square.
	AddSegment(OutMarks, CX - H + 1.f, CY - H + 1.f, CX + H - 1.f, CY - H + 1.f, 2.f);
	AddSegment(OutMarks, CX + H - 1.f, CY - H + 1.f, CX + H - 1.f, CY + H - 1.f, 2.f);
	AddSegment(OutMarks, CX + H - 1.f, CY + H - 1.f, CX - H + 1.f, CY + H - 1.f, 2.f);
	AddSegment(OutMarks, CX - H + 1.f, CY + H - 1.f, CX - H + 1.f, CY - H + 1.f, 2.f);
	return 4;
}

FVector2D ACCSprayChart::FieldPoint(float AngleDeg, float Depth) const
{
	const float A = FMath::DegreesToRadians(AngleDeg);
	return FVector2D(HomePlate.X + Depth * FenceRadius * FMath::Sin(A), HomePlate.Y - Depth * FenceRadius * FMath::Cos(A));
}

void ACCSprayChart::ApplyLayout()
{
	using namespace CCSprayChart;
	const float W = CardWidth;
	const float H = CardHeight;
	const bool bShow = IsShowing();

	PlaceBox(CardPanel, 0.f, 0.f, W, H, LayerPanel);
	PlaceBox(TopEdge, 0.f, 0.f, W, EdgeHeight, LayerBlocks);

	TitleText->SetWorldSize(34.f);
	FitTextWidth(TitleText, W * 0.6f);
	PlaceLabel(TitleText, Pad, HeadY, 34.f, EHTA_Left);
	KickerText->SetWorldSize(18.f);
	FitTextWidth(KickerText, W * 0.35f);
	PlaceLabel(KickerText, W - Pad, HeadY, 18.f, EHTA_Right);

	for (UInstancedStaticMeshComponent* ISM : { FieldLines.Get(), SingleMarks.Get(), DoubleMarks.Get(), TripleMarks.Get(), HomeRunMarks.Get(), OutMarks.Get(), Frames.Get() })
	{
		ISM->ClearInstances();
		ISM->SetVisibility(bShow);
	}

	// Generic field: foul lines to the fence, the fence arc between them, and the infield diamond.
	if (bShow)
	{
		for (const float Side : { -1.f, 1.f })
		{
			const FVector2D End = FieldPoint(Side * LineAngle, 1.f);
			AddSegment(FieldLines, HomePlate.X, HomePlate.Y, End.X, End.Y, 2.f);
		}
		for (int32 i = 0; i < ArcSegments; ++i)
		{
			const float A0 = -LineAngle + 2.f * LineAngle * i / ArcSegments;
			const float A1 = -LineAngle + 2.f * LineAngle * (i + 1) / ArcSegments;
			const FVector2D P0 = FieldPoint(A0, 1.f);
			const FVector2D P1 = FieldPoint(A1, 1.f);
			AddSegment(FieldLines, P0.X, P0.Y, P1.X, P1.Y, 2.f);
		}
		const FVector2D First = FieldPoint(LineAngle, BaseDepth);
		const FVector2D Third = FieldPoint(-LineAngle, BaseDepth);
		const FVector2D Second(HomePlate.X, First.Y - (HomePlate.Y - First.Y));
		AddSegment(FieldLines, First.X, First.Y, Second.X, Second.Y, 2.f);
		AddSegment(FieldLines, Second.X, Second.Y, Third.X, Third.Y, 2.f);
	}
	PlaceLabel(ScaleText, HomePlate.X, ScaleY, 18.f, EHTA_Center);

	// Balls -> Totals (Transform): each ball flies to its type's column, four wide, stacked up from the base line;
	// V is the eased amount (0 field, 1 columns).
	const float V = ViewAmount <= 0.f ? 0.f : ViewAmount >= 1.f ? 1.f : ViewAmount * ViewAmount * (3.f - 2.f * ViewAmount);
	const float Step = MarkerSize + 4.f;
	const float ColumnW = 4.f * Step;
	const float ColumnGap = (W - 2.f * Pad - 5.f * ColumnW) / 4.f;
	const float BaseY = HomePlate.Y - 26.f;
	int32 TypeTotal[5] = {};
	for (const FCCBattedBall& B : ShownBalls)
	{
		TypeTotal[TypeIndex(B.Result)] += B.bHasLocation ? 1 : 0;
	}
	static const TCHAR* TypeNames[] = { TEXT("1B"), TEXT("2B"), TEXT("3B"), TEXT("HR"), TEXT("OUT") };
	ShownTypeTotals.Reset();
	for (int32 t = 0; t < 5; ++t)
	{
		ShownTypeTotals.Add(FString::Printf(TEXT("%s %d"), TypeNames[t], TypeTotal[t]));
		const float CX = Pad + t * (ColumnW + ColumnGap) + ColumnW * 0.5f;
		TypeTexts[t]->SetText(FText::FromString(FString::Printf(TEXT("%s %d"), TypeNames[t], FMath::RoundToInt(TypeTotal[t] * V))));
		PlaceLabel(TypeTexts[t], CX, BaseY + 18.f, 22.f, EHTA_Center);
		TypeTexts[t]->SetVisibility(bShow && V > 0.f);
	}
	int32 TypeK[5] = {};

	// Balls: at their spot; balls sharing a spot are spread round it so each one is seen.
	int32 Drawn[5] = {};
	int32 LabelIndex = 0;
	int32 NoLabel = 0;
	TMap<FIntPoint, int32> AtSpot;
	// Every marker's spot, then the labels: each goes where it covers no marker and no other label.
	TArray<FVector2D> Spots;
	TArray<TPair<FVector2D, FString>> Wanted;
	for (const FCCBattedBall& B : ShownBalls)
	{
		if (!B.bHasLocation)
		{
			continue;
		}
		FVector2D Spot = FieldPoint(B.Angle, B.Depth);
		const FIntPoint Key(FMath::RoundToInt(Spot.X), FMath::RoundToInt(Spot.Y));
		const int32 K = AtSpot.FindOrAdd(Key)++;
		if (K > 0)
		{
			const int32 Ring = (K - 1) / 6;
			const float Theta = FMath::DegreesToRadians(60.f * ((K - 1) % 6) + 30.f * Ring);
			const float Radius = MarkerSize * 1.15f * (1 + Ring);
			Spot += FVector2D(Radius * FMath::Cos(Theta), Radius * FMath::Sin(Theta));
		}
		{
			const int32 t = TypeIndex(B.Result);
			const int32 k = TypeK[t]++;
			const FVector2D InColumn(Pad + t * (ColumnW + ColumnGap) + Step * ((k % 4) + 0.5f), BaseY - Step * ((k / 4) + 0.5f));
			Spot = FMath::Lerp(Spot, InColumn, V);
		}
		Spots.Add(Spot);
		if (bShow)
		{
			++Drawn[AddMarker(B.Result, Spot.X, Spot.Y)];
			if (B.Seq == ShownLatestSeq)
			{
				const float F = MarkerSize + 8.f;
				AddFrame(Spot.X - F * 0.5f, Spot.Y - F * 0.5f, F, F, 2.f);
			}
		}
		else
		{
			++Drawn[B.Result == TEXT("1B") ? 0 : B.Result == TEXT("2B") ? 1 : B.Result == TEXT("3B") ? 2 : B.Result == TEXT("HR") ? 3 : 4];
		}
		// Letters belong to the field view: gone once the balls start to fly.
		const bool bLetter = V <= 0.f && (B.IsHit() || B.Result == TEXT("FC") || B.Result == TEXT("E"));
		if (bLetter)
		{
			if (Wanted.Num() < MaxLabels)
			{
				Wanted.Emplace(Spot, B.Result);
			}
			else
			{
				++NoLabel;
			}
		}
	}
	{
		constexpr float LabelSize = 18.f;
		const float Clear = MarkerSize * 0.5f + 2.f;   // a marker's radius and a little air
		TArray<FBox2D> Taken;
		for (const TPair<FVector2D, FString>& Want : Wanted)
		{
			UTextRenderComponent* L = BallLabels[LabelIndex++];
			L->SetText(FText::FromString(Want.Value));
			L->SetWorldSize(LabelSize);
			const float LW = TextWidth(L);
			const FVector2D Spot = Want.Key;
			const float Gap = Clear + 1.f;
			// Right, left, above, below, then the diagonals: the first that touches nothing wins; if none, the one
			// covering the least.
			const FVector2D Offsets[] = {
				{ Gap, -LabelSize * 0.5f }, { -Gap - LW, -LabelSize * 0.5f }, { -LW * 0.5f, -Gap - LabelSize }, { -LW * 0.5f, Gap },
				{ Gap * 0.8f, -Gap * 0.8f - LabelSize }, { -Gap * 0.8f - LW, -Gap * 0.8f - LabelSize }, { Gap * 0.8f, Gap * 0.8f }, { -Gap * 0.8f - LW, Gap * 0.8f } };
			FBox2D Best(ForceInit);
			float BestCover = TNumericLimits<float>::Max();
			for (const FVector2D& O : Offsets)
			{
				const FBox2D Box(Spot + O, Spot + O + FVector2D(LW, LabelSize));
				float Cover = 0.f;
				for (const FVector2D& Other : Spots)
				{
					const FVector2D Near(FMath::Clamp(Other.X, Box.Min.X, Box.Max.X), FMath::Clamp(Other.Y, Box.Min.Y, Box.Max.Y));
					const float D = FVector2D::Distance(Near, Other);
					Cover += FMath::Max(0.f, Clear - D);
				}
				for (const FBox2D& T : Taken)
				{
					if (T.Intersect(Box))
					{
						const FBox2D I(FVector2D(FMath::Max(T.Min.X, Box.Min.X), FMath::Max(T.Min.Y, Box.Min.Y)), FVector2D(FMath::Min(T.Max.X, Box.Max.X), FMath::Min(T.Max.Y, Box.Max.Y)));
						Cover += I.GetArea();
					}
				}
				if (Cover < BestCover)
				{
					BestCover = Cover;
					Best = Box;
				}
				if (Cover <= 0.f)
				{
					break;
				}
			}
			Taken.Add(Best);
			// The chip sits over the markers (text layer), the letters one layer in front of it.
			PlaceBox(BallChips[LabelIndex - 1], Best.Min.X - 3.f, Best.Min.Y - 1.f, LW + 6.f, LabelSize + 2.f, LayerText);
			PlaceText(L, Best.Min.X, Best.Min.Y + LabelSize * 0.5f, LabelSize, LayerText + 1);
			L->SetHorizontalAlignment(EHTA_Left);
			L->SetVisibility(IsShowing() && !L->Text.IsEmpty());
		}
	}
	for (int32 i = LabelIndex; i < MaxLabels; ++i)
	{
		BallLabels[i]->SetText(FText::GetEmpty());
		BallLabels[i]->SetVisibility(false);
		PlaceBox(BallChips[i], 0.f, 0.f, 0.f, 0.f, CCSprayChart::LayerText);
	}

	// Legend: the same shapes as on the field.
	static const float LegendX[] = { 0.f, 64.f, 128.f, 192.f, 256.f };
	static const TCHAR* LegendKind[] = { TEXT("1B"), TEXT("2B"), TEXT("3B"), TEXT("HR"), TEXT("OUT") };
	for (int32 i = 0; i < 5; ++i)
	{
		if (bShow)
		{
			AddMarker(LegendKind[i], Pad + LegendX[i] + MarkerSize * 0.5f, LegendY);
		}
		PlaceLabel(LegendTexts[i], Pad + LegendX[i] + MarkerSize + 7.f, LegendY, 18.f, EHTA_Left);
	}
	PlaceLabel(NoteText, Pad, NoteY, 18.f, EHTA_Left);

	TotalsText->SetWorldSize(22.f);
	FitTextWidth(TotalsText, W * 0.68f);
	PlaceLabel(TotalsText, Pad, TotalsY, 22.f, EHTA_Left);
	PlaceLabel(NoLocationText, W - Pad, TotalsY, 18.f, EHTA_Right);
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

	MarkersSingle = Drawn[0];
	MarkersDouble = Drawn[1];
	MarkersTriple = Drawn[2];
	MarkersHomeRun = Drawn[3];
	MarkersOpen = Drawn[4];
	LabelsNotDrawn = NoLabel;
}
