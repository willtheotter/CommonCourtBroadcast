#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "Components/TextRenderComponent.h"
#include "CCShotChart.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

/** One field-goal attempt, in the timeline's frame: feet, hoop at (25, 0), x across (0–50), y away from the baseline. */
struct FCCShot
{
	float X = 0.f;
	float Y = 0.f;
	bool bMade = false;
	int32 Value = 2;
	int32 Seq = 0;
	/** 0 or 1: which of the two teams (UpdateTeamShotChart); always 0 for one player's chart. */
	int32 Team = 0;
};

/**
 * Shot chart for a Classic replay, after the web app's shot-chart template (600x740 box), with the
 * half court in 3D:
 *
 *   KOBE BRYANT                SHOT CHART          header (DATA DELAYED replaces the kicker)
 *   [ half court, drawn to NBA scale, tilted back ]  lines are thin slabs; markers stand off the floor
 *   ● Made   ✕ Missed   ◯ 3-pt attempt             legend
 *   FG 28-46     3PT 7-13   |   FT 18-20           FT have no court location, so they're a counter
 *
 * Made = filled disc, missed = X (shape, not just colour), 3-point attempts get a ring. Several attempts on
 * one spot get a made/attempted label. The newest shot pops in with an expanding ring. A REPLAY tag above
 * the card is always drawn: this graphic only ever shows a replayed game.
 *
 * Shots are plotted exactly where the data puts them; anything off the half court is dropped, never moved.
 * Data arrives through UpdateShotChart / SetDataDelayed / TakeIn / TakeOut (Remote Control).
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Shot Chart"))
class COMMONCOURTBROADCAST_API ACCShotChart : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxStackLabels = 8;

	ACCShotChart();

	/**
	 * Sets the whole chart in one call. Shots are "x|y|made|value|seq" (feet; made 0/1; value 2/3).
	 * Latest is the seq of the newest shot (it pops in), or 0 for none. FG / ThreePT / FT are "made-attempted".
	 * Refused (logged, nothing changes) if Player is empty, a counter isn't "made-attempted", or FG / 3PT
	 * don't match the shots plotted. Invalid or off-court shots are dropped with a warning, then the counters
	 * must still match, so a dropped shot also refuses the update.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "ShotChart")
	void UpdateShotChart(const FString& Player, const TArray<FString>& Shots, int32 Latest, const FString& FG, const FString& ThreePT, const FString& FT);

	/**
	 * Animates the chart between its two views of the same shots, over TransformSeconds (a morph, never a cut):
	 *  - "Shots": every shot where the data puts it (the default).
	 *  - "Zones": each marker glides to its area's spot on the court and shrinks away while a ring grows there and
	 *    the area's made/attempted counts up: RIM (within 4 ft of the hoop), PAINT, MID-RANGE, LEFT / RIGHT
	 *    CORNER 3 (below the break), ABOVE THE BREAK 3. The areas add up to the FG line.
	 * Refused (logged, nothing changes) for any other view. New data keeps the current view.
	 */
	UFUNCTION(BlueprintCallable, Category = "ShotChart")
	void Transform(const FString& View);

	/**
	 * Both teams on one court (e.g. the last minutes of a game). Title is the header; Teams is exactly two
	 * "NAME|#RRGGBB|FG|3PT|FT" (counters made-attempted; the colour at least 3:1 against the panel); Shots are
	 * "x|y|made|value|seq|team" with team 0 or 1. Each team's markers take its colour, made = disc and missed = X
	 * as ever; the key below the court names both teams with their FG, 3PT and FT. Refused (logged, nothing
	 * changes) if a counter is malformed, a team's FG / 3PT don't match its plotted shots, or a colour is too
	 * dark. The Zones view is for one player's chart (returns to Shots). UpdateShotChart returns to one player.
	 */
	UFUNCTION(BlueprintCallable, Category = "ShotChart")
	void UpdateTeamShotChart(const FString& Title, const TArray<FString>& Teams, const TArray<FString>& Shots, int32 Latest);

	/** Details-panel button: pushes the values in ShotChart|Data through UpdateShotChart. */
	UFUNCTION(CallInEditor, Category = "ShotChart")
	void ApplyDataFromDetails();

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UStaticMeshComponent> CardPanel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UStaticMeshComponent> TopEdge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UStaticMeshComponent> StatDivider;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UTextRenderComponent> PlayerText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UTextRenderComponent> KickerText;

	/** The court: pivots on its half-court edge and tilts back by CourtTilt. Everything on the floor hangs off it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<USceneComponent> CourtPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UStaticMeshComponent> CourtFloor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> CourtLines;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> MadeDiscs;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> MissBars;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> MadeRings;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> MissRings;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> PulseRing;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TArray<TObjectPtr<UTextRenderComponent>> StackLabels;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UStaticMeshComponent> LegendDisc;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> LegendMiss;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> LegendRing;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UTextRenderComponent> LegendMadeText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UTextRenderComponent> LegendMissText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UTextRenderComponent> LegendThreeText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UTextRenderComponent> FGLabel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UTextRenderComponent> FGText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UTextRenderComponent> ThreeLabel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UTextRenderComponent> ThreeText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UTextRenderComponent> FTLabel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UTextRenderComponent> FTText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UTextRenderComponent> FTNote;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UStaticMeshComponent> ReplayPlate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> ReplayFrame;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UStaticMeshComponent> ReplayDot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UTextRenderComponent> ReplayText;

	/** The second team's markers (UpdateTeamShotChart); the first team uses MadeDiscs, MissBars and the rings. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> MadeDiscsB;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> MissBarsB;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> MadeRingsB;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> MissRingsB;

	/** The team key: a swatch, the name and the counters per team. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> TeamSwatches;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TArray<TObjectPtr<UTextRenderComponent>> TeamNameTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TArray<TObjectPtr<UTextRenderComponent>> TeamStatTexts;

	// ---------- Layout (px; 1 px = 1 unit) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "100"))
	float CardWidth = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "100"))
	float CardHeight = 740.f;

	/** Court drawn this wide; 50 ft across, so 560 px = 11.2 px per foot (the web's scale). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "100"))
	float CourtWidthPx = 560.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "0"))
	float CourtTop = 64.f;

	/** How far the court leans back from the card's plane, degrees (0 = flat like the web). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "0", ClampMax = "80"))
	float CourtTilt = 22.f;

	/**
	 * Aim the tilted court at ProgramCamera: the half-court edge stands out toward the viewer, so the camera sees it
	 * magnified and (the card being off centre) pushed outward, past the card and title safe. When on, the court is
	 * scaled and shifted about that edge so that, seen from the program frame, the edge lands exactly where the flat
	 * court's would: still tilted, inside the card. Uses the camera rig's program frame if there is one.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout")
	bool bAimCourtAtCamera = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "0.5"))
	float LineThickness = 2.f;

	/** Marker radius, px (the X spans the same box). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "2"))
	float MarkerRadius = 9.f;

	/** How far markers stand off the floor, px, so they read as objects on the court. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "0"))
	float MarkerHeight = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "0"))
	float RingGap = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "0.5"))
	float RingStroke = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "0.5"))
	float MissStroke = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "1"))
	float PlayerTextSize = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "1"))
	float KickerTextSize = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "1"))
	float StackTextSize = 23.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "1"))
	float LegendTextSize = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "1"))
	float StatLabelTextSize = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "1"))
	float StatValueTextSize = 52.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "1"))
	float NoteTextSize = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "1"))
	float ReplayTextSize = 26.f;

	/** REPLAY tag: height, and gap above the card. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "1"))
	float ReplayTagHeight = 52.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "0"))
	float ReplayTagGap = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "0", Units = "s"))
	float PopSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "0", Units = "s"))
	float PulseSeconds = 1.1f;

	/** Staged take-in: card grows down [0, CardEnd]; text [TextStart, TextEnd]; court swings up from edge-on [CourtStart, CourtEnd]; markers pop [MarkersStart, 1]. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float CardEnd = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float TextStart = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float TextEnd = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float CourtStart = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float CourtEnd = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float MarkersStart = 0.65f;

	// ---------- Data ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Data", meta = (ClampMin = "1"))
	int32 MaxPlayerLength = 24;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Data", meta = (ClampMin = "1"))
	int32 MaxShots = 100;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Data")
	FString ReplayTagText = TEXT("REPLAY");

	/** Latest values received (also editable here; press ApplyDataFromDetails to push them). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Data")
	FString PlayerValue = TEXT("PLAYER");

	/** "x|y|made|value|seq" per field-goal attempt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Data")
	TArray<FString> ShotsValue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Data")
	int32 LatestValue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Data")
	FString FGValue = TEXT("0-0");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Data")
	FString ThreePTValue = TEXT("0-0");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Data")
	FString FTValue = TEXT("0-0");

	/** UpdateTeamShotChart's teams, "NAME|#RRGGBB|FG|3PT|FT"; empty for one player's chart. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Data")
	TArray<FString> TeamsValue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "24"))
	float TeamRowTextSize = 26.f;

	// ---------- On screen (read-only, for checks) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "ShotChart|On Screen")
	FString ShownPlayer;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "ShotChart|On Screen")
	int32 ShownShotCount = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "ShotChart|On Screen")
	FString ShownFG;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "ShotChart|On Screen")
	FString ShownThreePT;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "ShotChart|On Screen")
	FString ShownFT;

	/** Read-back: both teams' key rows as shown, "NAME|#RRGGBB|FG|3PT|FT"; empty for one player's chart. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "ShotChart|On Screen")
	TArray<FString> ShownTeams;

	/** Spots with more than one attempt, as "x,y:made/attempted". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "ShotChart|On Screen")
	TArray<FString> ShownStacks;

	/** Read-back: "Shots" or "Zones" (where the last Transform is going), and the areas as "RIM 9/11". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "ShotChart|On Screen")
	FString CurrentView = TEXT("Shots");

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "ShotChart|On Screen")
	TArray<FString> ShownZones;

	/** Read-back: 0 = Shots, 1 = Zones; in between while a Transform runs. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "ShotChart|On Screen")
	float ViewAmount = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Animation", meta = (ClampMin = "0.1", Units = "s"))
	float TransformSeconds = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotChart|Layout", meta = (ClampMin = "18"))
	float ZoneTextSize = 26.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ShotChart|Components")
	TArray<TObjectPtr<UTextRenderComponent>> ZoneLabels;

	/** Seq of the last shot that popped in (0 = none yet). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "ShotChart|On Screen")
	int32 LastPopSeq = 0;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(CardWidth, CardHeight); }
	/** The card plus the REPLAY tag above it. */
	virtual FBox2D GetLayoutBounds() const override { return FBox2D(FVector2D(0.f, -ReplayTagHeight - ReplayTagGap), FVector2D(CardWidth, CardHeight)); }
	virtual void CommitLatestToShown() override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;
	virtual bool TickAnimation(float DeltaSeconds) override;

