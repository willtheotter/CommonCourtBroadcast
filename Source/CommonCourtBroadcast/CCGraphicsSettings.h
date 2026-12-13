#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CCGraphicsSettings.generated.h"

class UFont;
class UMaterialInterface;

/**
 * The broadcast palette, shared by every CC graphic. Values are the web app's (common-court
 * src/features/broadcast/palette.ts): neutral slate with one amber accent, not modelled on any network.
 * Colours are sRGB hex. Translucent web values are given here as their solid look on the panel.
 */
USTRUCT(BlueprintType)
struct COMMONCOURTBROADCAST_API FCCPalette
{
	GENERATED_BODY()

	/** Main plate (web: rgba(14,18,26,0.94)). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor Panel = FColor(0x0E, 0x12, 0x1A);

	/** Deeper plate for secondary strips and score boxes (web: rgba(6,8,12,0.96)). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor PanelDeep = FColor(0x06, 0x08, 0x0C);

	/** Alternate table rows (web: white at 4% over the panel). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor PanelAlt = FColor(0x18, 0x1B, 0x23);

	/** Hairlines and dividers (web: white at 14% over the panel). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor Edge = FColor(0x30, 0x33, 0x3A);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor Text = FColor(0xF5, 0xF7, 0xFA);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor TextDim = FColor(0xAE, 0xB7, 0xC4);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor Accent = FColor(0xF2, 0xB7, 0x05);

	/** The accent where it is text (kickers, notes, results): the same yellow by default; a team accent brings a
	 * version at least 4.5:1 against the panel (ACCGraphicBase::SetTeamAccent). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor AccentInk = FColor(0xF2, 0xB7, 0x05);

	/** Team stripe when no team colour is supplied. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor NeutralTeam = FColor(0x5A, 0x64, 0x72);

	/** DATA DELAYED captions and edges. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor Delayed = FColor(0xE0, 0xA1, 0x00);

	/** Court lines on Panel Deep (web: white at 32% over the court). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor CourtLine = FColor(0x56, 0x57, 0x5A);

	/** Missed-shot markers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor Miss = FColor(0xC9, 0xD1, 0xDC);

	/** Dark ink for text on light chips (the accent). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor InkDark = FColor(0x0B, 0x0D, 0x10);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor InkLight = FColor(0xFF, 0xFF, 0xFF);
};

/**
 * Project Settings > Project > Common Court Graphics: the palette and default look for every CC graphic,
 * in one place. Saved to Config/DefaultGame.ini.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Common Court Graphics"))
class COMMONCOURTBROADCAST_API UCCGraphicsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Project"); }

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Palette", meta = (ShowOnlyInnerProperties))
	FCCPalette Palette;

	/** Font for graphics whose own Font is empty. Must have Font Cache Type = Offline (Text Render can't draw Runtime fonts). */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Look")
	TSoftObjectPtr<UFont> DefaultFont;

	/**
	 * Unlit material for plates and shapes, used by graphics whose own Shape Material is empty. Needs a Vector
	 * Parameter (ColorParameterName on the graphic, "Color" by default) wired to Emissive Color.
	 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Look")
	TSoftObjectPtr<UMaterialInterface> DefaultShapeMaterial;

	static const UCCGraphicsSettings& Get() { return *GetDefault<UCCGraphicsSettings>(); }
	static const FCCPalette& GetPalette() { return Get().Palette; }
};

/** Colour helpers, the same maths as the web app's color.ts (WCAG 2). */
namespace CCColor
{
	/** Contrast ratio 1–21 between two sRGB colours. */
	COMMONCOURTBROADCAST_API float ContrastRatio(const FColor& A, const FColor& B);

	/** Palette InkDark or InkLight, whichever reads better on Background. */
	COMMONCOURTBROADCAST_API FColor ReadableOn(const FColor& Background);

	/** "#RRGGBB", "RRGGBB", "#RGB" or "RGB" -> opaque colour. false if it isn't one. */
	COMMONCOURTBROADCAST_API bool ParseHex(const FString& In, FColor& Out);

	/** "#RRGGBB". */
	COMMONCOURTBROADCAST_API FString ToHex(const FColor& C);
}
