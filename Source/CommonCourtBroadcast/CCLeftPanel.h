#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "Components/TextRenderComponent.h"
#include "CCLeftPanel.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Left-side panel for a Classic (left slot, 400x530 at 96,256: under the bug, above the lower third and the ticker),
 * one reusable graphic for every Classic's running story:
 *
 *   KEY MOMENTS                [REPLAY]     kicker, tag
 *   2016 NBA FINALS · GAME 7                title
 *   ────────────────────────────────────
 *   THE BLOCK                     1:50      rows: label, value right
 *   James on Iguodala                       note under the label
 *   ▇▇▇▇▇▇▇▇▇▇▇▇▇▇▇▇                        optional bar (0-1)
 *   THE SHOT                         —      a row with no value yet is drawn dim ("filling in as it happens")
 *   ...
 *   Play-by-play: ...                       credit, 15 px, up to four lines (never cut); a long credit leaves room
 *                                           for fewer rows (8 rows with one or two credit lines, 7 with four)
 *
 * The newest row gets a frame. Data arrives through UpdateLeftPanel / SetDataDelayed / TakeIn / TakeOut (Remote
 * Control). The leader tower uses the same slot, so the two are never on air together.
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Left Panel"))
class COMMONCOURTBROADCAST_API ACCLeftPanel : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxRows = 8;
	static constexpr int32 MaxCreditLines = 4;

	ACCLeftPanel();

	/**
	 * Sets the whole panel in one call.
	 *  - Kicker: e.g. "KEY MOMENTS". Title (required): e.g. "2016 NBA FINALS · GAME 7".
	 *  - Rows: 1-8 of "label|value|note|bar": label required; value may be empty (drawn dim, "—": not yet);
	 *    note may be empty; bar empty or a number 0-1 (a bar under the row, e.g. points by quarter of 81).
	 *  - Latest: the 1-based row to frame (the newest), or 0.
	 *  - Tag: e.g. "REPLAY", or "". Credit (required): the data's credit, drawn in full on up to four lines.
	 * Refused (logged, nothing changes) on an empty title or credit, no rows, more rows than fit above the credit,
	 * a row without a label, a bar outside 0-1, Latest outside 0..rows, or a credit too long for four lines.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "LeftPanel")
	void UpdateLeftPanel(const FString& Kicker, const FString& Title, const TArray<FString>& Rows, int32 Latest,
		const FString& Tag, const FString& Credit);

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeftPanel|Components")
	TObjectPtr<UStaticMeshComponent> Panel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeftPanel|Components")
	TObjectPtr<UStaticMeshComponent> TopEdge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeftPanel|Components")
	TObjectPtr<UStaticMeshComponent> Rule;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeftPanel|Components")
	TObjectPtr<UStaticMeshComponent> TagPlate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeftPanel|Components")
	TObjectPtr<UStaticMeshComponent> LatestFrame;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeftPanel|Components")
	TObjectPtr<UTextRenderComponent> TagText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeftPanel|Components")
	TObjectPtr<UTextRenderComponent> KickerText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeftPanel|Components")
	TObjectPtr<UTextRenderComponent> TitleText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeftPanel|Components")
	TArray<TObjectPtr<UTextRenderComponent>> LabelTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeftPanel|Components")
	TArray<TObjectPtr<UTextRenderComponent>> ValueTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeftPanel|Components")
	TArray<TObjectPtr<UTextRenderComponent>> NoteTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeftPanel|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Bars;

	/** Named Credit1..Credit4: the frame check holds them to the credit minimum (15 px). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LeftPanel|Components")
	TArray<TObjectPtr<UTextRenderComponent>> CreditTexts;

	// ---------- Layout (px) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LeftPanel|Layout", meta = (ClampMin = "100"))
	float PanelWidth = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LeftPanel|Layout", meta = (ClampMin = "100"))
	float PanelHeight = 530.f;

	/** Characters per credit line at 15 px in 360 px (four lines at most; a longer credit is refused). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LeftPanel|Data", meta = (ClampMin = "10"))
	int32 CreditLineLength = 52;

	// ---------- On screen (read-only, for checks) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeftPanel|On Screen")
	FString ShownKicker;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeftPanel|On Screen")
	FString ShownTitle;

	/** The rows as drawn: "LABEL|value|note" (value "—" when not yet). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeftPanel|On Screen")
	TArray<FString> ShownRows;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeftPanel|On Screen")
	int32 ShownLatest = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeftPanel|On Screen")
	FString ShownTag;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LeftPanel|On Screen")
	FString ShownCredit;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(PanelWidth, PanelHeight); }
	virtual void CommitLatestToShown() override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;

private:
	struct FRow
	{
		FString Label, Value, Note;
		float Bar = -1.f;
	};
	/** Word-wrapped lines of at most LineLen characters; false if a word is longer or it takes more than MaxCreditLines. */
	static bool SplitCredit(const FString& Credit, int32 LineLen, TArray<FString>& Lines);
	/** How many rows fit above a credit of NumCreditLines lines. */
	static int32 RowsFitting(int32 NumCreditLines);
	void PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size, EHorizTextAligment Align) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;

	FString LatestKicker, LatestTitle, LatestTag, LatestCredit;
	TArray<FRow> LatestRows, Rows;
	int32 LatestLatest = 0;
};