private:
	/** The program camera's place in this actor's local space (the rig's program frame if there is one). */
	bool FindProgramView(FVector& OutLocal) const;
	/** Parses shots; logs drops when bLog. */
	TArray<FCCShot> ParseShots(const TArray<FString>& In, bool bLog, bool bTeams = false) const;
	/** Team mode: the markers and swatches in the teams' colours; otherwise accent / miss. */
	void ApplyMarkerColors();
	bool IsTeamMode() const { return ShownTeams.Num() == 2; }
	FColor ShownTeamColors[2] = { FColor::White, FColor::White };

	/** "made-attempted" -> numbers; false if malformed. */
	static bool ParseMadeAtt(const FString& In, int32& Made, int32& Att);

	UInstancedStaticMeshComponent* MakeISM(const TCHAR* Name, UStaticMesh* Mesh, USceneComponent* Parent);
	UStaticMeshComponent* MakeMesh(const TCHAR* Name, UStaticMesh* Mesh, USceneComponent* Parent);

	/** Court (feet) -> CourtPivot local (px), Lift px off the floor toward the viewer. */
	FVector CourtToPivot(float XFt, float YFt, float Lift) const;

	/** One slab from A to B in the YZ plane of the component it is added to. */
	static void AddSegment(UInstancedStaticMeshComponent* ISM, const FVector& A, const FVector& B, float Width, float Depth);
	static void AddRing(UInstancedStaticMeshComponent* ISM, const FVector& Centre, float Radius, float Width, float Depth, int32 Segments = 24);
	static void AddCross(UInstancedStaticMeshComponent* ISM, const FVector& Centre, float HalfSize, float Width, float Depth);

	void RebuildCourtLines();
	/** The area a shot counts in (index into Zones). */
	int32 ZoneOf(const FCCShot& Shot) const;
	struct FZone { FString Name; FVector2D Spot; int32 Made = 0; int32 Att = 0; };
	TArray<FZone> Zones;
	float ViewTarget = 0.f;
	void RebuildMarkers(float MarkerAmount);
	void PlaceTextStaged(UTextRenderComponent* Text, float X, float Y, float Size, float Amount, bool bVisible, EHorizTextAligment Align) const;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;

	TArray<FCCShot> ShownShots;
	TArray<TPair<FVector2D, FString>> StackSpots;

	/** Seconds since the newest shot appeared; >= PulseSeconds when idle. */
	float PopElapsed = 1000.f;
};
