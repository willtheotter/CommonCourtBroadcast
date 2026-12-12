#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "CCBaseballBug.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class UMaterialInstanceDynamic;

/**
 * Baseball score bug: the football bug's 760x72 row and 38 strip, with the game situation in place of the clock.
 *
 *   ┌─┬──────────────┬────┬┬─┬──────────────┬────┬──────────┬───────────┐
 *   │▌│ NYY          │  3 ││▌│ LAD          │  2 │  ▼ 10    │     ◆     │   72: stripe, name, runs,
 *   │ │              │    ││ │              │    │          │   ◆   ◆   │       inning (arrow: top/bottom),
 *   ├─┴──────────────┴────┴┴─┴──────────────┴────┴──────────┴──┬────────┤       bases (filled = runner)
 *   │ 0-0   ■ ■ □  2 OUTS                                       │ REPLAY │   38: count (B-S), outs, tag
 *   └──────────────────────────────────────────────────────────┴────────┘
 *
 * Every state is a shape as well as a colour: the inning arrow points up (top) or down (bottom), an occupied base
 * is a filled diamond and an empty one an outline, an out is a filled square and the rest outlines, and the outs
 * are also spelled out. Bug slot (one bug on air at a time). Data arrives through UpdateBaseballBug /
 * SetDataDelayed / TakeIn / TakeOut.
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Baseball Bug"))
class COMMONCOURTBROADCAST_API ACCBaseballBug : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	ACCBaseballBug();

	/**
	 * Sets everything in one call.
	 *  - AwayName / HomeName: required, trimmed to MaxNameLength with a warning.
	 *  - AwayRuns / HomeRuns: whole numbers 0–99, or empty before the first pitch.
	 *  - AwayColor / HomeColor: "#RRGGBB" stripe, or empty for neutral (invalid: neutral + warning).
	 *  - Inning 1–99 with Half "top" or "bottom"; Inning 0 for none.
	 *  - Status (e.g. "FINAL"): when set it takes the inning's place and the situation (count, outs, bases) is hidden.
	 *  - Outs 0–2, Balls 0–3, Strikes 0–2: the count before the next pitch.
	 *  - bOnFirst / bOnSecond / bOnThird: runners.
	 *  - Tag: e.g. "REPLAY", or "" for none.
	 * Refused (logged, nothing changes) if a name is empty, runs aren't 0–99, Inning isn't 0–99, an inning has no
	 * half, or outs, balls or strikes are out of range.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "BaseballBug")
	void UpdateBaseballBug(const FString& AwayName, const FString& AwayRuns, const FString& AwayColor,
		const FString& HomeName, const FString& HomeRuns, const FString& HomeColor,
		int32 Inning, const FString& Half, const FString& Status,
		int32 Outs, int32 Balls, int32 Strikes, bool bOnFirst, bool bOnSecond, bool bOnThird, const FString& Tag);

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UStaticMeshComponent> Panel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UStaticMeshComponent> TopEdge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UStaticMeshComponent> Strip;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UStaticMeshComponent> AwayStripe;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UStaticMeshComponent> HomeStripe;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UStaticMeshComponent> AwayRunsBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UStaticMeshComponent> HomeRunsBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UStaticMeshComponent> Divider;

	/** Inning arrow: a diamond with half of it covered, so it reads as a triangle. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UStaticMeshComponent> InningArrow;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UStaticMeshComponent> ArrowCover;

	/** First, second, third; each with a hole that makes it an outline when the base is empty. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> BaseMarks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> BaseHoles;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> OutMarks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> OutHoles;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UStaticMeshComponent> TagBlock;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UTextRenderComponent> AwayNameText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UTextRenderComponent> HomeNameText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UTextRenderComponent> AwayRunsText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UTextRenderComponent> HomeRunsText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UTextRenderComponent> InningText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UTextRenderComponent> StatusText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UTextRenderComponent> CountText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UTextRenderComponent> OutsText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UTextRenderComponent> DelayedCaption;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BaseballBug|Components")
	TObjectPtr<UTextRenderComponent> TagText;

	// ---------- Layout (px) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "100"))
	float BugWidth = 760.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "10"))
	float RowHeight = 72.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "10"))
	float StripHeight = 38.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "10"))
	float TeamCellWidth = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "10"))
	float RunsBoxWidth = 96.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "1"))
	float NameTextSize = 32.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "1"))
	float RunsTextSize = 46.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "1"))
	float InningTextSize = 38.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "1"))
	float StatusTextSize = 28.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "1"))
	float CountTextSize = 26.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "1"))
	float OutsTextSize = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "1"))
	float TagTextSize = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "1"))
	float DelayedTextSize = 14.f;

	/** Inning arrow, px across its base. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "4"))
	float ArrowSize = 22.f;

	/** One base, px across its points. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "4"))
	float BaseSize = 24.f;

	/** One out square, px. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "4"))
	float OutSize = 14.f;

	/** Outline width of an empty base or out, px. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Layout", meta = (ClampMin = "1"))
	float OutlineWidth = 3.f;

	// ---------- Data ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Data", meta = (ClampMin = "1"))
	int32 MaxNameLength = 12;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Data", meta = (ClampMin = "1"))
	int32 MaxStatusLength = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BaseballBug|Data", meta = (ClampMin = "1"))
	int32 MaxTagLength = 10;

	/** Latest values received (held while data is delayed). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	FString AwayNameValue = TEXT("AWAY");

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	FString AwayRunsValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	FString AwayColorValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	FString HomeNameValue = TEXT("HOME");

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	FString HomeRunsValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	FString HomeColorValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	int32 InningValue = 0;

	/** "top", "bottom" or "". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	FString HalfValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	FString StatusValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	int32 OutsValue = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	int32 BallsValue = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	int32 StrikesValue = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	bool bOnFirstValue = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	bool bOnSecondValue = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	bool bOnThirdValue = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "BaseballBug|Data")
	FString TagValue;

	// ---------- On screen (read-only, for checks) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "BaseballBug|On Screen")
	FString ShownAway;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "BaseballBug|On Screen")
	FString ShownAwayRuns;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "BaseballBug|On Screen")
	FString ShownHome;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "BaseballBug|On Screen")
	FString ShownHomeRuns;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "BaseballBug|On Screen")
	FString ShownAwayStripe;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "BaseballBug|On Screen")
	FString ShownHomeStripe;

	/** "TOP 10", "BOT 10", the status ("FINAL"), or "". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "BaseballBug|On Screen")
	FString ShownInningLine;

	/** "1-2" (balls-strikes), or "" when the situation is hidden. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "BaseballBug|On Screen")
	FString ShownCount;

	/** "2 OUTS", "1 OUT", "0 OUTS", or "" when the situation is hidden. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "BaseballBug|On Screen")
	FString ShownOuts;

	/** Occupied bases: "1,2,3", "2", "" (none, or the situation is hidden). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "BaseballBug|On Screen")
	FString ShownBases;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "BaseballBug|On Screen")
	FString ShownTag;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(BugWidth, RowHeight + StripHeight); }
	virtual void CommitLatestToShown() override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;

private:
	/** bAtWord: cut at a word boundary when one fits (names). */
	FString TrimField(const FString& Value, int32 MaxLen, const TCHAR* Field, bool bLog, bool bAtWord = false) const;
	FColor ResolveStripe(const FString& Hex, const TCHAR* Side, bool bLog) const;
	static bool IsRuns(const FString& Runs);
	/** A square turned 45 degrees, Across px between its points, centred on (CX, CY). */
	void PlaceDiamond(UStaticMeshComponent* Box, float CX, float CY, float Across, int32 Layer) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;

	/** What the situation part shows (held while data is delayed). */
	bool bShownSituation = false;
	bool bShownTop = true;
	FString ShownInningNumber;
	int32 ShownOutCount = 0;
	bool bShownOn[3] = { false, false, false };

	FColor AwayStripeColor = FColor::Black;
	FColor HomeStripeColor = FColor::Black;
};
