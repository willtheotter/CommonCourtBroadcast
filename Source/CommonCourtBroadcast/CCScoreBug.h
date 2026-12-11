#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CCScoreBug.generated.h"

class UFont;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Broadcast score bug built entirely in code.
 *
 * Coordinates: the graphic is laid out in "pixels" (1 px = 1 Unreal unit at actor scale 1),
 * origin at the plate's top-left, x to the right, y down. The actor origin is the plate centre.
 * The graphic faces +X: view it from in front (+X) looking back along -X.
 *
 * Data arrives through UpdateScoreBug / SetDataDelayed (Blueprint or Remote Control).
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Score Bug"))
class COMMONCOURTBROADCAST_API ACCScoreBug : public AActor
{
	GENERATED_BODY()

public:
	ACCScoreBug();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Sets all six values in one call. Team names longer than MaxNameLength are trimmed (with a warning in the log). */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "ScoreBug")
	void UpdateScoreBug(const FString& Home, const FString& HomeScore, const FString& Away, const FString& AwayScore, const FString& Clock, const FString& Status);

	/** true: Status shows DelayedText and every other value is held as shown. false: shows the latest values, including the last real status. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "ScoreBug")
	void SetDataDelayed(bool bDelayed);

	/** Details-panel button: pushes the values in ScoreBug|Data through UpdateScoreBug (functions with parameters get no button). */
	UFUNCTION(CallInEditor, Category = "ScoreBug")
	void ApplyDataFromDetails();

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UStaticMeshComponent> Plate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UStaticMeshComponent> AccentBar;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScoreBug|Components")
	TObjectPtr<UStaticMeshComponent> ClockBlock;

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

	/** Vertical nudge for all text (px, + = down), to correct for a font's baseline. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout")
	float TextVerticalOffset = 0.f;

	/** Distance along X between layers (plate -> blocks -> text), to avoid z-fighting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "0.01"))
	float LayerSpacing = 0.5f;

	/** Thickness of the shape slabs along X. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "0.01"))
	float ShapeThickness = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "1"))
	float ScoreTextSize = 66.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "1"))
	float ClockTextSize = 62.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "1"))
	float NameTextSize = 54.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Layout", meta = (ClampMin = "1"))
	float StatusTextSize = 40.f;

	// ---------- Colours (sRGB, as hex) ----------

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

	/**
	 * Text colour reaches the material as a raw vertex colour. When true, the sRGB hex is converted to
	 * linear first so it matches the shapes. Turn off if text looks too dark.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Colors", AdvancedDisplay)
	bool bLinearizeTextColors = true;

	// ---------- Look ----------

	/** Font for all text. Must be a Font asset with Font Cache Type = Offline; Text Render cannot draw Runtime fonts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Look")
	TObjectPtr<UFont> Font;

	/**
	 * Unlit parent material for the plate, accent bar, clock block and divider. Needs a Vector Parameter
	 * named ColorParameterName wired to Emissive Color. Empty = engine BasicShapeMaterial (lit: lighting will change the colours).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Look")
	TObjectPtr<UMaterialInterface> ShapeMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Look")
	FName ColorParameterName = TEXT("Color");

	/** Material for all text. Default: engine UnlitText (unlit, uses the text colour). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Look")
	TObjectPtr<UMaterialInterface> TextMaterial;

	// ---------- Data ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Data", meta = (ClampMin = "1"))
	int32 MaxNameLength = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScoreBug|Data")
	FString DelayedText = TEXT("DATA DELAYED");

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

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "ScoreBug|Data")
	bool bDataDelayed = false;

private:
	void ApplyLayout();
	void ApplyLook();
	void RefreshText();
	void CopyLatestToShown();
	FString TrimName(const FString& Name, const TCHAR* Which) const;

	void PlaceBox(UStaticMeshComponent* Box, float X, float Y, float W, float H, int32 Layer) const;
	void PlaceText(UTextRenderComponent* Text, float X, float Y, float Size) const;
	FVector ToLocal(float X, float Y, int32 Layer) const;

	void ApplyShapeColor(UStaticMeshComponent* Box, TObjectPtr<UMaterialInstanceDynamic>& MID, UMaterialInterface* Parent, const FColor& Color);
	FColor ToTextColor(const FColor& Srgb) const;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> FallbackShapeMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PlateMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> AccentMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ClockBlockMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DividerMID;

	// What is on screen right now (held while data is delayed).
	FString ShownHome, ShownHomeScore, ShownAway, ShownAwayScore, ShownClock, ShownStatus;
	bool bHasShown = false;
	bool bWarnedFallbackMaterial = false;
	bool bWarnedRuntimeFont = false;
};
