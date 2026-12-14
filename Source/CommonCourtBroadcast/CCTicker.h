#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "CCTicker.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class UMaterialInstanceDynamic;

/** One letter of the crawl, at its place in one run of the items. */
struct FCCTickerGlyph
{
	FString Char;
	float X = 0.f;     // left edge within the run, px
	float Width = 0.f; // advance, px (letter spacing included)
	float Size = 18.f;
	uint8 Kind = 0;    // 0 league, 1 team, 2 status
};

/**
 * Bottom score ticker, after the web app's `ticker` template (1728x56):
 *
 *   ┌────────┬───────────────────────────────────────────────────────────────────┐
 *   │ SCORES │  NBA  HBR 58  SMT 61  3RD 6:44 │  NFL  RDG 17  BAY 13  3RD 7:02 │ …  ← crawls left, 110 px/s
 *   └────────┴───────────────────────────────────────────────────────────────────┘
 *    accent label block (DATA DELAYED under it when held)
 *
 * Items are "LEAGUE|away|home|status", already in order. The league tag shows only where it changes.
 * The crawl loops seamlessly and keeps its position when the scores change, so an update never makes it
 * jump back to the start.
 *
 * Clipping without a clip material: the crawl is laid out letter by letter from a pool of text components.
 * A letter is drawn only while part of it is inside the crawl window; the opaque label block covers the
 * left end and a panel-coloured cap (as wide as the widest letter) covers the right end, so letters come
 * and go behind them and the crawl looks cut cleanly at both edges.
 *
 * Crawl mode (UpdateCrawl): items are "TAG|text" with a credit line after the last one, e.g. ON THIS DAY news.
 *
 * Data arrives through UpdateTicker / UpdateCrawl / SetDataDelayed / TakeIn / TakeOut (Remote Control).
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Ticker"))
class COMMONCOURTBROADCAST_API ACCTicker : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	static constexpr int32 GlyphPoolSize = 256;

	ACCTicker();

	/**
	 * Sets the label and the whole list in one call. Items are "LEAGUE|away|home|status" (status may be empty),
	 * e.g. "NBA|HBR 58|SMT 61|3RD 6:44". Refused (logged, nothing changes) if Label is empty or no item is
	 * usable. An item that isn't four parts, has an empty league or team, or is over MaxItemLength characters
	 * is dropped with a warning (scores are never cut). Past MaxItems, the rest are dropped with a warning.
	 * A label over MaxLabelLength is trimmed with a warning.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Ticker")
	void UpdateTicker(const FString& Label, const TArray<FString>& Items);

	/**
	 * Turns the ticker into a crawl of short text items, e.g. Label "ON THIS DAY · JUNE 19, 2016", items
	 * "TAG|text" ("SPORTS|Dustin Johnson wins the U.S. Open"), and a credit line that crawls after the last item.
	 * The tag is drawn in the accent colour, the text in the panel's text colour, the credit dimmed.
	 * Refused (logged, nothing changes) if Label or Credit is empty or no item is usable. An item that isn't
	 * "TAG|text", whose tag is over MaxCrawlTagLength characters, or whose text is over MaxCrawlTextLength
	 * characters is dropped with a warning (never cut). Past MaxCrawlItems, the rest are dropped with a warning.
	 * A label over MaxCrawlLabelLength is trimmed with a warning; a credit over MaxCreditLength is refused (a cut
	 * credit would be a wrong credit). UpdateTicker switches back to scores.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Ticker")
	void UpdateCrawl(const FString& Label, const TArray<FString>& Items, const FString& Credit);

	/** Details-panel button: pushes the values in Ticker|Data through UpdateTicker (or UpdateCrawl in crawl mode). */
	UFUNCTION(CallInEditor, Category = "Ticker")
	void ApplyDataFromDetails();

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ticker|Components")
	TObjectPtr<UStaticMeshComponent> Panel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ticker|Components")
	TObjectPtr<UStaticMeshComponent> LabelBlock;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ticker|Components")
	TObjectPtr<UStaticMeshComponent> EndCap;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ticker|Components")
	TObjectPtr<UTextRenderComponent> LabelText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ticker|Components")
	TObjectPtr<UTextRenderComponent> DelayedCaption;

	/** Never drawn: measures letters. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ticker|Components")
	TObjectPtr<UTextRenderComponent> Measure;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ticker|Components")
	TArray<TObjectPtr<UTextRenderComponent>> Glyphs;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ticker|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Separators;

	// ---------- Layout (px; 1 px = 1 unit) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "100"))
	float TickerWidth = 1728.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "10"))
	float TickerHeight = 56.f;

	/** Crawl speed, px per second (web: 110). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "0", UIMax = "400"))
	float CrawlSpeed = 110.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "0"))
	float MinLabelWidth = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "0"))
	float LabelPadding = 22.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "1"))
	float LabelTextSize = 24.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "1"))
	float DelayedTextSize = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "1"))
	float LeagueTextSize = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "1"))
	float TeamTextSize = 28.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "1"))
	float StatusTextSize = 18.f;

	/** Crawl mode: the text of each item (the year uses LeagueTextSize, the credit StatusTextSize). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "1"))
	float CrawlTextSize = 24.f;

	/** Space before each item, between its parts, and before its separator (web: 26 / 14 / 12+14). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "0"))
	float ItemPadding = 26.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "0"))
	float PartGap = 14.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "0"))
	float SeparatorMargin = 12.f;

	/** Status text while data is delayed: this far from its colour toward the panel (web: 60% opacity). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Layout", meta = (ClampMin = "0", ClampMax = "1"))
	float DelayedDim = 0.4f;

	// ---------- Data ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Data", meta = (ClampMin = "1"))
	int32 MaxLabelLength = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Data", meta = (ClampMin = "1"))
	int32 MaxItemLength = 40;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Data", meta = (ClampMin = "1"))
	int32 MaxItems = 40;

	/** Crawl mode limits: label, tag and text of one item, items, credit line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Data", meta = (ClampMin = "1"))
	int32 MaxCrawlLabelLength = 28;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Data", meta = (ClampMin = "1"))
	int32 MaxCrawlTagLength = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Data", meta = (ClampMin = "1"))
	int32 MaxCrawlTextLength = 90;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Data", meta = (ClampMin = "1"))
	int32 MaxCrawlItems = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Data", meta = (ClampMin = "1"))
	int32 MaxCreditLength = 90;

	/** True when the latest values are a crawl (UpdateCrawl), false for scores (UpdateTicker). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Data")
	bool bCrawlValue = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Data")
	FString CreditValue;

	/** Latest values received (also editable here; press ApplyDataFromDetails to push them). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Data")
	FString LabelValue = TEXT("SCORES");

	/** "LEAGUE|away|home|status" per game, or "TAG|text" in crawl mode. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ticker|Data")
	TArray<FString> ItemsValue;

	// ---------- On screen (read-only, for checks) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Ticker|On Screen")
	FString ShownLabel;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Ticker|On Screen")
	TArray<FString> ShownItems;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Ticker|On Screen")
	bool bShownCrawl = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Ticker|On Screen")
	FString ShownCredit;

	/** Width of one run of all items, px; the crawl repeats every LoopWidth. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Ticker|On Screen")
	float LoopWidth = 0.f;

	/** How far into the run the crawl is, px (0..LoopWidth). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Ticker|On Screen")
	float CrawlOffset = 0.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Ticker|On Screen")
	float LabelBlockWidth = 0.f;

	/** Letters drawn this frame, and the left / right edge of the drawn ones (px from the ticker's left). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Ticker|On Screen")
	int32 VisibleGlyphs = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Ticker|On Screen")
	float CrawlMinX = 0.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Ticker|On Screen")
	float CrawlMaxX = 0.f;

	/** Letters that should have been drawn but the pool was full (should stay 0). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Ticker|On Screen")
	int32 GlyphsDropped = 0;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(TickerWidth, TickerHeight); }
	virtual void CommitLatestToShown() override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;
	virtual bool MayOverhang(const UTextRenderComponent* Text) const override;
	virtual bool TickAnimation(float DeltaSeconds) override;

private:
	/** Parses and checks items; logs drops when bLog. */
	TArray<TArray<FString>> ParseItems(const TArray<FString>& In, bool bLog) const;
	TArray<TArray<FString>> ParseCrawlItems(const TArray<FString>& In, bool bLog) const;
	/** Trims the label (with a warning) into LabelValue. */
	void SetLabelValue(const FString& CleanLabel, int32 MaxLen, const TCHAR* LimitName);
	int32 LabelLimit() const { return bCrawlValue ? MaxCrawlLabelLength : MaxLabelLength; }
	void CommitOrHold(const TCHAR* Function);

	float MeasureAdvance(const FString& Char, float Size, float Spacing);
	FString FontSignature() const;
	void RebuildRun();
	void LayoutCrawl();
	FColor GlyphColor(uint8 Kind) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;

	TArray<FCCTickerGlyph> Run;
	TArray<float> SeparatorX; // within the run
	float RightCapWidth = 32.f;

	TMap<FString, float> AdvanceCache;
	/** FontSignature() when AdvanceCache was filled. */
	FString MeasuredFont;
	/** What each pool slot is showing ("char|size|kind"), so text is only rebuilt when it changes. */
	TArray<FString> SlotKeys;
	int64 Wraps = 0;
	bool bWarnedPool = false;
};
