#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "Components/TextRenderComponent.h"
#include "CCLeaderTower.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Racing leaderboard tower (tower slot, 400x530, down the left side):
 *
 *   DAYTONA 500                        [REPLAY]   title; tag plate when Tag is set
 *   FINAL · RUNNING ORDER                         kicker (DATA DELAYED replaces it)
 *    1  [11]  DENNY HAMLIN           LEADER       position, car number, driver, interval
 *    2  [78]  MARTIN TRUEX JR.       +0.010       a gap exactly as sent, never rounded
 *    3  [18]  KYLE BUSCH                          no gap in the data: blank
 *   ...
 *   32  [13]  CASEY MEARS            +1 LAP       laps down
 *   LEAD CHANGES 20                 1-10 OF 40    footer: lead changes, page
 *   Race data: Wikipedia, "2016 Daytona 500", CC BY-SA 4.0                 credit (required)
 *
 * Two modes, from what the data has:
 *  - ORDER: a running order (the official finish). Interval: LEADER for P1, the gap as sent, "+N LAPS", or blank.
 *  - LED: drivers ranked by laps led so far (the data has only the leader of each lap, not the running order).
 *    Interval: "N LAPS".
 * Ten rows a page; Page picks which ten. The Highlight car's row gets an accent outline.
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Leader Tower"))
class COMMONCOURTBROADCAST_API ACCLeaderTower : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	static constexpr int32 RowsPerPage = 10;
	static constexpr int32 MaxRows = 60;

	ACCLeaderTower();

	/**
	 * Sets the whole tower in one call.
	 *  - Mode: "ORDER" or "LED".
	 *  - Title (required), e.g. "DAYTONA 500".
	 *  - Lap, Laps: lap shown and race distance (0 <= Lap <= Laps, 1 <= Laps <= 999). Lap = Laps in ORDER reads FINAL.
	 *  - Rows: "pos|car|driver|gap|laps_down|laps_led", positions 1..N in order.
	 *      ORDER: gap empty or digits.digits greater than 0 (never 0: no false tie); laps_down >= 0; not both a gap
	 *             and laps down; P1 has neither; gaps and laps down never decrease down the order.
	 *      LED:   gap empty and laps_down 0; laps_led >= 1, never increasing down the order, adding up to at most Lap.
	 *  - Page: 0-based page of ten rows.
	 *  - LeadChanges >= 0. Highlight: a car number to outline, or "".
	 *  - Tag: e.g. "REPLAY", or "". Credit: the data's credit line (required).
	 * Refused (logged, nothing changes) on any rule above, a repeated car number, a car number that isn't 1-3 digits,
	 * an empty driver, or more than 60 rows. Long driver names trim at a word boundary (with a warning).
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "LeaderTower")
	void UpdateLeaderTower(const FString& Mode, const FString& Title, int32 Lap, int32 Laps, const TArray<FString>& Rows, int32 Page,
		int32 LeadChanges, const FString& Highlight, const FString& Tag, const FString& Credit);

	/**
	 * "Finish": the tower's top rows fly into the photo finish card (the level's CC Photo Finish). The card comes
	 * in with its rows held back (if it isn't on air yet); once its panel is in, each top row's number, car plate
	 * and driver glide across and grow to the card's size, the card's rows take over where they land, and the tower
	 * goes out. Refused (logged, nothing changes) unless the tower is on air with the card's rows in the same order
	 * (position and car) as the tower's first rows, i.e. the same finish.
	 * "Rows": back to the plain tower view (off air: the next take-in shows every row).
	 */
	UFUNCTION(BlueprintCallable, Category = "LeaderTower")
	void Transform(const FString& View);

	/** Read-back: "Rows", "Finish" (flying) or "Flown" (landed; the tower goes out). 0-1 across the flight. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeaderTower|On Screen")
	FString CurrentView = TEXT("Rows");

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeaderTower|On Screen")
	float ViewAmount = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LeaderTower|Animation", meta = (ClampMin = "0.1", Units = "s"))
	float TransformSeconds = 1.4f;

	virtual bool IsHandingOffTo(const ACCGraphicBase* Other) const override;

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TObjectPtr<UStaticMeshComponent> Panel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TObjectPtr<UStaticMeshComponent> TopEdge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TObjectPtr<UStaticMeshComponent> HeaderBlock;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TObjectPtr<UStaticMeshComponent> Divider;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TObjectPtr<UStaticMeshComponent> TagPlate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> CarPlates;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TObjectPtr<UInstancedStaticMeshComponent> Frames;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TArray<TObjectPtr<UTextRenderComponent>> PosTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TArray<TObjectPtr<UTextRenderComponent>> CarTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TArray<TObjectPtr<UTextRenderComponent>> DriverTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TArray<TObjectPtr<UTextRenderComponent>> IntervalTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TObjectPtr<UTextRenderComponent> TitleText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TObjectPtr<UTextRenderComponent> KickerText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TObjectPtr<UTextRenderComponent> TagText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TObjectPtr<UTextRenderComponent> LeadChangesText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TObjectPtr<UTextRenderComponent> PageText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TObjectPtr<UTextRenderComponent> EmptyText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeaderTower|Components")
	TObjectPtr<UTextRenderComponent> CreditText;

	// ---------- Layout (px) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LeaderTower|Layout", meta = (ClampMin = "100"))
	float TowerWidth = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LeaderTower|Layout", meta = (ClampMin = "100"))
	float TowerHeight = 530.f;

	// ---------- Data ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LeaderTower|Data", meta = (ClampMin = "1"))
	int32 MaxDriverLength = 20;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LeaderTower|Data", meta = (ClampMin = "1"))
	int32 MaxTitleLength = 24;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LeaderTower|Data", meta = (ClampMin = "1"))
	int32 MaxCreditLength = 80;

	// ---------- Latest received (held while data is delayed) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "LeaderTower|Data")
	FString ModeValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "LeaderTower|Data")
	int32 LapValue = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "LeaderTower|Data")
	int32 RowsValue = 0;

	// ---------- On screen (read-only, for checks) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeaderTower|On Screen")
	FString ShownMode;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeaderTower|On Screen")
	FString ShownTitle;

	/** "FINAL · RUNNING ORDER", "LAP 57/200 · LAPS LED" (DATA DELAYED isn't read back here). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeaderTower|On Screen")
	FString ShownKicker;

	/** The page's rows as drawn: "pos|car|DRIVER|interval", e.g. "2|78|MARTIN TRUEX JR.|+0.010". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeaderTower|On Screen")
	TArray<FString> ShownRows;

	/** "1-10 OF 40". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeaderTower|On Screen")
	FString ShownPage;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeaderTower|On Screen")
	int32 ShownLeadChanges = 0;

	/** The outlined row's car number, or "" if none is on this page. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeaderTower|On Screen")
	FString ShownHighlight;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeaderTower|On Screen")
	FString ShownTag;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeaderTower|On Screen")
	FString ShownCredit;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(TowerWidth, TowerHeight); }
	virtual void CommitLatestToShown() override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;
	virtual bool TickAnimation(float DeltaSeconds) override;

private:
	TWeakObjectPtr<class ACCPhotoFinish> FinishCard;
	int32 FlyRows = 0;
	float FlyElapsed = 0.f;
	float FlyDelay = 0.f;
	bool bRowsFlown = false;

	struct FRow
	{
		int32 Pos = 0;
		FString Car;
		FString Driver;
		FString Interval;
	};

	void PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size, EHorizTextAligment Align) const;
	void AddSegment(float X0, float Y0, float X1, float Y1, float Width) const;
	void AddFrame(float X, float Y, float W, float H, float Width) const;
	FString TrimNamed(const FString& In, int32 MaxLen, const TCHAR* Field) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;

	FString LatestTitle, LatestHighlight, LatestTag, LatestCredit;
	int32 LatestLaps = 0, LatestPage = 0, LatestLeadChanges = 0;
	TArray<FRow> LatestRows;

	int32 ShownLap = 0, ShownLaps = 0, ShownPageIndex = 0, ShownTotal = 0;
	TArray<FRow> ShownAll;
};
