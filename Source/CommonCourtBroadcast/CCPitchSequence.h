#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "Components/TextRenderComponent.h"
#include "CCPitchSequence.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * One at-bat, pitch by pitch, for a Classic replay (card slot, 640x500 plus a REPLAY tag above it):
 *
 *   FREDDIE FREEMAN                            LAD  AT BAT    batter; DATA DELAYED replaces the kicker
 *   VS NESTOR CORTES  NYY                                     pitcher
 *   BOT 10 · 2 OUTS · BASES LOADED · NYY 3, LAD 2             situation
 *   ───────────────────────────────────────────────────
 *   1   ●  X  IN PLAY                              0-0        number, shape + letter, what it was, count after
 *   ...
 *   HOME RUN · 4 RUNS SCORE                     COUNT 0-0     the result (empty while the at-bat goes on)
 *   □ BALL  ■ CALLED STRIKE  ◆ SWINGING  ✕ FOUL  ● IN PLAY     legend: the same shapes
 *   The information used here was obtained free of charge ... (Retrosheet's notice, in full)
 *
 * Count tracker (right of the rows, while they fit one column: every at-bat in the data does): an empty strike-zone
 * outline, ball / strike / out lights (filled = on) for the count after the latest pitch and the outs when the at-bat
 * began, the latest pitch's result, and "Pitch locations not in the data." No dot or mark is ever drawn in the zone:
 * Retrosheet records what each pitch was, not where it crossed the plate.
 *
 * Shapes, not only colours: open square = ball (B, and I, P, V), filled square = called strike (C, and A, K),
 * diamond = swinging strike (S, and M, Q), cross = foul (F, and R, L, T, O), accent disc = in play or hit by pitch
 * (X, Y, H, and U). The letter beside it is the pitch's code. Pitch speed, type and location are never shown:
 * the data has none.
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Pitch Sequence"))
class COMMONCOURTBROADCAST_API ACCPitchSequence : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxRows = 16;
	static constexpr int32 RowsPerColumn = 8;

	ACCPitchSequence();

	/**
	 * Sets the whole card in one call.
	 *  - Batter, Pitcher (required) and their teams' on-air codes.
	 *  - Situation: one line (e.g. "BOT 10 · 2 OUTS · BASES LOADED · NYY 3, LAD 2"), or "".
	 *  - Pitches: the at-bat's pitch codes in order, one per entry (Retrosheet's letters: B C S F X ...).
	 *  - Count: "balls-strikes" after the last pitch; the card works the count out itself and refuses a mismatch.
	 *  - Result: what the at-bat ended in ("HOME RUN · 4 RUNS SCORE"), or "" while it goes on.
	 *  - Outs: outs when the at-bat began, 0-2 (the tracker's out lights).
	 *  - Credit: the data's notice (required).
	 * Refused (logged, nothing changes) if a name or Credit is empty, a code is unknown, a pitch comes after the
	 * at-bat was over (ball four, strike three, in play, hit by pitch), Count doesn't match the pitches, or Outs isn't
	 * 0-2.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "PitchSequence")
	void UpdatePitchSequence(const FString& Batter, const FString& BatterTeam, const FString& Pitcher, const FString& PitcherTeam,
		const FString& Situation, const TArray<FString>& Pitches, const FString& Count, const FString& Result, const FString& Credit,
		int32 Outs);

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UStaticMeshComponent> CardPanel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UStaticMeshComponent> TopEdge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UStaticMeshComponent> Divider;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UStaticMeshComponent> ReplayPlate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UInstancedStaticMeshComponent> BallMarks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UInstancedStaticMeshComponent> CalledMarks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UInstancedStaticMeshComponent> SwingingMarks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UInstancedStaticMeshComponent> FoulMarks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UInstancedStaticMeshComponent> InPlayMarks;

	/** Accent outline round the newest pitch's row, and round the REPLAY tag. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UInstancedStaticMeshComponent> Frames;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TArray<TObjectPtr<UTextRenderComponent>> NumberTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TArray<TObjectPtr<UTextRenderComponent>> CodeTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TArray<TObjectPtr<UTextRenderComponent>> WhatTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TArray<TObjectPtr<UTextRenderComponent>> CountTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TArray<TObjectPtr<UTextRenderComponent>> LegendTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UTextRenderComponent> BatterText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UTextRenderComponent> KickerText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UTextRenderComponent> PitcherText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UTextRenderComponent> SituationText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UTextRenderComponent> EmptyText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UTextRenderComponent> MoreText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UTextRenderComponent> ResultText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UTextRenderComponent> CountText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UTextRenderComponent> CreditText1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UTextRenderComponent> CreditText2;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UTextRenderComponent> ReplayText;

	/** Count tracker: the zone outline (never anything inside it), lights on and off, B/S/O labels, last pitch, note. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UInstancedStaticMeshComponent> ZoneLines;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UInstancedStaticMeshComponent> LightsOn;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UInstancedStaticMeshComponent> LightsOff;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TArray<TObjectPtr<UTextRenderComponent>> LightLabels;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UTextRenderComponent> LastPitchText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PitchSequence|Components")
	TObjectPtr<UTextRenderComponent> LocationSourceNote;

	// ---------- Layout (px) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PitchSequence|Layout", meta = (ClampMin = "100"))
	float CardWidth = 640.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PitchSequence|Layout", meta = (ClampMin = "100"))
	float CardHeight = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PitchSequence|Layout", meta = (ClampMin = "10"))
	float ReplayTagHeight = 52.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PitchSequence|Layout", meta = (ClampMin = "0"))
	float ReplayTagGap = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PitchSequence|Layout", meta = (ClampMin = "4"))
	float MarkerSize = 18.f;

	// ---------- Data ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PitchSequence|Data", meta = (ClampMin = "1"))
	int32 MaxNameLength = 24;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PitchSequence|Data", meta = (ClampMin = "1"))
	int32 MaxSituationLength = 60;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PitchSequence|Data", meta = (ClampMin = "1"))
	int32 MaxResultLength = 40;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PitchSequence|Data", meta = (ClampMin = "1"))
	int32 MaxCreditLength = 200;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PitchSequence|Data")
	FString ReplayTagText = TEXT("REPLAY");

	// ---------- Latest received (held while data is delayed) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "PitchSequence|Data")
	FString BatterValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "PitchSequence|Data")
	FString PitcherValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "PitchSequence|Data")
	int32 PitchesValue = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "PitchSequence|Data")
	FString ResultValue;

	// ---------- On screen (read-only, for checks) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	FString ShownBatter;

	/** "Nestor Cortes|NYY". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	FString ShownPitcher;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	FString ShownSituation;

	/** One per pitch: "n|code|what|count after", e.g. "1|X|IN PLAY|0-0". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	TArray<FString> ShownPitches;

	/** Count after the last pitch, "0-0". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	FString ShownCount;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	FString ShownResult;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	FString ShownCredit;

	/** Markers drawn in the rows, by shape (the legend's aren't counted). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	int32 MarkersBall = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	int32 MarkersCalled = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	int32 MarkersSwinging = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	int32 MarkersFoul = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	int32 MarkersInPlay = 0;

	/** The tracker as drawn: "B2 S1 O2|CALLED STRIKE" (lights on per row, last pitch); "" when it isn't drawn. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	FString ShownTracker;

	/** Marks drawn inside the strike zone: always 0 (the data has no locations). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	int32 ZoneMarks = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	int32 ShownOuts = 0;

	/** Pitches past MaxRows: counted in the count, listed as "+n MORE", no row. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PitchSequence|On Screen")
	int32 RowsNotDrawn = 0;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(CardWidth, CardHeight); }
	virtual FBox2D GetLayoutBounds() const override;
	virtual void CommitLatestToShown() override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;

private:
	/** What a pitch code is: its words, its shape (0 ball, 1 called, 2 swinging, 3 foul, 4 in play) and count effect. */
	struct FPitchKind
	{
		const TCHAR* What;
		int32 Shape;
		TCHAR Effect; // 'b' ball, 's' strike, 'f' foul (a strike until two), 'e' ends the at-bat, 'n' none
	};
	static const FPitchKind* KindOf(TCHAR Code);

	UInstancedStaticMeshComponent* MakeISM(const TCHAR* Name, UStaticMesh* Mesh);
	void PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size, EHorizTextAligment Align) const;
	void AddSquare(UInstancedStaticMeshComponent* ISM, float CX, float CY, float Side, float AngleDeg) const;
	void AddSegment(UInstancedStaticMeshComponent* ISM, float X0, float Y0, float X1, float Y1, float Width) const;
	void AddFrame(float X, float Y, float W, float H, float Width) const;
	void AddMarker(int32 Shape, float CX, float CY) const;
	FString TrimNamed(const FString& In, int32 MaxLen, const TCHAR* Field, bool bAtWord) const;

	int32 LatestOuts = 0;
	void PlaceTracker(bool bShow);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;

	FString LatestBatterTeam, LatestPitcherTeam, LatestSituation, LatestCredit, LatestCount;
	TArray<FString> LatestRows;

	FString ShownBatterTeam;
	TArray<int32> ShownShapes;
};
