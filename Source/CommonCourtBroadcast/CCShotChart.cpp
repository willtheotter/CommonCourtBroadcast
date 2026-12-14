#include "CCShotChart.h"

#include "CCGraphicsSettings.h"
#include "Camera/CameraActor.h"
#include "CCCameraRig.h"
#include "EngineUtils.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCShotChart, Log, All);

namespace CCShotChart
{
	// Half court in the timeline's frame (feet), as common-court's classics/court.ts:
	// hoop at (25, 0), baseline 5.25 ft behind it, half court 47 ft from the baseline.
	constexpr float CourtWidthFt = 50.f;
	constexpr float HoopX = 25.f;
	constexpr float BaselineY = -5.25f;
	constexpr float HalfCourtY = BaselineY + 47.f;
	constexpr float CourtLengthFt = 47.f;
	constexpr float FreeThrowY = BaselineY + 19.f;
	constexpr float ThreeR = 23.75f;
	constexpr float CornerX = 3.f; // 22 ft either side of the hoop

	// Layers along X in the card's plane, back to front.
	constexpr int32 LayerPanel = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerText = 2;

	constexpr float MinScale = 0.001f;
	constexpr float CubeSize = 100.f;

	enum EMid
	{
		MidCard, MidTopEdge, MidDivider, MidFloor, MidLines, MidMade, MidMiss, MidMadeRing, MidMissRing, MidPulse,
		MidLegendDisc, MidLegendMiss, MidLegendRing, MidReplayPlate, MidReplayFrame, MidReplayDot,
		MidMadeB, MidMissB, MidMadeRingB, MidMissRingB, MidSwatch0, MidSwatch1, MidCount
	};

	static FString FeetToString(float V)
	{
		return FMath::IsNearlyEqual(V, FMath::RoundToFloat(V)) ? FString::FromInt(FMath::RoundToInt(V)) : FString::Printf(TEXT("%.1f"), V);
	}

	static FQuat CylinderFacingViewer()
	{
		// Engine cylinder: axis along local Z. Turn it to face +X (the viewer).
		return FQuat(FVector::YAxisVector, UE_HALF_PI);
	}
}

ACCShotChart::ACCShotChart()
{
	// Placed at canvas y 86 to 890; 30 px up (56 to 860, still in title safe) to clear the credit strip (868 at most).
	LayoutOffset = FVector2D(0.f, -30.f);
	Slot = ECCSlot::Card;
	using namespace CCShotChart;

	// Web: fade 400 ms. Here: staged, with the court swinging up into place.
	TransitionStyle = ECCTransitionStyle::Staged;
	TransitionSeconds = 0.8f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	CylinderMesh = CylinderFinder.Object;
	UStaticMesh* Cube = CubeFinder.Object;

	CardPanel = MakeBox(TEXT("CardPanel"));
	TopEdge = MakeBox(TEXT("TopEdge"));
	StatDivider = MakeBox(TEXT("StatDivider"));
	PlayerText = MakeText(TEXT("Player"));
	KickerText = MakeText(TEXT("Kicker"));

	CourtPivot = CreateDefaultSubobject<USceneComponent>(TEXT("CourtPivot"));
	CourtPivot->SetupAttachment(Content);
	CourtFloor = MakeMesh(TEXT("CourtFloor"), Cube, CourtPivot);
	CourtLines = MakeISM(TEXT("CourtLines"), Cube, CourtPivot);
	MadeDiscs = MakeISM(TEXT("MadeDiscs"), CylinderMesh, CourtPivot);
	MissBars = MakeISM(TEXT("MissBars"), Cube, CourtPivot);
	MadeRings = MakeISM(TEXT("MadeRings"), Cube, CourtPivot);
	MissRings = MakeISM(TEXT("MissRings"), Cube, CourtPivot);
	PulseRing = MakeISM(TEXT("PulseRing"), Cube, CourtPivot);
	for (int32 Index = 0; Index < MaxStackLabels; ++Index)
	{
		UTextRenderComponent* Label = MakeText(*FString::Printf(TEXT("Stack%d"), Index));
		Label->SetupAttachment(CourtPivot);
		StackLabels.Add(Label);
	}
	for (int32 Index = 0; Index < 6; ++Index)
	{
		UTextRenderComponent* Label = MakeText(*FString::Printf(TEXT("Zone%d"), Index));
		Label->SetupAttachment(CourtPivot);
		ZoneLabels.Add(Label);
	}

	LegendDisc = MakeMesh(TEXT("LegendDisc"), CylinderMesh, Content);
	LegendMiss = MakeISM(TEXT("LegendMiss"), Cube, Content);
	LegendRing = MakeISM(TEXT("LegendRing"), Cube, Content);
	LegendMadeText = MakeText(TEXT("LegendMadeText"));
	LegendMissText = MakeText(TEXT("LegendMissText"));
	LegendThreeText = MakeText(TEXT("LegendThreeText"));

	FGLabel = MakeText(TEXT("FGLabel"));
	FGText = MakeText(TEXT("FG"));
	ThreeLabel = MakeText(TEXT("ThreeLabel"));
	ThreeText = MakeText(TEXT("Three"));
	FTLabel = MakeText(TEXT("FTLabel"));
	FTText = MakeText(TEXT("FT"));
	FTNote = MakeText(TEXT("FTNote"));

	ReplayPlate = MakeBox(TEXT("ReplayPlate"));
	ReplayFrame = MakeISM(TEXT("ReplayFrame"), Cube, Content);
	ReplayDot = MakeMesh(TEXT("ReplayDot"), CylinderMesh, Content);
	ReplayText = MakeText(TEXT("Replay"));

	MadeDiscsB = MakeISM(TEXT("MadeDiscsB"), CylinderMesh, CourtPivot);
	MissBarsB = MakeISM(TEXT("MissBarsB"), Cube, CourtPivot);
	MadeRingsB = MakeISM(TEXT("MadeRingsB"), Cube, CourtPivot);
	MissRingsB = MakeISM(TEXT("MissRingsB"), Cube, CourtPivot);
	for (int32 Index = 0; Index < 2; ++Index)
	{
		TeamSwatches.Add(MakeMesh(*FString::Printf(TEXT("TeamSwatch%d"), Index), CylinderMesh, Content));
		TeamNameTexts.Add(MakeText(*FString::Printf(TEXT("TeamName%d"), Index)));
		TeamStatTexts.Add(MakeText(*FString::Printf(TEXT("TeamStats%d"), Index)));
	}
}

UInstancedStaticMeshComponent* ACCShotChart::MakeISM(const TCHAR* Name, UStaticMesh* Mesh, USceneComponent* Parent)
{
	UInstancedStaticMeshComponent* ISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	ISM->SetupAttachment(Parent);
	ISM->SetStaticMesh(Mesh);
	ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ISM->SetGenerateOverlapEvents(false);
	ISM->SetCastShadow(false);
	ISM->bReceivesDecals = false;
	return ISM;
}

UStaticMeshComponent* ACCShotChart::MakeMesh(const TCHAR* Name, UStaticMesh* Mesh, USceneComponent* Parent)
{
	UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Comp->SetupAttachment(Parent);
	Comp->SetStaticMesh(Mesh);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetGenerateOverlapEvents(false);
	Comp->SetCastShadow(false);
	Comp->bReceivesDecals = false;
	return Comp;
}

// ---------------------------------------------------------------------------
// Data

bool ACCShotChart::ParseMadeAtt(const FString& In, int32& Made, int32& Att)
{
	FString Left, Right;
	if (!In.TrimStartAndEnd().Split(TEXT("-"), &Left, &Right) || Left.IsEmpty() || Right.IsEmpty() || Left.Len() > 3 || Right.Len() > 3)
	{
		return false;
	}
	for (const FString& Part : { Left, Right })
	{
		for (const TCHAR C : Part)
		{
			if (!FChar::IsDigit(C))
			{
				return false;
			}
		}
	}
	Made = FCString::Atoi(*Left);
	Att = FCString::Atoi(*Right);
	return Made <= Att;
}

