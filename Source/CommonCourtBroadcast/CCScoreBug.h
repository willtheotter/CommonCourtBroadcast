#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "CCScoreBug.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Broadcast score bug built entirely in code, on ACCGraphicBase (see that class for coordinates,
 * SetDataDelayed and TakeIn/TakeOut).
 *
 * Data arrives through UpdateScoreBug / SetDataDelayed (Blueprint or Remote Control).
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Score Bug"))
class COMMONCOURTBROADCAST_API ACCScoreBug : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	ACCScoreBug();

	/** Sets all six values in one call. Team names longer than MaxNameLength are trimmed (with a warning in the log). */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "ScoreBug")
	void UpdateScoreBug(const FString& Home, const FString& HomeScore, const FString& Away, const FString& AwayScore, const FString& Clock, const FString& Status);

	/**
	 * Team stripes beside each name ("#RRGGBB" each; empty = the neutral stripe). Refused and logged, changing
	 * nothing, if either isn't a hex colour or is under 3:1 against the panel (data/team_colors.json "bar").
	 */
	UFUNCTION(BlueprintCallable, Category = "ScoreBug")
	void SetTeamColors(const FString& AwayColor, const FString& HomeColor);

	/** Read-back: "away|home" stripe colours on screen. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "ScoreBug|Data")
	FString ShownTeamColors;

	/** Details-panel button: pushes the values in ScoreBug|Data through UpdateScoreBug (functions with parameters get no button). */
	UFUNCTION(CallInEditor, Category = "ScoreBug")
	void ApplyDataFromDetails();

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UStaticMeshComponent> Plate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UStaticMeshComponent> AccentBar;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UStaticMeshComponent> ClockBlock;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UStaticMeshComponent> AwayStripe;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UStaticMeshComponent> HomeStripe;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UStaticMeshComponent> Divider;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UTextRenderComponent> HomeText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UTextRenderComponent> HomeScoreText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UTextRenderComponent> AwayText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UTextRenderComponent> AwayScoreText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UTextRenderComponent> ClockText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UTextRenderComponent> StatusText;

	// ---------- Layout (px) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "1"))
	float PlateWidth = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "1"))
	float PlateHeight = 186.f;

	/** Accent bar height; it spans the full plate width along the top. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "0"))
	float AccentHeight = 8.f;

	/** Width of the clock block on the right; it fills the plate height below the accent bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "0"))
	float ClockBlockWidth = 256.f;

	/** Team names start this far from the plate's left edge (left-aligned). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "0"))
	float NameLeftPadding = 36.f;

	/** Scores end this far before the clock block (right-aligned). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "0"))
	float ScoreRightPadding = 28.f;

	/** Divider line between the away and home rows; spans from the plate's left edge to the clock block. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "0"))
	float DividerThickness = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "1"))
	float ScoreTextSize = 66.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "1"))
	float ClockTextSize = 62.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "1"))
	float NameTextSize = 54.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "1"))
	float StatusTextSize = 40.f;

	// ---------- Colours (sRGB, as hex) ----------
	// The score bug keeps its own colours (they predate the shared palette and differ slightly from it).

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Colors")
	FColor PlateColor = FColor(0x0E, 0x12, 0x1A);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Colors")
	FColor AccentColor = FColor(0xF2, 0xB7, 0x05);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Colors")
	FColor ClockBlockColor = FColor(0x15, 0x1B, 0x26);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Colors")
	FColor DividerColor = FColor(0x2C, 0x2C, 0x2C);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Colors")
	FColor TextColor = FColor(0xFF, 0xFF, 0xFF);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Colors")
	FColor StatusColor = FColor(0xC9, 0xD1, 0xDC);

	// ---------- Data ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Data", meta = (ClampMin = "1"))
	int32 MaxNameLength = 10;

	/** Latest values received (also editable here; press ApplyDataFromDetails to push them). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Data")
	FString HomeValue = TEXT("HOME");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Data")
	FString HomeScoreValue = TEXT("0");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Data")
	FString AwayValue = TEXT("AWAY");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Data")
	FString AwayScoreValue = TEXT("0");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Data")
	FString ClockValue = TEXT("12:00");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Data")
	FString StatusValue = TEXT("1ST");

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(PlateWidth, PlateHeight); }
	virtual void CommitLatestToShown() override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;

private:
	FString TrimName(const FString& Name, const TCHAR* Which) const;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PlateMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> AccentMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ClockBlockMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DividerMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> AwayStripeMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HomeStripeMID;

	bool bTeamColors = false;
	FColor AwayStripeColor = FColor::Black, HomeStripeColor = FColor::Black;

	// What is on screen right now (held while data is delayed).
	FString ShownHome, ShownHomeScore, ShownAway, ShownAwayScore, ShownClock, ShownStatus;
};
