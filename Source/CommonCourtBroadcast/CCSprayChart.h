#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "Components/TextRenderComponent.h"
#include "CCSprayChart.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

/** One batted ball as sent: who hit it, the result, and where (angle and depth; both empty = no location). */
struct FCCBattedBall
{
	FString Batter;
	FString Result;       // 1B, 2B, 3B, HR, OUT, FC, E
	bool bHasLocation = false;
	float Angle = 0.f;    // degrees from straight-away centre: negative toward the left-field line, +-45 = the lines
	float Depth = 0.f;    // 0 = home plate, 1 = the outfield fence (of this generic field)
	FString Zone;         // the source's zone code, for read-backs only (e.g. "9D")
	int32 Seq = 0;
	bool IsHit() const { return Result == TEXT("1B") || Result == TEXT("2B") || Result == TEXT("3B") || Result == TEXT("HR"); }
};

/**
 * Spray chart for a Classic replay (card slot, 600x740 plus a REPLAY tag above it):
 *
 *   FREDDIE FREEMAN                    LAD  SPRAY CHART      header (DATA DELAYED replaces the kicker)
 *                   FIELD NOT TO SCALE
 *               .-~~~~~~~~~~~~~~~~-.                         generic field: fence arc, foul lines, infield diamond
 *             /    ●HR        ◆2B    \                       one marker per ball in play, at its zone's centre
 *            /   □      □        □    \
 *                  \     ◇     /
 *                    \   ⌂   /
 *   ■ 1B  ◆ 2B  ✦ 3B  ● HR  □ OUT
 *   Spots are zone centres from the play-by-play, not measured.
 *   BIP 59   H 17   1B 10  2B 3  3B 2  HR 2       NO LOCATION 0
 *   The information used here was obtained free of charge from and is copyrighted by Retrosheet. ...
 *
 * Hits are filled shapes with their letter beside them (square 1B, diamond 2B, star 3B, disc HR); every other ball
 * in play is an open square (FC and E also get their letters). A ball with no location is counted, never placed.
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Spray Chart"))
class COMMONCOURTBROADCAST_API ACCSprayChart : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxLabels = 40;

	ACCSprayChart();

	/**
	 * Sets the whole chart in one call.
	 *  - Team: on-air code of the batting team ("LAD"), or "" for both teams.
	 *  - Batter: show only this batter's balls ("Freddie Freeman"), or "" for all.
	 *  - Balls: "batter|result|angle|depth|zone|seq": result 1B, 2B, 3B, HR, OUT, FC or E; angle -60..60 and depth
	 *    0..1.2 (both empty = no location); zone the source's code (read-back only); seq > 0.
	 *  - Latest: seq of the newest ball (outlined), or 0.
	 *  - BIP, Singles, Doubles, Triples, HomeRuns: the totals for the balls shown (after the Batter filter).
	 *  - Credit: the data's notice (required).
	 * Refused (logged, nothing changes) if Credit is empty, a total is negative, or the shown balls (plotted + no
	 * location) don't add up to the totals. An invalid ball is dropped with a warning, so it refuses the update too.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "SprayChart")
	void UpdateSprayChart(const FString& Team, const FString& Batter, const TArray<FString>& Balls, int32 Latest,
		int32 BIP, int32 Singles, int32 Doubles, int32 Triples, int32 HomeRuns, const FString& Credit);

	/**
	 * Animates the chart between its two views of the same balls, over TransformSeconds (a morph, never a cut):
	 *  - "Balls": each ball in play where it landed (the default).
	 *  - "Totals": every ball flies off the field into its hit type's column (1B, 2B, 3B, HR, OUT), stacked four
	 *    wide, and each column's count counts up under it. The columns add up to the balls plotted.
	 * Refused (logged, nothing changes) for any other view. New data keeps the current view.
	 */
	UFUNCTION(BlueprintCallable, Category = "SprayChart")
	void Transform(const FString& View);

	/** Read-back: "Balls" or "Totals" (where the last Transform is going); 0-1 between them. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	FString CurrentView = TEXT("Balls");

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	float ViewAmount = 0.f;

	/** The columns: "1B 9", "2B 3", "3B 0", "HR 2", "OUT 21" (balls with a location). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	TArray<FString> ShownTypeTotals;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SprayChart|Animation", meta = (ClampMin = "0.1", Units = "s"))
	float TransformSeconds = 1.6f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TArray<TObjectPtr<UTextRenderComponent>> TypeTexts;

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UStaticMeshComponent> CardPanel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UStaticMeshComponent> TopEdge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UStaticMeshComponent> ReplayPlate;

	/** Fence arc, foul lines, infield diamond. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> FieldLines;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> SingleMarks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> DoubleMarks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> TripleMarks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> HomeRunMarks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> OutMarks;

	/** Accent outline round the newest ball, and round the REPLAY tag. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> Frames;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TArray<TObjectPtr<UTextRenderComponent>> BallLabels;

	/** A dark chip behind each ball label, over the markers, so the letters read wherever they land. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> BallChips;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TArray<TObjectPtr<UTextRenderComponent>> LegendTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UTextRenderComponent> TitleText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UTextRenderComponent> KickerText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UTextRenderComponent> ScaleText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UTextRenderComponent> NoteText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UTextRenderComponent> TotalsText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UTextRenderComponent> NoLocationText;

	/** The credit on two lines (the Retrosheet notice is long). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UTextRenderComponent> CreditText1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UTextRenderComponent> CreditText2;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SprayChart|Components")
	TObjectPtr<UTextRenderComponent> ReplayText;

	// ---------- Layout (px) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SprayChart|Layout", meta = (ClampMin = "100"))
	float CardWidth = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SprayChart|Layout", meta = (ClampMin = "100"))
	float CardHeight = 740.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SprayChart|Layout", meta = (ClampMin = "10"))
	float ReplayTagHeight = 52.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SprayChart|Layout", meta = (ClampMin = "0"))
	float ReplayTagGap = 12.f;

	/** Home plate (px in the card) and the fence's distance from it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SprayChart|Layout")
	FVector2D HomePlate = FVector2D(300.f, 586.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SprayChart|Layout", meta = (ClampMin = "50"))
	float FenceRadius = 372.f;

	/** The bases' distance from home, as a share of the fence radius. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SprayChart|Layout", meta = (ClampMin = "0.05", ClampMax = "0.9"))
	float BaseDepth = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SprayChart|Layout", meta = (ClampMin = "4"))
	float MarkerSize = 13.f;

	// ---------- Data ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SprayChart|Data", meta = (ClampMin = "1"))
	int32 MaxTitleLength = 22;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SprayChart|Data", meta = (ClampMin = "1"))
	int32 MaxCreditLength = 200;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SprayChart|Data")
	FString ReplayTagText = TEXT("REPLAY");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SprayChart|Data")
	FString ScaleNote = TEXT("FIELD NOT TO SCALE");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SprayChart|Data")
	FString LegendNote = TEXT("Spots are zone centres from the play-by-play, not measured.");

	// ---------- Latest received (held while data is delayed) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "SprayChart|Data")
	FString TeamValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "SprayChart|Data")
	FString BatterValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "SprayChart|Data")
	int32 BallsValue = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "SprayChart|Data")
	FString CreditValue;

	// ---------- On screen (read-only, for checks) ----------

	/** The header: the batter, "LAD BATTERS", or "ALL BATTERS". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	FString ShownTitle;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	FString ShownTeam;

	/** "bip|1b|2b|3b|hr|not hits" for the balls shown. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	FString ShownCounts;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	int32 ShownNoLocation = 0;

	/** "batter|result|zone" of the newest ball, or "". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	FString ShownLatestBall;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	FString ShownCredit;

	/** Markers drawn on the field, by shape (the legend's aren't counted). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	int32 MarkersSingle = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	int32 MarkersDouble = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	int32 MarkersTriple = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	int32 MarkersHomeRun = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	int32 MarkersOpen = 0;

	/** Letters drawn beside markers; past MaxLabels a marker gets none (counted here). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "SprayChart|On Screen")
	int32 LabelsNotDrawn = 0;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(CardWidth, CardHeight); }
	virtual FBox2D GetLayoutBounds() const override;
	virtual void CommitLatestToShown() override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;
	virtual bool TickAnimation(float DeltaSeconds) override;

private:
	float ViewTarget = 0.f;
	static int32 TypeIndex(const FString& Result);
	UInstancedStaticMeshComponent* MakeISM(const TCHAR* Name, UStaticMesh* Mesh);
	void PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size, EHorizTextAligment Align) const;
	void AddSquare(UInstancedStaticMeshComponent* ISM, float CX, float CY, float Side, float AngleDeg) const;
	void AddSegment(UInstancedStaticMeshComponent* ISM, float X0, float Y0, float X1, float Y1, float Width) const;
	void AddFrame(float X, float Y, float W, float H, float Width) const;
	/** Draws one marker; returns the shape index (0 1B, 1 2B, 2 3B, 3 HR, 4 open). */
	int32 AddMarker(const FString& Result, float CX, float CY) const;
	FVector2D FieldPoint(float AngleDeg, float Depth) const;

	static bool ParseNumber(const FString& In, float& Out);
	bool ParseBall(const FString& In, int32 Index, FCCBattedBall& Out, bool bLog) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CylinderMesh;

	TArray<FCCBattedBall> LatestBalls;
	int32 LatestSeq = 0;
	FString LatestCounts;

	TArray<FCCBattedBall> ShownBalls;
	int32 ShownLatestSeq = 0;
	FString ShownTotalsLine;
};
