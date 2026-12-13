#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "CCStatCard.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

/** One comparison row as drawn. */
USTRUCT(BlueprintType)
struct COMMONCOURTBROADCAST_API FCCStatRow
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard")
	FString Label;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard")
	FString Away;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard")
	FString Home;
};

/**
 * Comparison stat card, after the web app's stat-card / player-compare templates (640x500 box):
 *
 *   ▌ TITLE                         DATA DELAYED     title bar, Panel Deep, accent stripe
 *   ═════ away colour ═══ ═══ home colour ═════
 *    AWAY NAME                       HOME NAME      headers 32, detail 18
 *    sub                                   sub
 *          48.9    FG %    44.2                     3–5 rows: away | LABEL | home
 *
 * Team card and player card are the same actor: for players, put the player in the label and the team in
 * the detail. The better side of a row is never highlighted ("better" depends on the stat). A value that
 * changes on an update gets a short accent underline.
 *
 * Data arrives through UpdateStatCard / SetDataDelayed / TakeIn / TakeOut (Remote Control).
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Stat Card"))
class COMMONCOURTBROADCAST_API ACCStatCard : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxRows = 5;

	ACCStatCard();

	/**
	 * Sets every value in one call. Title, AwayLabel, HomeLabel and at least one stat are required (otherwise
	 * the update is refused and logged). Stats are "LABEL|away|home", 3–5 of them: extra rows are dropped,
	 * malformed rows and rows with a value longer than MaxValueLength are dropped (values are never cut),
	 * long labels and names are trimmed; every case logs a warning. Colours are "#RRGGBB" or "" (neutral stripe).
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "StatCard")
	void UpdateStatCard(const FString& Title, const FString& AwayLabel, const FString& AwaySub, const FString& AwayColor,
		const FString& HomeLabel, const FString& HomeSub, const FString& HomeColor, const TArray<FString>& Stats);

	/** Details-panel button: pushes the values in StatCard|Data through UpdateStatCard. */
	UFUNCTION(CallInEditor, Category = "StatCard")
	void ApplyDataFromDetails();

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TObjectPtr<UStaticMeshComponent> CardPanel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TObjectPtr<UStaticMeshComponent> TitleBar;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TObjectPtr<UStaticMeshComponent> TitleAccent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TObjectPtr<UStaticMeshComponent> AwayStripe;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TObjectPtr<UStaticMeshComponent> HomeStripe;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TObjectPtr<UTextRenderComponent> TitleText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TObjectPtr<UTextRenderComponent> DelayedCaption;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TObjectPtr<UTextRenderComponent> AwayLabelText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TObjectPtr<UTextRenderComponent> AwaySubText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TObjectPtr<UTextRenderComponent> HomeLabelText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TObjectPtr<UTextRenderComponent> HomeSubText;

	/** Per row (MaxRows each): alternate-row band, label, away value, home value, change underlines. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> RowBands;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TArray<TObjectPtr<UTextRenderComponent>> RowLabels;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TArray<TObjectPtr<UTextRenderComponent>> RowAwayValues;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TArray<TObjectPtr<UTextRenderComponent>> RowHomeValues;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> RowAwayMarks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StatCard|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> RowHomeMarks;

	// ---------- Layout (px) ----------

	/** The template box; the card is anchored to its top edge and grows down with the row count. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "100"))
	float CardWidth = 640.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "100"))
	float BoxHeight = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "1"))
	float TitleHeight = 64.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "0"))
	float AccentWidth = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "1"))
	float HeaderHeight = 96.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "0"))
	float StripeHeight = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "1"))
	float RowHeight = 66.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "0"))
	float PadX = 28.f;

	/** Width of the centre label column; away values right-align to its left edge, home values left-align to its right. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "40"))
	float LabelColumnWidth = 220.f;

	/** Gap between a value and the label column. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "0"))
	float ValueGap = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "1"))
	float TitleTextSize = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "1"))
	float NameTextSize = 32.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "1"))
	float SubTextSize = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "1"))
	float ValueTextSize = 48.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "1"))
	float LabelTextSize = 22.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "1"))
	float DelayedTextSize = 18.f;

	/** Letter spacing for the title and row labels (the web uses 2–3 px). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout")
	float LabelSpacing = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "0"))
	float MarkHeight = 4.f;

	/** How long a changed value stays underlined (the last 0.2 s it shrinks away). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Layout", meta = (ClampMin = "0", Units = "s"))
	float ChangeMarkSeconds = 0.8f;

	/** Staged take-in: card grows down [0, CardEnd], title [TitleStart, TitleEnd], headers [HeaderStart, HeaderEnd], row i [RowStart + i * RowStagger, + RowDuration]. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float CardEnd = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float TitleStart = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float TitleEnd = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float HeaderStart = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float HeaderEnd = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float RowStart = 0.35f;

	/** 0.1 of the default 0.6 s take = 60 ms between rows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float RowStagger = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0.01", ClampMax = "1"))
	float RowDuration = 0.3f;

	// ---------- Data ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Data", meta = (ClampMin = "1"))
	int32 MaxTitleLength = 24;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Data", meta = (ClampMin = "1"))
	int32 MaxNameLength = 22;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Data", meta = (ClampMin = "1"))
	int32 MaxSubLength = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Data", meta = (ClampMin = "1"))
	int32 MaxStatLabelLength = 16;

	/** Longer values drop the row instead of being cut (a cut number would be a wrong number). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Data", meta = (ClampMin = "1"))
	int32 MaxValueLength = 7;

	/** The template is designed for 3–5 rows; fewer still draw, with a warning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Data", meta = (ClampMin = "1"))
	int32 MinStats = 3;

	/** Latest values received (also editable here; press ApplyDataFromDetails to push them). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Data")
	FString TitleValue = TEXT("TEAM STATS");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Data")
	FString AwayLabelValue = TEXT("AWAY");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Data")
	FString AwaySubValue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Data")
	FString AwayColorValue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Data")
	FString HomeLabelValue = TEXT("HOME");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Data")
	FString HomeSubValue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Data")
	FString HomeColorValue;

	/** "LABEL|away|home" per row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StatCard|Data")
	TArray<FString> StatsValue = { TEXT("STAT|0|0"), TEXT("STAT|0|0"), TEXT("STAT|0|0") };

	// ---------- On screen (read-only, for checks) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "StatCard|On Screen")
	FString ShownTitle;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "StatCard|On Screen")
	FString ShownAwayLabel;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "StatCard|On Screen")
	FString ShownAwaySub;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "StatCard|On Screen")
	FString ShownHomeLabel;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "StatCard|On Screen")
	FString ShownHomeSub;

	/** Stripe colours drawn, as #RRGGBB (the neutral colour when none or an invalid one was sent). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "StatCard|On Screen")
	FString ShownAwayStripe;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "StatCard|On Screen")
	FString ShownHomeStripe;

	/** Rows drawn, as "LABEL|away|home". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "StatCard|On Screen")
	TArray<FString> ShownStats;

	/** Labels of the rows whose values changed on the last update that reached the screen. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "StatCard|On Screen")
	TArray<FString> LastChangedRows;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(CardWidth, BoxHeight); }
	virtual void CommitLatestToShown() override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;
	virtual bool TickAnimation(float DeltaSeconds) override;

private:
	FString TrimField(const FString& Value, int32 MaxLen, const TCHAR* Field) const;
	FColor ResolveStripe(const FString& Hex, const TCHAR* Side, bool bLog) const;

	/** Parses StatsValue into rows (logs drops when bLog). */
	TArray<FCCStatRow> ParseStats(const TArray<FString>& In, bool bLog) const;

	void PlaceTextStaged(UTextRenderComponent* Text, float X, float Y, float Size, float Amount, bool bVisible) const;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CardPanelMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TitleBarMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TitleAccentMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> AwayStripeMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HomeStripeMID;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> RowBandMIDs;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> RowMarkMIDs;

	TArray<FCCStatRow> ShownRows;
	FColor AwayStripeColor = FColor(0x5A, 0x64, 0x72);
	FColor HomeStripeColor = FColor(0x5A, 0x64, 0x72);

	/** Seconds left on each value's change underline: [row * 2 + 0] away, [row * 2 + 1] home. */
	float MarkTime[MaxRows * 2] = {};
};
