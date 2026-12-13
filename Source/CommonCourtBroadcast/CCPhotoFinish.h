#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "Components/TextRenderComponent.h"
#include "CCPhotoFinish.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Photo finish card (card slot, 640x500 plus a REPLAY tag above it):
 *
 *   PHOTO FINISH                        DAYTONA 500 · FINAL
 *                 0.010 SECONDS                               the margin exactly as sent, never rounded
 *    1  [11]  DENNY HAMLIN          WINNER      95 LED
 *    2  [78]  MARTIN TRUEX JR.      +0.010       2 LED
 *    3  [18]  KYLE BUSCH                        19 LED        no gap in the data: blank
 *    4   [4]  KEVIN HARVICK                      0 LED
 *   HAMLIN LED 95 OF 200 LAPS · 20 LEAD CHANGES
 *   Gaps behind second aren't in the data.                    when a row below P1 has no gap
 *   Race data: Wikipedia, "2016 Daytona 500", CC BY-SA 4.0     credit (required)
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Photo Finish"))
class COMMONCOURTBROADCAST_API ACCPhotoFinish : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxRows = 4;

	ACCPhotoFinish();

	/**
	 * Sets the whole card in one call.
	 *  - Title (required), e.g. "DAYTONA 500".
	 *  - Margin: the winning margin in seconds, as the data writes it ("0.010"): digits.digits above 0. Shown exactly.
	 *  - Rows: 2-4 of "pos|car|driver|gap|laps_led", positions 1..N in order. P1 has no gap; P2's gap equals Margin;
	 *    gaps never decrease; an empty gap is drawn blank.
	 *  - Laps: race distance (1-999); laps led per row <= Laps and adding up to <= Laps.
	 *  - LeadChanges >= 0. Tag: e.g. "REPLAY", or "". Credit: the data's credit line (required).
	 * Refused (logged, nothing changes) on any rule above, a repeated car number, a car number that isn't 1-3 digits,
	 * or an empty driver. Long driver names trim at a word boundary (with a warning).
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "PhotoFinish")
	void UpdatePhotoFinish(const FString& Title, const FString& Margin, const TArray<FString>& Rows, int32 Laps, int32 LeadChanges,
		const FString& Tag, const FString& Credit);

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TObjectPtr<UStaticMeshComponent> CardPanel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TObjectPtr<UStaticMeshComponent> TopEdge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TObjectPtr<UStaticMeshComponent> MarginBand;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TObjectPtr<UStaticMeshComponent> Divider;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TObjectPtr<UStaticMeshComponent> ReplayPlate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> CarPlates;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TObjectPtr<UInstancedStaticMeshComponent> Frames;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TArray<TObjectPtr<UTextRenderComponent>> PosTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TArray<TObjectPtr<UTextRenderComponent>> CarTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TArray<TObjectPtr<UTextRenderComponent>> DriverTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TArray<TObjectPtr<UTextRenderComponent>> GapTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TArray<TObjectPtr<UTextRenderComponent>> LedTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TObjectPtr<UTextRenderComponent> KickerText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TObjectPtr<UTextRenderComponent> TitleText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TObjectPtr<UTextRenderComponent> MarginText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TObjectPtr<UTextRenderComponent> StatText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TObjectPtr<UTextRenderComponent> NoteText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TObjectPtr<UTextRenderComponent> CreditText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Components")
	TObjectPtr<UTextRenderComponent> ReplayText;

	// ---------- Layout (px) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Layout", meta = (ClampMin = "100"))
	float CardWidth = 640.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Layout", meta = (ClampMin = "100"))
	float CardHeight = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Layout", meta = (ClampMin = "10"))
	float ReplayTagHeight = 52.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Layout", meta = (ClampMin = "0"))
	float ReplayTagGap = 12.f;

	// ---------- Data ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Data", meta = (ClampMin = "1"))
	int32 MaxDriverLength = 22;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Data", meta = (ClampMin = "1"))
	int32 MaxTitleLength = 24;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PhotoFinish|Data", meta = (ClampMin = "1"))
	int32 MaxCreditLength = 100;

	// ---------- Latest received (held while data is delayed) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "PhotoFinish|Data")
	FString MarginValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "PhotoFinish|Data")
	int32 RowsValue = 0;

	// ---------- On screen (read-only, for checks) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PhotoFinish|On Screen")
	FString ShownTitle;

	/** "0.010 SECONDS". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PhotoFinish|On Screen")
	FString ShownMargin;

	/** "pos|car|DRIVER|gap text|laps led", e.g. "1|11|DENNY HAMLIN|WINNER|95", "3|18|KYLE BUSCH||19". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PhotoFinish|On Screen")
	TArray<FString> ShownRows;

	/** "HAMLIN LED 95 OF 200 LAPS · 20 LEAD CHANGES". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PhotoFinish|On Screen")
	FString ShownStat;

	/** "Gaps behind second aren't in the data." when a row below P1 has no gap, else "". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PhotoFinish|On Screen")
	FString ShownNote;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PhotoFinish|On Screen")
	FString ShownTag;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "PhotoFinish|On Screen")
	FString ShownCredit;

	/** While true the rows (number, plate, driver, gap, laps led) aren't drawn: the leader tower is flying them in. */
	void SetRowsHeld(bool bHeld);
	bool AreRowsHeld() const { return bRowsHeld; }

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(CardWidth, CardHeight); }
	virtual FBox2D GetLayoutBounds() const override;
	virtual void CommitLatestToShown() override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;

private:
	void PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size, EHorizTextAligment Align) const;
	void AddSegment(float X0, float Y0, float X1, float Y1, float Width) const;
	void AddFrame(float X, float Y, float W, float H, float Width) const;
	FString TrimNamed(const FString& In, int32 MaxLen, const TCHAR* Field) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;

	bool bRowsHeld = false;
	FString LatestTitle, LatestStat, LatestNote, LatestTag, LatestCredit;
	TArray<FString> LatestRows;
};
