#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "CCFootballBug.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class UMaterialInstanceDynamic;

/**
 * Football score bug, after the web app's score-bug template (760x72 row) with a situation strip under it:
 *
 *   ┌─┬──────────────┬────┬┬─┬──────────────┬────┬────────────────┐
 *   │▌│ KC         ◆ │ 51 ││▌│ LA           │ 54 │  4TH   1:49     │   72: stripe, name, possession, score
 *   ├─┴──────────────┴────┴┴─┴──────────────┴────┴───────┬────────┤
 *   │ 1ST & 10                                           │ REPLAY │   38: down & distance, tag
 *   └────────────────────────────────────────────────────┴────────┘
 *
 * Possession is a diamond beside the team with the ball: a shape, not only a colour. Bug slot (it takes the
 * basketball score bug out). Data arrives through UpdateFootballBug / SetDataDelayed / TakeIn / TakeOut.
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Football Bug"))
class COMMONCOURTBROADCAST_API ACCFootballBug : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	ACCFootballBug();

	/**
	 * Sets everything in one call.
	 *  - AwayName / HomeName: required, trimmed to MaxNameLength with a warning.
	 *  - AwayScore / HomeScore: whole numbers 0–999, or empty before kickoff.
	 *  - AwayColor / HomeColor: "#RRGGBB" stripe, or empty for neutral (invalid: neutral + warning).
	 *  - Quarter ("1ST".."4TH", "OT") and Clock ("12:06"), or Status ("HALF", "FINAL") when there is no clock.
	 *  - Down 1–4 with Distance 1–99 (or bGoalToGo), or Down 0 for none (kickoffs, extra points, breaks).
	 *  - Possession: "away", "home" or "" (nobody).
	 *  - Tag: e.g. "REPLAY", or "" for none.
	 * Refused (logged, nothing changes) if a name is empty, a score isn't 0–999, Down is outside 0–4, a down has
	 * no distance, or Possession is something else.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "FootballBug")
	void UpdateFootballBug(const FString& AwayName, const FString& AwayScore, const FString& AwayColor,
		const FString& HomeName, const FString& HomeScore, const FString& HomeColor,
		const FString& Quarter, const FString& Clock, const FString& Status,
		int32 Down, int32 Distance, bool bGoalToGo, const FString& Possession, const FString& Tag);

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UStaticMeshComponent> Panel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UStaticMeshComponent> TopEdge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UStaticMeshComponent> Strip;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UStaticMeshComponent> AwayStripe;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UStaticMeshComponent> HomeStripe;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UStaticMeshComponent> AwayScoreBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UStaticMeshComponent> HomeScoreBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UStaticMeshComponent> Divider;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UStaticMeshComponent> AwayBall;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UStaticMeshComponent> HomeBall;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UStaticMeshComponent> TagBlock;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UTextRenderComponent> AwayNameText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UTextRenderComponent> HomeNameText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UTextRenderComponent> AwayScoreText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UTextRenderComponent> HomeScoreText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UTextRenderComponent> QuarterText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UTextRenderComponent> ClockText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UTextRenderComponent> StatusText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UTextRenderComponent> DelayedCaption;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UTextRenderComponent> DownText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FootballBug|Components")
	TObjectPtr<UTextRenderComponent> TagText;

	// ---------- Layout (px) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Layout", meta = (ClampMin = "100"))
	float BugWidth = 760.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Layout", meta = (ClampMin = "10"))
	float RowHeight = 72.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Layout", meta = (ClampMin = "10"))
	float StripHeight = 38.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Layout", meta = (ClampMin = "10"))
	float TeamCellWidth = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Layout", meta = (ClampMin = "10"))
	float ScoreBoxWidth = 96.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Layout", meta = (ClampMin = "1"))
	float NameTextSize = 32.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Layout", meta = (ClampMin = "1"))
	float ScoreTextSize = 46.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Layout", meta = (ClampMin = "1"))
	float QuarterTextSize = 28.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Layout", meta = (ClampMin = "1"))
	float ClockTextSize = 42.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Layout", meta = (ClampMin = "1"))
	float DownTextSize = 24.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Layout", meta = (ClampMin = "1"))
	float TagTextSize = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Layout", meta = (ClampMin = "1"))
	float DelayedTextSize = 12.f;

	/** Possession diamond, px across its points. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Layout", meta = (ClampMin = "2"))
	float BallSize = 16.f;

	// ---------- Data ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Data", meta = (ClampMin = "1"))
	int32 MaxNameLength = 12;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Data", meta = (ClampMin = "1"))
	int32 MaxQuarterLength = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Data", meta = (ClampMin = "1"))
	int32 MaxClockLength = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Data", meta = (ClampMin = "1"))
	int32 MaxStatusLength = 12;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootballBug|Data", meta = (ClampMin = "1"))
	int32 MaxTagLength = 10;

	/** Latest values received (held while data is delayed). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "FootballBug|Data")
	FString AwayNameValue = TEXT("AWAY");

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "FootballBug|Data")
	FString AwayScoreValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "FootballBug|Data")
	FString AwayColorValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "FootballBug|Data")
	FString HomeNameValue = TEXT("HOME");

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "FootballBug|Data")
	FString HomeScoreValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "FootballBug|Data")
	FString HomeColorValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "FootballBug|Data")
	FString QuarterValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "FootballBug|Data")
	FString ClockValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "FootballBug|Data")
	FString StatusValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "FootballBug|Data")
	FString DownDistanceValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "FootballBug|Data")
	FString PossessionValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "FootballBug|Data")
	FString TagValue;

	// ---------- On screen (read-only, for checks) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "FootballBug|On Screen")
	FString ShownAway;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "FootballBug|On Screen")
	FString ShownAwayScore;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "FootballBug|On Screen")
	FString ShownHome;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "FootballBug|On Screen")
	FString ShownHomeScore;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "FootballBug|On Screen")
	FString ShownAwayStripe;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "FootballBug|On Screen")
	FString ShownHomeStripe;

	/** "4TH 1:49", or the status ("HALF", "FINAL"). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "FootballBug|On Screen")
	FString ShownClockLine;

	/** "3RD & 7", "1ST & GOAL", or "". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "FootballBug|On Screen")
	FString ShownDownDistance;

	/** "away", "home" or "". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "FootballBug|On Screen")
	FString ShownPossession;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "FootballBug|On Screen")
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
	static bool IsScore(const FString& Score);
	static FString OrdinalDown(int32 Down);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;

	/** Shown quarter and clock (the latest ones are held while data is delayed). */
	FString ShownQuarter;
	FString ShownClock;

	FColor AwayStripeColor = FColor::Black;
	FColor HomeStripeColor = FColor::Black;
};
