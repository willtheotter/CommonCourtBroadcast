#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "CCLowerThird.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Lower third, after the web app's lower-third template (1100x140 box, no logo):
 *
 *   | [TAG] HEADLINE              |   top strip, Panel
 *   | subtitle   DATA DELAYED     |   bottom strip, Panel Deep (only with a subtitle or while delayed)
 *   accent bar
 *
 * The plate sizes to its text (never wider than the box) and is anchored bottom-left, so a one-line
 * version sits on the same baseline. Takes in staged: bar, then plate, then text.
 *
 * Data arrives through UpdateLowerThird / SetDataDelayed / TakeIn / TakeOut (Remote Control).
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Lower Third"))
class COMMONCOURTBROADCAST_API ACCLowerThird : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	ACCLowerThird();

	/**
	 * Sets every value in one call. Headline is required (an empty one is refused and logged).
	 * Long text is trimmed to the Max* lengths with a warning. AccentColor is "#RRGGBB", or empty for the
	 * palette accent; a colour the tag text can't be read on (contrast under 4.5:1) falls back to the palette accent.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "LowerThird")
	void UpdateLowerThird(const FString& Headline, const FString& Subtitle, const FString& Tag, const FString& AccentColor);

	/** Details-panel button: pushes the values in LowerThird|Data through UpdateLowerThird. */
	UFUNCTION(CallInEditor, Category = "LowerThird")
	void ApplyDataFromDetails();

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LowerThird|Components")
	TObjectPtr<UStaticMeshComponent> AccentBar;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LowerThird|Components")
	TObjectPtr<UStaticMeshComponent> TopStrip;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LowerThird|Components")
	TObjectPtr<UStaticMeshComponent> BottomStrip;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LowerThird|Components")
	TObjectPtr<UStaticMeshComponent> TagChip;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LowerThird|Components")
	TObjectPtr<UTextRenderComponent> TagText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LowerThird|Components")
	TObjectPtr<UTextRenderComponent> HeadlineText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LowerThird|Components")
	TObjectPtr<UTextRenderComponent> SubtitleText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LowerThird|Components")
	TObjectPtr<UTextRenderComponent> DelayedCaption;

	// ---------- Layout (px) ----------

	/** The template box. The plate is never wider; the actor origin is this box's centre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "100"))
	float BoxWidth = 1100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "10"))
	float BoxHeight = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "0"))
	float BarWidth = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "1"))
	float TopHeight = 88.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "1"))
	float BottomHeight = 52.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "0"))
	float PadLeft = 24.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "0"))
	float PadRight = 36.f;

	/** Space between tag and headline, and between subtitle and DATA DELAYED. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "0"))
	float Gap = 18.f;

	/** Narrowest plate (bar excluded), so a very short headline still reads as a lower third. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "0"))
	float MinPlateWidth = 320.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "0"))
	float TagPadX = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "1"))
	float TagHeight = 36.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "1"))
	float HeadlineTextSize = 64.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "1"))
	float SubtitleTextSize = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "1"))
	float TagTextSize = 22.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Layout", meta = (ClampMin = "1"))
	float DelayedTextSize = 18.f;

	/** Staged take-in, as fractions of TransitionSeconds: bar [0, BarEnd], plate [PlateStart, PlateEnd], text [TextStart, 1]. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float BarEnd = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float PlateStart = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float PlateEnd = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float TextStart = 0.55f;

	// ---------- Data ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Data", meta = (ClampMin = "1"))
	int32 MaxHeadlineLength = 32;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Data", meta = (ClampMin = "1"))
	int32 MaxSubtitleLength = 56;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Data", meta = (ClampMin = "1"))
	int32 MaxTagLength = 10;

	/** Latest values received (also editable here; press ApplyDataFromDetails to push them). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Data")
	FString HeadlineValue = TEXT("HEADLINE");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Data")
	FString SubtitleValue = TEXT("Subtitle");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Data")
	FString TagValue;

	/** "#RRGGBB", or empty for the palette accent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LowerThird|Data")
	FString AccentColorValue;

	// ---------- On screen (read-only, for checks) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LowerThird|On Screen")
	FString ShownHeadline;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LowerThird|On Screen")
	FString ShownSubtitle;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LowerThird|On Screen")
	FString ShownTag;

	/** The accent actually drawn, as #RRGGBB. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LowerThird|On Screen")
	FString ShownAccent;

	/** Bar + plate width (px) after sizing to the text. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "LowerThird|On Screen")
	float CurrentPlateWidth = 0.f;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(BoxWidth, BoxHeight); }
	virtual void CommitLatestToShown() override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;

private:
	FString TrimField(const FString& Value, int32 MaxLen, const TCHAR* Field, const TCHAR* LimitName) const;

	/** Parses and checks an accent; logs why it falls back when bLog. */
	FColor ResolveAccent(const FString& Hex, bool bLog) const;

	void PlaceTextScaled(UTextRenderComponent* Text, float X, float Y, float Size, float Amount, bool bVisible) const;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> AccentBarMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TopStripMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BottomStripMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TagChipMID;

	FColor ShownAccentColor = FColor(0xF2, 0xB7, 0x05);
};