TArray<FCCShot> ACCShotChart::ParseShots(const TArray<FString>& In, bool bLog, bool bTeams) const
{
	using namespace CCShotChart;

	TArray<FCCShot> Shots;
	TSet<int32> Seen;
	int32 Extra = 0;

	auto Drop = [bLog](int32 Index, const FString& Item, const TCHAR* Why)
	{
		if (bLog)
		{
			UE_LOG(LogCCShotChart, Warning, TEXT("Shot %d \"%s\" %s; dropped (shots are never moved or guessed)."), Index + 1, *Item, Why);
		}
	};

	for (int32 Index = 0; Index < In.Num(); ++Index)
	{
		const FString& Item = In[Index];
		TArray<FString> P;
		Item.ParseIntoArray(P, TEXT("|"), /*bCullEmpty*/ false);
		if (P.Num() != (bTeams ? 6 : 5))
		{
			Drop(Index, Item, bTeams ? TEXT("is not x|y|made|value|seq|team") : TEXT("is not x|y|made|value|seq"));
			continue;
		}
		bool bNumeric = true;
		for (FString& Part : P)
		{
			Part.TrimStartAndEndInline();
			bNumeric &= !Part.IsEmpty() && Part.IsNumeric();
		}
		if (!bNumeric)
		{
			Drop(Index, Item, TEXT("has a part that isn't a number"));
			continue;
		}

		FCCShot Shot;
		Shot.X = FCString::Atof(*P[0]);
		Shot.Y = FCString::Atof(*P[1]);
		const FString& Made = P[2];
		Shot.Value = FCString::Atoi(*P[3]);
		Shot.Seq = FCString::Atoi(*P[4]);
		if (bTeams)
		{
			if (P[5] != TEXT("0") && P[5] != TEXT("1"))
			{
				Drop(Index, Item, TEXT("has a team other than 0 or 1"));
				continue;
			}
			Shot.Team = FCString::Atoi(*P[5]);
		}

		if (Made != TEXT("0") && Made != TEXT("1"))
		{
			Drop(Index, Item, TEXT("has made other than 0 or 1"));
			continue;
		}
		Shot.bMade = Made == TEXT("1");
		if ((P[3] != TEXT("2") && P[3] != TEXT("3")))
		{
			Drop(Index, Item, TEXT("has a value other than 2 or 3"));
			continue;
		}
		if (Shot.Seq <= 0 || P[4].Contains(TEXT(".")))
		{
			Drop(Index, Item, TEXT("has no positive whole seq"));
			continue;
		}
		if (Shot.X < 0.f || Shot.X > CourtWidthFt || Shot.Y < BaselineY || Shot.Y > HalfCourtY)
		{
			Drop(Index, Item, TEXT("is off the half court (x 0–50, y -5.25–41.75 ft)"));
			continue;
		}
		if (Seen.Contains(Shot.Seq))
		{
			Drop(Index, Item, TEXT("repeats a seq already sent"));
			continue;
		}
		if (Shots.Num() == MaxShots)
		{
			++Extra;
			continue;
		}
		Seen.Add(Shot.Seq);
		Shots.Add(Shot);
	}

	if (bLog && Extra > 0)
	{
		UE_LOG(LogCCShotChart, Warning, TEXT("%d more shot(s) sent than fit; only the first %d are drawn."), Extra, MaxShots);
	}
	return Shots;
}

