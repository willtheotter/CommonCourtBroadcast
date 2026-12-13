#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "Components/TextRenderComponent.h"
#include "CCPassChart.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

/** One pass attempt as sent: air yards and direction (both empty = no location), result and passing yards. */
struct FCCPassAttempt
{
	bool bHasLocation = false;
	int32 Band = 0;      // 0 behind the line, 1 = 0-9, 2 = 10-19, 3 = 20+
	int32 Direction = 0; // 0 left, 1 middle, 2 right
	TCHAR Result = 'I';  // C complete, T complete for a TD, I incomplete, X intercepted
	int32 Yards = 0;
	int32 Seq = 0;
	bool IsComplete() const { return Result == 'C' || Result == 'T'; }
};

/**
 * Pass chart for a Classic replay (card slot, 600x740 plus a REPLAY tag above it):
 *
 *   PATRICK MAHOMES                    KC  PASS CHART      header (DATA DELAYED replaces the kicker)
 *   AIR YDS      LEFT       MIDDLE      RIGHT
 *   20+        [ 1/3 ]    [ 1/2 ]     [ 3/6 ]               each zone: cmp/att, yards, one marker per attempt
 *   10-19      [ 2/3 ]    [ 1/1 ]     [ 2/2 ]
 *   0-9        [ 5/5 ]    [ 4/7 ]     [ 7/9 ]
 *   LOS ───────────────────────────────────────            line of scrimmage
 *   BEHIND     [ 4/4 ]    [  -  ]     [ 3/4 ]
 *   ■ Complete  □ Incomplete  ★ TD  ✕ INT
 *   Zones by air yards and direction, not exact spots.
 *   CMP/ATT 33/46   YDS 478   TD 6   INT 3        NO LOCATION 0
 *   Play-by-play data: nflverse ..., CC BY 4.0            credit (required: the data's licence asks for it)
 *
 * Markers are shapes, not only colours: filled square = complete, open square = incomplete, star = TD,
 * X = interception. An attempt the data gives no location for is counted, never placed.
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Pass Chart"))
class COMMONCOURTBROADCAST_API ACCPassChart : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	static constexpr int32 NumBands = 4;
	static constexpr int32 NumDirections = 3;
	static constexpr int32 NumZones = NumBands * NumDirections;
	static constexpr int32 MarkersPerZone = 16;

	ACCPassChart();

	/**
	 * Sets the whole chart in one call.
	 *  - Passer (required), Team (e.g. "KC").
	 *  - Attempts: "air|direction|result|yards|seq": air yards (whole number; empty = no location),
	 *    direction left/middle/right (empty = no location; air and direction are both given or both empty),
	 *    result C (complete), T (complete, touchdown), I (incomplete), X (intercepted), passing yards (completions
	 *    only; 0 otherwise), seq > 0.
	 *  - Latest: seq of the newest attempt (its zone is outlined), or 0.
	 *  - CmpAtt "33-46", Yards, TD, INT: the official totals.
	 *  - Credit: the data credit line (required).
	 * Refused (logged, nothing changes) if Passer or Credit is empty, CmpAtt isn't "made-attempted", or the
	 * attempts (plotted + no location) don't add up to the official totals. An invalid attempt is dropped with
	 * a warning, so it also refuses the update: the chart never shows numbers that don't add up.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "PassChart")
	void UpdatePassChart(const FString& Passer, const FString& Team, const TArray<FString>& Attempts, int32 Latest,
		const FString& CmpAtt, int32 Yards, int32 TD, int32 INT, const FString& Credit);

	/**
	 * Animates the chart between its two views of the same attempts, over TransformSeconds (a morph, never a cut):
	 *  - "Grid": the 12 zones by air yards and direction (the default).
	 *  - "Depth": SHORT (behind the line and 0-9), MEDIUM (10-19), DEEP (20+): each band's zones widen into one,
	 *    the markers move into the band's rows and the middle numbers count from the zone's to the band's.
	 * Refused (logged, nothing changes) for any other view. New data keeps the current view.
	 */
	UFUNCTION(BlueprintCallable, Category = "PassChart")
	void Transform(const FString& View);

	/** Read-back: "Grid" or "Depth" (where the last Transform is going); 0-1 between them. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	FString CurrentView = TEXT("Grid");

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	float ViewAmount = 0.f;

	/** The bands, deep to short: "DEEP|cmp/att|yards". They add up to the zones (and the totals less no-location). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	TArray<FString> ShownDepth;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PassChart|Animation", meta = (ClampMin = "0.1", Units = "s"))
	float TransformSeconds = 1.6f;

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UStaticMeshComponent> CardPanel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UStaticMeshComponent> TopEdge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UStaticMeshComponent> ScrimmageLine;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> ZoneBoxes;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TArray<TObjectPtr<UTextRenderComponent>> ZoneCountTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TArray<TObjectPtr<UTextRenderComponent>> ZoneYardsTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TArray<TObjectPtr<UTextRenderComponent>> BandTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TArray<TObjectPtr<UTextRenderComponent>> DirectionTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> CompleteMarks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> IncompleteMarks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> TDMarks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> INTMarks;

	/** Accent outline round the zone of the latest attempt, and round the REPLAY tag. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UInstancedStaticMeshComponent> Frames;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UStaticMeshComponent> ReplayPlate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UTextRenderComponent> ReplayText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UTextRenderComponent> PasserText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UTextRenderComponent> KickerText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UTextRenderComponent> AirYardsText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UTextRenderComponent> ScrimmageText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TArray<TObjectPtr<UTextRenderComponent>> LegendTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UTextRenderComponent> NoteText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UTextRenderComponent> TotalsText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UTextRenderComponent> NoLocationText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PassChart|Components")
	TObjectPtr<UTextRenderComponent> CreditText;

	// ---------- Layout (px) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PassChart|Layout", meta = (ClampMin = "100"))
	float CardWidth = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PassChart|Layout", meta = (ClampMin = "100"))
	float CardHeight = 740.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PassChart|Layout", meta = (ClampMin = "10"))
	float ReplayTagHeight = 52.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PassChart|Layout", meta = (ClampMin = "0"))
	float ReplayTagGap = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PassChart|Layout", meta = (ClampMin = "4"))
	float MarkerSize = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PassChart|Data", meta = (ClampMin = "1"))
	int32 MaxPasserLength = 22;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PassChart|Data", meta = (ClampMin = "1"))
	int32 MaxCreditLength = 80;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PassChart|Data")
	FString ReplayTagText = TEXT("REPLAY");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PassChart|Data")
	FString LegendNote = TEXT("Zones by air yards and direction, not exact spots.");

	// ---------- Latest received (held while data is delayed) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "PassChart|Data")
	FString PasserValue = TEXT("PASSER");

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "PassChart|Data")
	FString TeamValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "PassChart|Data")
	int32 AttemptsValue = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "PassChart|Data")
	FString CreditValue;

	// ---------- On screen (read-only, for checks) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	FString ShownPasser;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	FString ShownTeam;

	/** 12 entries, rows top to bottom (20+, 10-19, 0-9, behind), left to right: "band|direction|cmp/att|yards". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	TArray<FString> ShownZones;

	/** "cmp/att|yards|td|int". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	FString ShownTotals;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	int32 ShownNoLocation = 0;

	/** "band|direction" of the newest attempt, "no location", or "". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	FString ShownLatestZone;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	FString ShownCredit;

	/** Markers drawn on the field, by kind (the legend's four aren't counted). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	int32 MarkersComplete = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	int32 MarkersIncomplete = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	int32 MarkersTD = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	int32 MarkersINT = 0;

	/** Attempts in a zone past MarkersPerZone: counted in the zone's numbers, no marker. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PassChart|On Screen")
	int32 MarkersNotDrawn = 0;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(CardWidth, CardHeight); }
	virtual FBox2D GetLayoutBounds() const override;
	virtual void CommitLatestToShown() override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;
	virtual bool TickAnimation(float DeltaSeconds) override;

private:
	static const TCHAR* BandLabelText(int32 Band);
	float ViewTarget = 0.f;
	UInstancedStaticMeshComponent* MakeISM(const TCHAR* Name);
	void PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size, EHorizTextAligment Align) const;
	void AddSquare(UInstancedStaticMeshComponent* ISM, float CX, float CY, float Side, float AngleDeg) const;
	void AddSegment(UInstancedStaticMeshComponent* ISM, float X0, float Y0, float X1, float Y1, float Width) const;
	void AddFrame(float X, float Y, float W, float H, float Width) const;
	void AddMarker(TCHAR Result, float CX, float CY) const;

	static bool ParseWhole(const FString& In, int32& Out);
	static const TCHAR* BandName(int32 Band);
	static const TCHAR* DirectionName(int32 Direction);
	bool ParseAttempt(const FString& In, int32 Index, FCCPassAttempt& Out, bool bLog) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;

	TArray<FCCPassAttempt> LatestAttempts;
	int32 LatestSeq = 0;
	FString LatestTotals;

	TArray<FCCPassAttempt> ShownAttempts;
	int32 ShownLatestSeq = 0;
};