void ACCShotChart::UpdateShotChart(const FString& Player, const TArray<FString>& Shots, int32 Latest, const FString& FG, const FString& ThreePT, const FString& FT)
{
	const FString CleanPlayer = Player.TrimStartAndEnd();
	if (CleanPlayer.IsEmpty())
	{
		UE_LOG(LogCCShotChart, Warning, TEXT("UpdateShotChart refused: Player is empty; keeping the current values."));
		return;
	}

	int32 FGMade = 0, FGAtt = 0, TPMade = 0, TPAtt = 0, FTMade = 0, FTAtt = 0;
	const TPair<const TCHAR*, const FString*> Counters[] = { { TEXT("FG"), &FG }, { TEXT("ThreePT"), &ThreePT }, { TEXT("FT"), &FT } };
	int32* Outs[][2] = { { &FGMade, &FGAtt }, { &TPMade, &TPAtt }, { &FTMade, &FTAtt } };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		if (!ParseMadeAtt(*Counters[Index].Value, *Outs[Index][0], *Outs[Index][1]))
		{
			UE_LOG(LogCCShotChart, Warning, TEXT("UpdateShotChart refused: %s \"%s\" is not made-attempted (e.g. 28-46, made no more than attempted); keeping the current values."),
				Counters[Index].Key, **Counters[Index].Value);
			return;
		}
	}

	const TArray<FCCShot> Parsed = ParseShots(Shots, /*bLog*/ true);

	// The counters and the plotted shots come from the same play-by-play: if they disagree, something upstream is wrong.
	int32 PlottedMade = 0, PlottedThrees = 0, PlottedThreesMade = 0;
	for (const FCCShot& Shot : Parsed)
	{
		PlottedMade += Shot.bMade ? 1 : 0;
		PlottedThrees += Shot.Value == 3 ? 1 : 0;
		PlottedThreesMade += (Shot.Value == 3 && Shot.bMade) ? 1 : 0;
	}
	if (FGMade != PlottedMade || FGAtt != Parsed.Num())
	{
		UE_LOG(LogCCShotChart, Warning, TEXT("UpdateShotChart refused: FG %d-%d doesn't match the %d shot(s) plotted (%d made); keeping the current values."),
			FGMade, FGAtt, Parsed.Num(), PlottedMade);
		return;
	}
	if (TPMade != PlottedThreesMade || TPAtt != PlottedThrees)
	{
		UE_LOG(LogCCShotChart, Warning, TEXT("UpdateShotChart refused: 3PT %d-%d doesn't match the %d three(s) plotted (%d made); keeping the current values."),
			TPMade, TPAtt, PlottedThrees, PlottedThreesMade);
		return;
	}

	if (Latest > 0 && !Parsed.ContainsByPredicate([Latest](const FCCShot& S) { return S.Seq == Latest; }))
	{
		UE_LOG(LogCCShotChart, Warning, TEXT("Latest %d is not one of the shots sent; nothing pops in."), Latest);
	}

	FString Trimmed;
	if (TrimToLength(CleanPlayer, MaxPlayerLength, Trimmed))
	{
		Trimmed.TrimEndInline();
		UE_LOG(LogCCShotChart, Warning, TEXT("Player \"%s\" is %d characters; trimmed to \"%s\" (MaxPlayerLength = %d)."),
			*CleanPlayer, CleanPlayer.Len(), *Trimmed, FMath::Max(1, MaxPlayerLength));
	}
	PlayerValue = Trimmed;
	TeamsValue.Reset();

	ShotsValue.Reset();
	for (const FCCShot& Shot : Parsed)
	{
		ShotsValue.Add(FString::Printf(TEXT("%s|%s|%d|%d|%d"), *CCShotChart::FeetToString(Shot.X), *CCShotChart::FeetToString(Shot.Y), Shot.bMade ? 1 : 0, Shot.Value, Shot.Seq));
	}
	LatestValue = Latest;
	FGValue = FString::Printf(TEXT("%d-%d"), FGMade, FGAtt);
	ThreePTValue = FString::Printf(TEXT("%d-%d"), TPMade, TPAtt);
	FTValue = FString::Printf(TEXT("%d-%d"), FTMade, FTAtt);

	if (bDataDelayed)
	{
		UE_LOG(LogCCShotChart, Log, TEXT("UpdateShotChart received while data is delayed: holding the shown values until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}

	RefreshContent();
}

void ACCShotChart::UpdateTeamShotChart(const FString& Title, const TArray<FString>& Teams, const TArray<FString>& Shots, int32 Latest)
{
	const FString CleanTitle = Title.TrimStartAndEnd();
	if (CleanTitle.IsEmpty())
	{
		UE_LOG(LogCCShotChart, Warning, TEXT("UpdateTeamShotChart refused: Title is empty; keeping the current values."));
		return;
	}
	if (Teams.Num() != 2)
	{
		UE_LOG(LogCCShotChart, Warning, TEXT("UpdateTeamShotChart refused: %d team(s) sent; exactly two \"NAME|#RRGGBB|FG|3PT|FT\". Keeping the current values."), Teams.Num());
		return;
	}

	const TArray<FCCShot> Parsed = ParseShots(Shots, /*bLog*/ true, /*bTeams*/ true);
	TArray<FString> CleanTeams;
	int32 Total[6] = { 0, 0, 0, 0, 0, 0 };   // FG made/att, 3PT made/att, FT made/att
	for (int32 T = 0; T < 2; ++T)
	{
		TArray<FString> P;
		Teams[T].ParseIntoArray(P, TEXT("|"), /*bCullEmpty*/ false);
		for (FString& Part : P)
		{
			Part.TrimStartAndEndInline();
		}
		FColor Color;
		int32 C[6];
		if (P.Num() != 5 || P[0].IsEmpty() || P[0].Len() > 16 || !CCColor::ParseHex(P[1], Color)
			|| !ParseMadeAtt(P[2], C[0], C[1]) || !ParseMadeAtt(P[3], C[2], C[3]) || !ParseMadeAtt(P[4], C[4], C[5]))
		{
			UE_LOG(LogCCShotChart, Warning, TEXT("UpdateTeamShotChart refused: team %d \"%s\" is not NAME (16 characters at most)|#RRGGBB|FG|3PT|FT (made-attempted). Keeping the current values."), T + 1, *Teams[T].Left(80));
			return;
		}
		const float Contrast = CCColor::ContrastRatio(Color, Palette().Panel);
		if (Contrast < MinBarContrast)
		{
			UE_LOG(LogCCShotChart, Warning, TEXT("UpdateTeamShotChart refused: %s's colour %s is %.2f:1 against the panel, under %.1f:1. Keeping the current values."), *P[0], *CCColor::ToHex(Color), Contrast, MinBarContrast);
			return;
		}
		int32 Made = 0, Att = 0, ThreeMade = 0, ThreeAtt = 0;
		for (const FCCShot& Shot : Parsed)
		{
			if (Shot.Team == T)
			{
				Made += Shot.bMade ? 1 : 0;
				Att += 1;
				ThreeMade += (Shot.bMade && Shot.Value == 3) ? 1 : 0;
				ThreeAtt += Shot.Value == 3 ? 1 : 0;
			}
		}
		if (C[0] != Made || C[1] != Att || C[2] != ThreeMade || C[3] != ThreeAtt)
		{
			UE_LOG(LogCCShotChart, Warning, TEXT("UpdateTeamShotChart refused: %s's FG %d-%d / 3PT %d-%d don't match its plotted shots (FG %d-%d, 3PT %d-%d). Keeping the current values."),
				*P[0], C[0], C[1], C[2], C[3], Made, Att, ThreeMade, ThreeAtt);
			return;
		}
		for (int32 i = 0; i < 6; ++i)
		{
			Total[i] += C[i];
		}
		CleanTeams.Add(FString::Printf(TEXT("%s|%s|%d-%d|%d-%d|%d-%d"), *P[0].ToUpper(), *CCColor::ToHex(Color), C[0], C[1], C[2], C[3], C[4], C[5]));
	}
	if (Total[1] != Parsed.Num())
	{
		UE_LOG(LogCCShotChart, Warning, TEXT("UpdateTeamShotChart refused: the teams' FG attempts (%d) don't add up to the %d shot(s) plotted. Keeping the current values."), Total[1], Parsed.Num());
		return;
	}
	if (Latest > 0 && !Parsed.ContainsByPredicate([Latest](const FCCShot& S) { return S.Seq == Latest; }))
	{
		UE_LOG(LogCCShotChart, Warning, TEXT("Latest %d is not one of the shots sent; nothing pops in."), Latest);
	}

	PlayerValue = CleanTitle.Left(FMath::Max(1, MaxPlayerLength));
	TeamsValue = CleanTeams;
	ShotsValue.Reset();
	for (const FCCShot& Shot : Parsed)
	{
		ShotsValue.Add(FString::Printf(TEXT("%s|%s|%d|%d|%d|%d"), *CCShotChart::FeetToString(Shot.X), *CCShotChart::FeetToString(Shot.Y), Shot.bMade ? 1 : 0, Shot.Value, Shot.Seq, Shot.Team));
	}
	LatestValue = Latest;
	FGValue = FString::Printf(TEXT("%d-%d"), Total[0], Total[1]);
	ThreePTValue = FString::Printf(TEXT("%d-%d"), Total[2], Total[3]);
	FTValue = FString::Printf(TEXT("%d-%d"), Total[4], Total[5]);
	UE_LOG(LogCCShotChart, Log, TEXT("%s: UpdateTeamShotChart(%s; %s; %s; %d shots)"), *GetName(), *PlayerValue, *CleanTeams[0], *CleanTeams[1], Parsed.Num());

	if (bDataDelayed)
	{
		UE_LOG(LogCCShotChart, Log, TEXT("UpdateTeamShotChart received while data is delayed: holding the shown values until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}
	RefreshContent();
}

void ACCShotChart::ApplyDataFromDetails()
{
	if (TeamsValue.Num() == 2)
	{
		UpdateTeamShotChart(PlayerValue, TeamsValue, ShotsValue, LatestValue);
		return;
	}
	UpdateShotChart(PlayerValue, ShotsValue, LatestValue, FGValue, ThreePTValue, FTValue);
}

void ACCShotChart::CommitLatestToShown()
{
	const bool bTeams = TeamsValue.Num() == 2;
	const TArray<FCCShot> NewShots = ParseShots(ShotsValue, /*bLog*/ false, bTeams);
	const bool bLatestFound = LatestValue > 0 && NewShots.ContainsByPredicate([this](const FCCShot& S) { return S.Seq == LatestValue; });

	// A new newest shot pops in (taking the chart to air doesn't: that's not a new shot).
	if (bHasShown && bLatestFound && LatestValue != LastPopSeq)
	{
		PopElapsed = 0.f;
		LastPopSeq = LatestValue;
		StartAnimation();
	}
	else if (!bLatestFound)
	{
		PopElapsed = 1000.f;
	}

	ShownShots = NewShots;
	ShownShotCount = ShownShots.Num();
	ShownPlayer = PlayerValue.Left(FMath::Max(1, MaxPlayerLength));
	ShownFG = FGValue;
	ShownThreePT = ThreePTValue;
	ShownFT = FTValue;
	ShownTeams = bTeams ? TeamsValue : TArray<FString>();
	for (int32 T = 0; T < ShownTeams.Num(); ++T)
	{
		TArray<FString> P;
		ShownTeams[T].ParseIntoArray(P, TEXT("|"), false);
		CCColor::ParseHex(P[1], ShownTeamColors[T]);
	}
	if (bTeams && (ViewTarget != 0.f || ViewAmount != 0.f))
	{
		// The areas are one player's view; two teams' shots are always shown where they were taken.
		ViewTarget = ViewAmount = 0.f;
		CurrentView = TEXT("Shots");
	}

	// Several attempts on one spot (the source puts every layup and dunk on the rim): made/attempted beside it.
	TArray<FVector2D> Order;
	TMap<FVector2D, FIntPoint> Groups; // spot -> (made, attempted)
	for (const FCCShot& Shot : ShownShots)
	{
		const FVector2D Spot(Shot.X, Shot.Y);
		FIntPoint& G = Groups.FindOrAdd(Spot);
		if (G.Y == 0)
		{
			Order.Add(Spot);
		}
		G.X += Shot.bMade ? 1 : 0;
		G.Y += 1;
	}
	StackSpots.Reset();
	ShownStacks.Reset();
	for (const FVector2D& Spot : Order)
	{
		const FIntPoint G = Groups[Spot];
		if (G.Y > 1 && !bTeams)   // two teams: a stacked spot could mix them, so no counts beside spots
		{
			const FString Label = FString::Printf(TEXT("%d/%d"), G.X, G.Y);
			StackSpots.Add({ Spot, Label });
			ShownStacks.Add(FString::Printf(TEXT("%s,%s:%s"), *CCShotChart::FeetToString(Spot.X), *CCShotChart::FeetToString(Spot.Y), *Label));
		}
	}
	// The areas, from the same shots: each counted once, so they add up to FG.
	Zones.Reset();
	// Spots down the middle (baseline at the top of the court on screen), corners at the corners.
	Zones.Add({ TEXT("RIM"), FVector2D(25.f, 0.5f) });
	Zones.Add({ TEXT("PAINT"), FVector2D(25.f, 11.f) });
	Zones.Add({ TEXT("MID-RANGE"), FVector2D(25.f, 19.5f) });
	Zones.Add({ TEXT("CORNER 3"), FVector2D(4.5f, 1.f) });
	Zones.Add({ TEXT("CORNER 3"), FVector2D(45.5f, 1.f) });
	Zones.Add({ TEXT("ABOVE THE BREAK 3"), FVector2D(25.f, 29.5f) });
	for (const FCCShot& Shot : ShownShots)
	{
		FZone& Z = Zones[ZoneOf(Shot)];
		Z.Made += Shot.bMade ? 1 : 0;
		Z.Att += 1;
	}
	ShownZones.Reset();
	for (int32 i = 0; i < Zones.Num(); ++i)
	{
		const FZone& Z = Zones[i];
		ShownZones.Add(FString::Printf(TEXT("%s%s %d/%d"), i == 3 ? TEXT("LEFT ") : i == 4 ? TEXT("RIGHT ") : TEXT(""), *Z.Name, Z.Made, Z.Att));
	}
	bHasShown = true;
}

int32 ACCShotChart::ZoneOf(const FCCShot& Shot) const
{
	using namespace CCShotChart;
	if (Shot.Value == 3)
	{
		const float CornerY = FMath::Sqrt(ThreeR * ThreeR - (HoopX - CornerX) * (HoopX - CornerX));
		if (Shot.Y <= CornerY)
		{
			return Shot.X < HoopX ? 3 : 4;
		}
		return 5;
	}
	if (FVector2D::Distance(FVector2D(Shot.X, Shot.Y), FVector2D(HoopX, 0.f)) <= 4.f)
	{
		return 0;
	}
	if (Shot.X >= 17.f && Shot.X <= 33.f && Shot.Y <= FreeThrowY)
	{
		return 1;
	}
	return 2;
}

void ACCShotChart::Transform(const FString& View)
{
	const FString V = View.TrimStartAndEnd();
	float Target;
	if (V.Equals(TEXT("Shots"), ESearchCase::IgnoreCase))
	{
		Target = 0.f;
		CurrentView = TEXT("Shots");
	}
	else if (V.Equals(TEXT("Zones"), ESearchCase::IgnoreCase) && IsTeamMode())
	{
		UE_LOG(LogCCShotChart, Warning, TEXT("Transform refused: the Zones view is for one player's chart, not two teams'; keeping Shots."));
		return;
	}
	else if (V.Equals(TEXT("Zones"), ESearchCase::IgnoreCase))
	{
		Target = 1.f;
		CurrentView = TEXT("Zones");
	}
	else
	{
		UE_LOG(LogCCShotChart, Warning, TEXT("Transform refused: unknown view '%s' (Shots, Zones); keeping the current view."), *View.Left(40));
		return;
	}
	UE_LOG(LogCCShotChart, Log, TEXT("%s: Transform to %s"), *GetName(), *CurrentView);
	ViewTarget = Target;
	if (!IsShowing())
	{
		// Off air: no one sees it move, so it's simply there next time.
		ViewAmount = Target;
		ApplyLayout();
		return;
	}
	StartAnimation();
}

void ACCShotChart::RefreshContent()
{
	const FCCPalette& P = Palette();

	PlayerText->SetText(FText::FromString(ShownPlayer.ToUpper()));
	KickerText->SetText(FText::FromString(bDataDelayed ? DelayedText : FString(TEXT("SHOT CHART"))));
	ApplyTextStyle(KickerText, bDataDelayed ? P.Delayed : P.AccentInk);
	if (MIDs.Num() == CCShotChart::MidCount)
	{
		ApplyShapeColor(TopEdge, MIDs[CCShotChart::MidTopEdge], bDataDelayed ? P.Delayed : P.Accent);
	}

	ApplyMarkerColors();
	for (int32 T = 0; T < 2; ++T)
	{
		TArray<FString> Parts;
		if (ShownTeams.IsValidIndex(T))
		{
			ShownTeams[T].ParseIntoArray(Parts, TEXT("|"), false);
		}
		TeamNameTexts[T]->SetText(FText::FromString(Parts.Num() == 5 ? Parts[0] : FString()));
		TeamStatTexts[T]->SetText(FText::FromString(Parts.Num() == 5 ? FString::Printf(TEXT("FG %s   3PT %s   FT %s"), *Parts[2], *Parts[3], *Parts[4]) : FString()));
	}

	FGText->SetText(FText::FromString(ShownFG));
	ThreeText->SetText(FText::FromString(ShownThreePT));
	FTText->SetText(FText::FromString(ShownFT));

	for (int32 Index = 0; Index < MaxStackLabels; ++Index)
	{
		StackLabels[Index]->SetText(FText::FromString(StackSpots.IsValidIndex(Index) ? StackSpots[Index].Value : FString()));
	}
	if (StackSpots.Num() > MaxStackLabels)
	{
		UE_LOG(LogCCShotChart, Warning, TEXT("%d stacked spots; only the first %d get a made/attempted label."), StackSpots.Num(), MaxStackLabels);
	}

	ApplyLayout();
}

bool ACCShotChart::TickAnimation(float DeltaSeconds)
{
	PopElapsed += DeltaSeconds;
	if (ViewAmount != ViewTarget)
	{
		const float Step = DeltaSeconds / FMath::Max(TransformSeconds, 0.1f);
		ViewAmount = ViewTarget > ViewAmount ? FMath::Min(ViewTarget, ViewAmount + Step) : FMath::Max(ViewTarget, ViewAmount - Step);
	}
	ApplyLayout();
	return PopElapsed < PulseSeconds || ViewAmount != ViewTarget;
}

// ---------------------------------------------------------------------------
// Look

void ACCShotChart::ApplyLook()
{
	using namespace CCShotChart;
	const FCCPalette& P = Palette();

	MIDs.SetNum(MidCount);
	ApplyShapeColor(CardPanel, MIDs[MidCard], P.Panel);
	ApplyShapeColor(TopEdge, MIDs[MidTopEdge], bDataDelayed ? P.Delayed : P.Accent);
	ApplyShapeColor(StatDivider, MIDs[MidDivider], P.Edge);
	ApplyShapeColor(CourtFloor, MIDs[MidFloor], P.PanelDeep);
	ApplyShapeColor(CourtLines, MIDs[MidLines], P.CourtLine);
	ApplyMarkerColors();
	ApplyShapeColor(ReplayPlate, MIDs[MidReplayPlate], P.Panel);
	ApplyShapeColor(ReplayFrame, MIDs[MidReplayFrame], P.Accent);
	ApplyShapeColor(ReplayDot, MIDs[MidReplayDot], P.Accent);

	ApplyTextStyle(PlayerText, P.Text);
	ApplyTextStyle(KickerText, bDataDelayed ? P.Delayed : P.AccentInk);
	for (UTextRenderComponent* Text : { LegendMadeText.Get(), LegendMissText.Get(), LegendThreeText.Get(), FGLabel.Get(), ThreeLabel.Get(), FTLabel.Get(), FTNote.Get() })
	{
		ApplyTextStyle(Text, P.TextDim);
	}
	for (UTextRenderComponent* Text : { FGText.Get(), ThreeText.Get(), FTText.Get(), ReplayText.Get() })
	{
		ApplyTextStyle(Text, P.Text);
	}
	for (UTextRenderComponent* Label : StackLabels)
	{
		ApplyTextStyle(Label, P.Text);
	}
	for (int32 T = 0; T < 2; ++T)
	{
		ApplyTextStyle(TeamNameTexts[T], P.Text);
		ApplyTextStyle(TeamStatTexts[T], P.Text);
	}
	for (UTextRenderComponent* Label : ZoneLabels)
	{
		ApplyTextStyle(Label, P.Text);
		Label->SetHorizSpacingAdjust(1.f);
	}

	PlayerText->SetHorizSpacingAdjust(1.5f);
	KickerText->SetHorizSpacingAdjust(3.f);
	FGLabel->SetHorizSpacingAdjust(2.f);
	ThreeLabel->SetHorizSpacingAdjust(2.f);
	FTLabel->SetHorizSpacingAdjust(2.f);
	ReplayText->SetHorizSpacingAdjust(4.f);

	LegendMadeText->SetText(FText::FromString(TEXT("MADE")));
	LegendMissText->SetText(FText::FromString(TEXT("MISSED")));
	LegendThreeText->SetText(FText::FromString(TEXT("3-PT ATTEMPT")));
	FGLabel->SetText(FText::FromString(TEXT("FG")));
	ThreeLabel->SetText(FText::FromString(TEXT("3PT")));
	FTLabel->SetText(FText::FromString(TEXT("FT")));
	FTNote->SetText(FText::FromString(TEXT("NO COURT LOCATION")));
	ReplayText->SetText(FText::FromString(ReplayTagText));

	RebuildCourtLines();
}

void ACCShotChart::ApplyMarkerColors()
{
	using namespace CCShotChart;
	if (MIDs.Num() != MidCount)
	{
		return;
	}
	const FCCPalette& P = Palette();
	const bool bTeams = IsTeamMode();
	// One player: made in the accent, missed in the miss colour. Two teams: each team's markers in its colour
	// (made = disc, missed = X either way), and the shape key in plain text colour.
	const FColor A = bTeams ? ShownTeamColors[0] : P.Accent;
	const FColor AMiss = bTeams ? ShownTeamColors[0] : P.Miss;
	const FColor B = bTeams ? ShownTeamColors[1] : P.Accent;
	const FColor BMiss = bTeams ? ShownTeamColors[1] : P.Miss;
	ApplyShapeColor(MadeDiscs, MIDs[MidMade], A);
	ApplyShapeColor(MissBars, MIDs[MidMiss], AMiss);
	ApplyShapeColor(MadeRings, MIDs[MidMadeRing], A);
	ApplyShapeColor(MissRings, MIDs[MidMissRing], AMiss);
	ApplyShapeColor(MadeDiscsB, MIDs[MidMadeB], B);
	ApplyShapeColor(MissBarsB, MIDs[MidMissB], BMiss);
	ApplyShapeColor(MadeRingsB, MIDs[MidMadeRingB], B);
	ApplyShapeColor(MissRingsB, MIDs[MidMissRingB], BMiss);
	ApplyShapeColor(PulseRing, MIDs[MidPulse], bTeams ? P.Text : P.Accent);
	ApplyShapeColor(LegendDisc, MIDs[MidLegendDisc], bTeams ? P.Text : P.Accent);
	ApplyShapeColor(LegendMiss, MIDs[MidLegendMiss], bTeams ? P.Text : P.Miss);
	ApplyShapeColor(LegendRing, MIDs[MidLegendRing], P.TextDim);
	ApplyShapeColor(TeamSwatches[0], MIDs[MidSwatch0], ShownTeamColors[0]);
	ApplyShapeColor(TeamSwatches[1], MIDs[MidSwatch1], ShownTeamColors[1]);
}

// ---------------------------------------------------------------------------
// Geometry helpers

FVector ACCShotChart::CourtToPivot(float XFt, float YFt, float Lift) const
{
	// Pivot sits on the half-court line's centre; screen-right is -Y, toward the baseline is +Z.
	const float S = CourtWidthPx / CCShotChart::CourtWidthFt;
	return FVector(Lift, (CCShotChart::HoopX - XFt) * S, (CCShotChart::HalfCourtY - YFt) * S);
}

void ACCShotChart::AddSegment(UInstancedStaticMeshComponent* ISM, const FVector& A, const FVector& B, float Width, float Depth)
{
	const FVector D = B - A;
	const float Length = FMath::Sqrt(D.Y * D.Y + D.Z * D.Z);
	if (Length <= KINDA_SMALL_NUMBER || Width <= 0.f)
	{
		return;
	}
	// Rotating about X by the segment's angle turns the cube's local Y onto the segment.
	const FQuat Rotation(FVector::XAxisVector, FMath::Atan2(D.Z, D.Y));
	// A little overlap so chains of segments (arcs) close at the joints.
	const FVector Scale(Depth, Length + Width * 0.5f, Width);
	ISM->AddInstance(FTransform(Rotation, (A + B) * 0.5f, Scale / CCShotChart::CubeSize));
}

void ACCShotChart::AddRing(UInstancedStaticMeshComponent* ISM, const FVector& Centre, float Radius, float Width, float Depth, int32 Segments)
{
	for (int32 Index = 0; Index < Segments; ++Index)
	{
		const float A0 = UE_TWO_PI * Index / Segments;
		const float A1 = UE_TWO_PI * (Index + 1) / Segments;
		AddSegment(ISM, Centre + FVector(0.f, Radius * FMath::Cos(A0), Radius * FMath::Sin(A0)),
			Centre + FVector(0.f, Radius * FMath::Cos(A1), Radius * FMath::Sin(A1)), Width, Depth);
	}
}

void ACCShotChart::AddCross(UInstancedStaticMeshComponent* ISM, const FVector& Centre, float HalfSize, float Width, float Depth)
{
	AddSegment(ISM, Centre + FVector(0.f, -HalfSize, -HalfSize), Centre + FVector(0.f, HalfSize, HalfSize), Width, Depth);
	AddSegment(ISM, Centre + FVector(0.f, -HalfSize, HalfSize), Centre + FVector(0.f, HalfSize, -HalfSize), Width, Depth);
}

void ACCShotChart::RebuildCourtLines()
{
	using namespace CCShotChart;

	CourtLines->ClearInstances();
	const float Lift = 0.3f;
	const float W = LineThickness;
	const float Depth = 0.4f;

	auto Line = [&](float X0, float Y0, float X1, float Y1)
	{
		AddSegment(CourtLines, CourtToPivot(X0, Y0, Lift), CourtToPivot(X1, Y1, Lift), W, Depth);
	};
	// Arc around (Cx, Cy) from angle A0 to A1 (radians, in court feet: +y away from the baseline).
	auto Arc = [&](float Cx, float Cy, float R, float A0, float A1, int32 Segments)
	{
		for (int32 Index = 0; Index < Segments; ++Index)
		{
			const float T0 = FMath::Lerp(A0, A1, float(Index) / Segments);
			const float T1 = FMath::Lerp(A0, A1, float(Index + 1) / Segments);
			Line(Cx + R * FMath::Cos(T0), Cy + R * FMath::Sin(T0), Cx + R * FMath::Cos(T1), Cy + R * FMath::Sin(T1));
		}
	};

	const float B = BaselineY;
	const float H = HalfCourtY;

	// Boundary: baseline, sidelines, half-court line.
	Line(0.f, B, CourtWidthFt, B);
	Line(CourtWidthFt, B, CourtWidthFt, H);
	Line(CourtWidthFt, H, 0.f, H);
	Line(0.f, H, 0.f, B);

	// Lane (16 ft wide) and free-throw circle (r 6).
	Line(17.f, B, 17.f, FreeThrowY);
	Line(17.f, FreeThrowY, 33.f, FreeThrowY);
	Line(33.f, FreeThrowY, 33.f, B);
	Arc(HoopX, FreeThrowY, 6.f, 0.f, UE_TWO_PI, 36);

	// Backboard (4 ft in from the baseline) and rim.
	Line(22.f, -1.25f, 28.f, -1.25f);
	Arc(HoopX, 0.f, 0.75f, 0.f, UE_TWO_PI, 12);

	// Restricted area (r 4), on the court side of the hoop.
	Arc(HoopX, 0.f, 4.f, 0.f, UE_PI, 18);

	// Three-point line: straight corners (22 ft) up to where they meet the 23.75 ft arc.
	const float CornerY = FMath::Sqrt(ThreeR * ThreeR - (HoopX - CornerX) * (HoopX - CornerX));
	Line(CornerX, B, CornerX, CornerY);
	Line(CourtWidthFt - CornerX, B, CourtWidthFt - CornerX, CornerY);
	const float CornerAngle = FMath::Acos((HoopX - CornerX) / ThreeR);
	Arc(HoopX, 0.f, ThreeR, CornerAngle, UE_PI - CornerAngle, 60);

	// Centre circle, the half on this side.
	Arc(HoopX, H, 6.f, UE_PI, UE_TWO_PI, 18);
}

void ACCShotChart::RebuildMarkers(float MarkerAmount)
{
	MadeDiscs->ClearInstances();
	MissBars->ClearInstances();
	MadeRings->ClearInstances();
	MissRings->ClearInstances();
	PulseRing->ClearInstances();
	MadeDiscsB->ClearInstances();
	MissBarsB->ClearInstances();
	MadeRingsB->ClearInstances();
	MissRingsB->ClearInstances();

	const float R = MarkerRadius;
	const float Floor = 0.5f;

	// Pop for the newest shot: 0 -> 1.3 -> 1 over PopSeconds.
	float Pop = 1.f;
	if (PopSeconds > 0.f && PopElapsed < PopSeconds)
	{
		const float T = PopElapsed / PopSeconds;
		Pop = T < 0.6f ? FMath::Lerp(0.f, 1.3f, T / 0.6f) : FMath::Lerp(1.3f, 1.f, (T - 0.6f) / 0.4f);
	}

	// Shots -> Zones: eased; each marker glides to its area's spot and shrinks away, the area's ring grows.
	const float V = ViewAmount <= 0.f ? 0.f : ViewAmount >= 1.f ? 1.f : ViewAmount * ViewAmount * (3.f - 2.f * ViewAmount);
	if (MarkerAmount > 0.f)
	{
		for (const FCCShot& Shot : ShownShots)
		{
			const bool bNewest = Shot.Seq == LastPopSeq;
			const float Scale = MarkerAmount * (bNewest ? Pop : 1.f) * (1.f - V);
			if (Scale <= 0.001f)
			{
				continue;
			}
			const FVector2D To = Zones.IsValidIndex(ZoneOf(Shot)) ? Zones[ZoneOf(Shot)].Spot : FVector2D(Shot.X, Shot.Y);
			const FVector2D At = FMath::Lerp(FVector2D(Shot.X, Shot.Y), To, V);

			const bool bB = Shot.Team == 1;
			if (Shot.bMade)
			{
				const FVector Centre = CourtToPivot(At.X, At.Y, Floor + MarkerHeight * 0.5f);
				const FVector DiscScale(2.f * R * Scale / CCShotChart::CubeSize, 2.f * R * Scale / CCShotChart::CubeSize, FMath::Max(MarkerHeight, 0.1f) / CCShotChart::CubeSize);
				(bB ? MadeDiscsB : MadeDiscs)->AddInstance(FTransform(CCShotChart::CylinderFacingViewer(), Centre, DiscScale));
			}
			else
			{
				AddCross(bB ? MissBarsB : MissBars, CourtToPivot(At.X, At.Y, Floor + MarkerHeight * 0.5f), R * Scale, MissStroke, FMath::Max(MarkerHeight, 0.1f));
			}

			if (Shot.Value == 3)
			{
				AddRing(Shot.bMade ? (bB ? MadeRingsB : MadeRings) : (bB ? MissRingsB : MissRings), CourtToPivot(At.X, At.Y, Floor + 0.5f), (R + RingGap) * Scale, RingStroke, 1.f);
			}
		}
		// The areas: a ring sized by attempts grows at each area's spot.
		if (V > 0.f)
		{
			for (const FZone& Z : Zones)
			{
				if (Z.Att > 0)
				{
					const float RZ = (R + 6.f * FMath::Sqrt(float(Z.Att))) * V * MarkerAmount;
					AddRing(MadeRings, CourtToPivot(Z.Spot.X, Z.Spot.Y, Floor + 0.5f), RZ, RingStroke + 1.f, 1.f, 40);
				}
			}
		}

		// Expanding ring around the newest shot, thinning as it grows.
		const FCCShot* Newest = ShownShots.FindByPredicate([this](const FCCShot& S) { return S.Seq == LastPopSeq; });
		if (Newest && V <= 0.f && PulseSeconds > 0.f && PopElapsed < PulseSeconds)
		{
			const float T = PopElapsed / PulseSeconds;
			const float Ease = 1.f - FMath::Pow(1.f - T, 2.f);
			AddRing(PulseRing, CourtToPivot(Newest->X, Newest->Y, Floor + MarkerHeight + 1.f),
				R * (1.4f + 2.2f * Ease), FMath::Lerp(4.f, 0.5f, T), 1.f, 32);
		}
	}

	// made/attempted beside stacked spots, on the floor.
	for (int32 Index = 0; Index < MaxStackLabels; ++Index)
	{
		UTextRenderComponent* Label = StackLabels[Index];
		const bool bUsed = StackSpots.IsValidIndex(Index);
		if (bUsed)
		{
			const FVector2D Spot = StackSpots[Index].Key;
			Label->SetRelativeLocation(CourtToPivot(Spot.X, Spot.Y, Floor + MarkerHeight + 1.f) + FVector(0.f, -(R + RingGap + 10.f), 0.f));
		}
		Label->SetRelativeRotation(FRotator::ZeroRotator);
		// The label lies on the tilted floor: foreshortened (cos CourtTilt) and further off by perspective (measured
		// 20-22 px for 24 on air), so it is drawn 1.2x larger to read at 24 px or more.
		Label->SetWorldSize(FMath::Max(StackTextSize, MinTextPx) * 1.2f);
		Label->SetHorizontalAlignment(EHTA_Left);
		Label->SetVerticalAlignment(EVRTA_TextCenter);
		Label->SetRelativeScale3D(FVector(1.f, 1.f, FMath::Max(MarkerAmount, CCShotChart::MinScale)));
		// Spot counts belong to the Shots view: gone as soon as the markers start to move.
		Label->SetVisibility(bUsed && MarkerAmount > 0.f && V <= 0.f && IsShowing());
	}

	// The areas' made/attempted, counting up with the morph (letters at full size throughout: they never shrink).
	for (int32 Index = 0; Index < ZoneLabels.Num(); ++Index)
	{
		UTextRenderComponent* Label = ZoneLabels[Index];
		const bool bUsed = Zones.IsValidIndex(Index) && Zones[Index].Att > 0;
		if (bUsed)
		{
			const FZone& Z = Zones[Index];
			const int32 M = FMath::RoundToInt(Z.Made * V), A = FMath::RoundToInt(Z.Att * V);
			Label->SetText(FText::FromString(FString::Printf(TEXT("%s %d/%d"), *Z.Name, M, A)));
			const float RZ = R + 6.f * FMath::Sqrt(float(Z.Att));
			const float PxPerFt = CourtWidthPx / CCShotChart::CourtWidthFt;
			Label->SetWorldSize(FMath::Max(ZoneTextSize, MinTextPx) * 1.2f);   // on the tilted floor, as the spot counts
			if (Index == 3 || Index == 4)
			{
				// A corner's: under its ring, starting at its sideline (nothing else is near the corners).
				const float Below = (RZ + 16.f) / PxPerFt;
				Label->SetRelativeLocation(CourtToPivot(Index == 3 ? 1.5f : 48.5f, Z.Spot.Y + Below, Floor + MarkerHeight + 1.f));
			}
			else
			{
				// The areas down the middle are stacked about 9 ft apart: a label under its ring ran into the next ring,
				// so it sits beside its own ring, on the ring's centre line, clear of the ring by 12 px.
				const float Gap = RZ + RingStroke + 12.f;
				Label->SetRelativeLocation(CourtToPivot(Z.Spot.X + Gap / PxPerFt, Z.Spot.Y, Floor + MarkerHeight + 1.f));
				FitTextWidth(Label, CardWidth * 0.5f - 16.f - Gap);
			}
		}
		Label->SetRelativeRotation(FRotator::ZeroRotator);
		Label->SetHorizontalAlignment(Index == 4 ? EHTA_Right : EHTA_Left);
		Label->SetVerticalAlignment(EVRTA_TextCenter);
		Label->SetRelativeScale3D(FVector::OneVector);
		Label->SetVisibility(bUsed && V > 0.f && MarkerAmount > 0.f && IsShowing());
	}
}

// ---------------------------------------------------------------------------
// Layout

void ACCShotChart::PlaceTextStaged(UTextRenderComponent* Text, float X, float Y, float Size, float Amount, bool bVisible, EHorizTextAligment Align) const
{
	PlaceText(Text, X, Y, Size, CCShotChart::LayerText);
	Text->SetHorizontalAlignment(Align);
	// Opaque text can't fade, so it unfolds vertically about its centre line.
	Text->SetRelativeScale3D(FVector(1.f, 1.f, FMath::Max(Amount, CCShotChart::MinScale)));
	Text->SetVisibility(bVisible && Amount > 0.f && IsShowing());
}

void ACCShotChart::ApplyLayout()
{
	using namespace CCShotChart;

	const float W = CardWidth;
	const float CardAmt = StageAmount(0.f, CardEnd);
	const float TextAmt = StageAmount(TextStart, TextEnd);
	const float CourtAmt = StageAmount(CourtStart, CourtEnd);
	const float MarkerAmt = StageAmount(MarkersStart, 1.f);

	// Card grows down from its top edge; 3 px accent (or delayed amber) edge on top.
	PlaceBox(CardPanel, 0.f, 0.f, W, CardHeight * CardAmt, LayerPanel);
	PlaceBox(TopEdge, 0.f, 0.f, W, CardAmt > 0.f ? 3.f : 0.f, LayerBlocks);

	// Header.
	const float Pad = (W - CourtWidthPx) * 0.5f;
	PlayerText->SetWorldSize(PlayerTextSize);
	KickerText->SetWorldSize(KickerTextSize);
	const float KickerW = FitTextWidth(KickerText, W * 0.4f);
	FitTextWidth(PlayerText, W - 2.f * Pad - KickerW - 16.f);
	PlaceTextStaged(PlayerText, Pad, 34.f, PlayerTextSize, TextAmt, true, EHTA_Left);
	PlaceTextStaged(KickerText, W - Pad, 36.f, KickerTextSize, TextAmt, true, EHTA_Right);

	// Court: pivots on the half-court line's centre and swings up from edge-on to CourtTilt.
	const float S = CourtWidthPx / CourtWidthFt;
	const float CourtH = CourtLengthFt * S;
	const float CourtBottom = CourtTop + CourtH;
	const float TiltDeg = FMath::Lerp(90.f, CourtTilt, CourtAmt);
	// Leaning back, the far end would pass behind the opaque card: bring the pivot forward by the lean so the
	// baseline end rests on the card's surface and the half-court edge stands out toward the viewer.
	const float Lean = CourtH * FMath::Sin(FMath::DegreesToRadians(TiltDeg)) * FMath::Max(CourtAmt, MinScale);
	const FVector Surface = ToLocal(W * 0.5f, CourtBottom, LayerBlocks);
	FVector Pivot = Surface + FVector(Lean, 0.f, 0.f);
	float Fit = 1.f;
	FVector Camera;
	if (bAimCourtAtCamera && Lean > 0.f && FindProgramView(Camera) && Camera.X > Pivot.X + 1.f)
	{
		// Seen from the camera, the edge at Pivot is magnified by F about the camera's line of sight. Scaling the
		// court by 1/F and moving its edge by (Surface - Camera)(1/F - 1) puts it back where the flat edge would be.
		const float F = (Camera.X - Surface.X) / (Camera.X - Pivot.X);
		Fit = 1.f / F;
		Pivot.Y += (Surface.Y - Camera.Y) * (Fit - 1.f);
		Pivot.Z += (Surface.Z - Camera.Z) * (Fit - 1.f);
	}
	CourtPivot->SetRelativeLocation(Pivot);
	// Rotating about -Y leans the baseline end (+Z) away from the viewer (-X).
	CourtPivot->SetRelativeRotation(FQuat(FVector::YAxisVector, -FMath::DegreesToRadians(TiltDeg)));
	CourtPivot->SetRelativeScale3D(FVector(FMath::Max(CourtAmt, MinScale) * Fit));
	CourtFloor->SetRelativeLocation(FVector(-0.3f, 0.f, CourtH * 0.5f));
	CourtFloor->SetRelativeRotation(FRotator::ZeroRotator);
	CourtFloor->SetRelativeScale3D(FVector(0.4f, CourtWidthPx, CourtH) / CubeSize);

	RebuildMarkers(MarkerAmt);

	// Legend.
	const float LegendY = CourtBottom + 26.f;
	const float LegendR = 7.f * TextAmt;
	LegendDisc->SetRelativeLocation(ToLocal(Pad + 10.f, LegendY, LayerText));
	LegendDisc->SetRelativeRotation(CylinderFacingViewer());
	LegendDisc->SetRelativeScale3D(FVector(2.f * LegendR, 2.f * LegendR, 2.f) / CubeSize);
	LegendDisc->SetVisibility(TextAmt > 0.f && IsShowing());
	LegendMiss->ClearInstances();
	LegendRing->ClearInstances();
	if (TextAmt > 0.f)
	{
		AddCross(LegendMiss, ToLocal(Pad + 130.f, LegendY, LayerText), LegendR, 3.f, 1.f);
		AddRing(LegendRing, ToLocal(Pad + 260.f, LegendY, LayerText), 11.f * TextAmt, 2.f, 1.f);
	}
	for (UTextRenderComponent* Text : { LegendMadeText.Get(), LegendMissText.Get(), LegendThreeText.Get() })
	{
		Text->SetWorldSize(LegendTextSize);
	}
	PlaceTextStaged(LegendMadeText, Pad + 26.f, LegendY, LegendTextSize, TextAmt, true, EHTA_Left);
	PlaceTextStaged(LegendMissText, Pad + 146.f, LegendY, LegendTextSize, TextAmt, true, EHTA_Left);
	PlaceTextStaged(LegendThreeText, Pad + 280.f, LegendY, LegendTextSize, TextAmt, true, EHTA_Left);
	// Zones view: one key, for the areas' rings (switched at the morph's halfway point).
	const bool bZoneKey = ViewAmount >= 0.5f;
	LegendMadeText->SetText(FText::FromString(TEXT("MADE")));
	LegendThreeText->SetText(FText::FromString(bZoneKey ? TEXT("AREA: MADE/ATTEMPTED (RING GROWS WITH ATTEMPTS)") : TEXT("3-PT ATTEMPT")));
	if (bZoneKey)
	{
		LegendDisc->SetVisibility(false);
		LegendMadeText->SetVisibility(false);
		LegendMissText->SetVisibility(false);
		LegendMiss->ClearInstances();
		LegendRing->ClearInstances();
		if (TextAmt > 0.f)
		{
			AddRing(LegendRing, ToLocal(Pad + 12.f, LegendY, LayerText), 11.f * TextAmt, 2.f, 1.f);
		}
		PlaceTextStaged(LegendThreeText, Pad + 32.f, LegendY, LegendTextSize, TextAmt, true, EHTA_Left);
	}

	// Two teams: the shape key reads MADE / MISSED / 3-PT ATTEMPT in plain colour, then one row per team:
	// a swatch in its colour, its name, and its FG / 3PT / FT. The one-player stats block is hidden.
	const bool bTeams = IsTeamMode();
	if (bTeams && !bZoneKey)
	{
		LegendMadeText->SetText(FText::FromString(TEXT("MADE")));
		LegendMissText->SetText(FText::FromString(TEXT("MISSED")));
		LegendThreeText->SetText(FText::FromString(TEXT("3-PT ATTEMPT")));
	}
	for (int32 T = 0; T < 2; ++T)
	{
		const float RowY = LegendY + 42.f + 38.f * T;
		const bool bRow = bTeams && TextAmt > 0.f && IsShowing();
		TeamSwatches[T]->SetRelativeLocation(ToLocal(Pad + 10.f, RowY, LayerText));
		TeamSwatches[T]->SetRelativeRotation(CylinderFacingViewer());
		TeamSwatches[T]->SetRelativeScale3D(FVector(20.f * TextAmt, 20.f * TextAmt, 2.f) / CubeSize);
		TeamSwatches[T]->SetVisibility(bRow);
		TeamNameTexts[T]->SetWorldSize(TeamRowTextSize);
		TeamStatTexts[T]->SetWorldSize(TeamRowTextSize);
		TeamNameTexts[T]->SetHorizSpacingAdjust(1.5f);
		TeamStatTexts[T]->SetHorizSpacingAdjust(1.5f);
		PlaceTextStaged(TeamNameTexts[T], Pad + 30.f, RowY, TeamRowTextSize, TextAmt, bTeams, EHTA_Left);
		PlaceTextStaged(TeamStatTexts[T], W - Pad, RowY, TeamRowTextSize, TextAmt, bTeams, EHTA_Right);
		TeamNameTexts[T]->SetVisibility(bRow);
		TeamStatTexts[T]->SetVisibility(bRow);
	}
	for (UTextRenderComponent* Text : { FGLabel.Get(), FGText.Get(), ThreeLabel.Get(), ThreeText.Get(), FTLabel.Get(), FTText.Get(), FTNote.Get() })
	{
		Text->SetVisibility(!bTeams && TextAmt > 0.f && IsShowing());
	}
	StatDivider->SetVisibility(!bTeams && IsShowing());
	if (!bTeams)
	{
	// Stats: FG and 3PT, a divider, then FT with its note.
	const float LabelY = LegendY + 32.f;
	const float ValueY = LabelY + 40.f;
	const float NoteY = ValueY + 38.f;
	const float DividerX = Pad + 340.f;
	for (UTextRenderComponent* Text : { FGText.Get(), ThreeText.Get(), FTText.Get() })
	{
		Text->SetWorldSize(StatValueTextSize);
		FitTextWidth(Text, 160.f);
	}
	PlaceTextStaged(FGLabel, Pad, LabelY, StatLabelTextSize, TextAmt, true, EHTA_Left);
	PlaceTextStaged(FGText, Pad, ValueY, StatValueTextSize, TextAmt, true, EHTA_Left);
	PlaceTextStaged(ThreeLabel, Pad + 170.f, LabelY, StatLabelTextSize, TextAmt, true, EHTA_Left);
	PlaceTextStaged(ThreeText, Pad + 170.f, ValueY, StatValueTextSize, TextAmt, true, EHTA_Left);
	PlaceBox(StatDivider, DividerX, LabelY - 10.f, 2.f, (NoteY + 8.f - (LabelY - 10.f)) * TextAmt, LayerBlocks);
	PlaceTextStaged(FTLabel, DividerX + 18.f, LabelY, StatLabelTextSize, TextAmt, true, EHTA_Left);
	PlaceTextStaged(FTText, DividerX + 18.f, ValueY, StatValueTextSize, TextAmt, true, EHTA_Left);
	PlaceTextStaged(FTNote, DividerX + 18.f, NoteY, NoteTextSize, TextAmt, true, EHTA_Left);
	}

	// REPLAY tag above the card's top-right corner: always drawn with the card.
	const float TagW = 180.f;
	const float TagH = ReplayTagHeight;
	const float TagX = W - TagW;
	const float TagY = -TagH - ReplayTagGap;
	const float TagHNow = TagH * CardAmt;
	const float TagTop = TagY + (TagH - TagHNow) * 0.5f;
	PlaceBox(ReplayPlate, TagX, TagTop, TagW, TagHNow, LayerBlocks);
	ReplayFrame->ClearInstances();
	if (CardAmt > 0.f)
	{
		const float L = TagX + 1.f, Rt = TagX + TagW - 1.f, T = TagTop + 1.f, Bm = TagTop + TagHNow - 1.f;
		AddSegment(ReplayFrame, ToLocal(L, T, LayerText), ToLocal(Rt, T, LayerText), 2.f, 0.5f);
		AddSegment(ReplayFrame, ToLocal(Rt, T, LayerText), ToLocal(Rt, Bm, LayerText), 2.f, 0.5f);
		AddSegment(ReplayFrame, ToLocal(Rt, Bm, LayerText), ToLocal(L, Bm, LayerText), 2.f, 0.5f);
		AddSegment(ReplayFrame, ToLocal(L, Bm, LayerText), ToLocal(L, T, LayerText), 2.f, 0.5f);
	}
	ReplayText->SetWorldSize(ReplayTextSize);
	const float ReplayW = FitTextWidth(ReplayText, TagW - 50.f);
	const float GroupX = TagX + (TagW - (12.f + 10.f + ReplayW)) * 0.5f;
	const float TagCentreY = TagY + TagH * 0.5f;
	ReplayDot->SetRelativeLocation(ToLocal(GroupX + 6.f, TagCentreY, LayerText));
	ReplayDot->SetRelativeRotation(CylinderFacingViewer());
	ReplayDot->SetRelativeScale3D(FVector(12.f * CardAmt, 12.f * CardAmt, 1.f) / CubeSize);
	ReplayDot->SetVisibility(CardAmt > 0.f && IsShowing());
	PlaceTextStaged(ReplayText, GroupX + 22.f, TagCentreY, ReplayTextSize, CardAmt, true, EHTA_Left);
}

bool ACCShotChart::FindProgramView(FVector& OutLocal) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	// The program frame: the camera rig's (so a camera move doesn't drag the court along), else ProgramCamera's.
	for (TActorIterator<ACCCameraRig> It(World); It; ++It)
	{
		if (It->bHasProgramFrame)
		{
			OutLocal = GetActorTransform().InverseTransformPosition(It->ProgramLocation);
			return true;
		}
	}
	for (TActorIterator<ACameraActor> It(World); It; ++It)
	{
		bool bProgram = It->GetName().StartsWith(TEXT("ProgramCamera"));
#if WITH_EDITOR
		bProgram = bProgram || It->GetActorLabel() == TEXT("ProgramCamera");
#endif
		if (bProgram)
		{
			OutLocal = GetActorTransform().InverseTransformPosition(It->GetActorLocation());
			return true;
		}
	}
	return false;
}
