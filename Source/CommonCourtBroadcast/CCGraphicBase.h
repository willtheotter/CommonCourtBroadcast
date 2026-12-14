#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "GameFramework/Actor.h"
#include "CCGraphicBase.generated.h"

struct FCCPalette;
class UFont;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

DECLARE_LOG_CATEGORY_EXTERN(LogCCGraphics, Log, All);

UENUM(BlueprintType)
enum class ECCTransitionStyle : uint8
{
	/** Grows from its anchored edge while sliding in by SlideDistance. */
	WipeAndSlide,
	/** Grows from its anchored edge in place. */
	Wipe,
	/** On and off instantly. */
	Cut,
	/**
	 * The graphic animates its own parts (e.g. bar, then plate, then text): Content is not moved;
	 * ApplyLayout() runs every frame and reads GetTransitionProgress() / StageAmount().
	 */
	Staged,
};

UENUM(BlueprintType)
enum class ECCTransitionDirection : uint8
{
	/** Enters upwards, anchored at the bottom edge (score bug, ticker). */
	Up,
	/** Enters rightwards from the left, anchored at the left edge (lower third). */
	FromLeft,
};

/** Screen slot, as the web app's layers: one graphic per slot is on air. */
UENUM(BlueprintType)
enum class ECCSlot : uint8
{
	Bug,
	LowerThird,
	Card,
	Ticker,
	/** The left side under the bug ("left" slot): the racing leader tower or the left panel, one at a time. */
	Tower,
	/** Full-frame slate (title card, credits): alone on air. */
	Slate,
	/** The photo or video behind everything (CC Backdrop): never counted against other graphics. */
	Backdrop,
	/** The credit strip above the ticker (CC Credit Strip): lists the credits of what is on air; hides under a slate. */
	CreditStrip,
};

/**
 * The 1920x1080 program canvas in world space. Graphics stand on the plane Y = 100 facing -Y; canvas
 * (x, y) px is world X = CanvasOriginX - x, Z = CanvasOriginZ - y (the score bug at world 0,100,0 is the
 * canvas box centred on 496,147). Title safe is 90%: 96 px left/right, 54 px top/bottom.
 */
/** A part tagged with this stays off Content and keeps its own visibility (the backdrop's photo fades on its own). */
inline const FName CCOwnVisibilityTag(TEXT("CCOwnVisibility"));

namespace CCCanvas
{
	constexpr float OriginX = 496.f;
	constexpr float OriginZ = 147.f;
	constexpr float Width = 1920.f;
	constexpr float Height = 1080.f;
	constexpr float SafeX = 96.f;
	constexpr float SafeY = 54.f;
}

/**
 * Base for every CC broadcast graphic: shared look (palette, font, materials), the DATA DELAYED
 * hold-last-values rule, and TakeIn/TakeOut transitions.
 *
 * Coordinates: subclasses lay out in "pixels" (1 px = 1 Unreal unit at actor scale 1), origin at the
 * graphic's top-left, x right, y down, via ToLocal/PlaceBox/PlaceText. The actor origin is the graphic's
 * centre and it faces +X. Every visible component hangs off Content, which the transition moves and scales.
 *
 * Subclass contract:
 *  - GetGraphicSize(): width/height in px.
 *  - CommitLatestToShown(): copy the latest received values to what is drawn.
 *  - ApplyLook(), ApplyLayout(), RefreshContent(): colours/materials, positions, text.
 *  - The atomic Update function stores the latest values, then calls CommitLatestToShown() only
 *    when !bDataDelayed, then RefreshContent().
 */
UCLASS(Abstract)
class COMMONCOURTBROADCAST_API ACCGraphicBase : public AActor
{
	GENERATED_BODY()

public:
	ACCGraphicBase();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginDestroy() override;

	/** true: hold everything on screen and show the delayed treatment; updates are stored, not shown. false: show the latest values. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Graphic")
	void SetDataDelayed(bool bDelayed);

	/** TAKE: animate the graphic on air (TransitionSeconds). Safe to call while it is animating out. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Graphic")
	void TakeIn();

	/** CLEAR: animate the graphic off air. Values are kept, so it can be updated off air and taken again. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Graphic")
	void TakeOut();

	/**
	 * A team's colour in place of the palette accent on this graphic: Bar for bars, edges, highlights and markers,
	 * Ink where the accent is text (both "#RRGGBB"; data/team_colors.json gives both). Both empty: the palette
	 * accent again. Refused and logged, changing nothing: a value that isn't a hex colour, a Bar under 3:1 or an
	 * Ink under 4.5:1 against the panel (text stays legible; scripts/team_colors.py lightens a colour that fails).
	 */
	UFUNCTION(BlueprintCallable, Category = "Graphic")
	void SetTeamAccent(const FString& Bar, const FString& Ink);

	/**
	 * The credit for the data this graphic shows (e.g. "PLAY-BY-PLAY DATA: NFLVERSE ..., CC BY 4.0"), listed in the
	 * credit strip above the ticker while the graphic is on air. Graphics whose update already takes a Credit use
	 * that one; this is for the rest (bugs, stat card, shot chart, lower thirds). Empty: none set. Up to three
	 * credits, one per line ("\n" between); each at most 200 characters, since credits are never cut (a longer one
	 * is refused: logged, nothing changes).
	 */
	UFUNCTION(BlueprintCallable, Category = "Graphic")
	void SetCredit(const FString& Credit);

	/** Read-back: the credit set with SetCredit. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Graphic|Data")
	FString DataCredit;

	/** What the credit strip lists for this graphic: DataCredit, else the credit its own update carried (ShownCredit). */
	virtual FString GetOnAirCredit() const;

	/** Backdrop and credit strip: never block or take out a graphic, never counted as on air in checks. */
	static bool IsFurniture(ECCSlot InSlot) { return InSlot == ECCSlot::Backdrop || InSlot == ECCSlot::CreditStrip; }

	/** Read-back: "bar|ink" of the team accent in use, or empty for the palette accent. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Graphic|Data")
	FString ShownTeamAccent;

	/** Contrast floors for a team accent against the panel. */
	static constexpr float MinBarContrast = 3.f;
	static constexpr float MinInkContrast = 4.5f;
	/** House style: every on-air letter is at least this tall at 1920x1080 (PlaceText raises smaller sizes; the
	 *  frame check fails anything under it), and every string is upper case (PlaceText makes it so). */
	static constexpr float MinTextPx = 24.f;

	/** The slot's name as the docs and logs use it: bug, lower-third, card, ticker. */
	static const TCHAR* SlotName(ECCSlot InSlot);

	/** Where the graphic's box (and anything drawn outside it, e.g. a REPLAY tag) lands on the program canvas, px. */
	FBox2D GetCanvasRect() const;

	/** Set by the CC Camera Rig while a move carries this graphic along with the camera (so it stays put on
	 * screen); GetCanvasRect takes it off, so the rectangle is still the program one. Zero at rest. */
	FVector RideOffset = FVector::ZeroVector;

	/** Re-applies look, layout and text (Project Settings changes call this on every graphic). */
	void RefreshGraphic();

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Graphic|Components")
	TObjectPtr<USceneComponent> Root;

	/** Parent of every visible part; the transition moves and scales this. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Graphic|Components")
	TObjectPtr<USceneComponent> Content;

	// ---------- Air ----------

	/**
	 * On air now. Ticking this in Details cuts on/off without animation; TakeIn/TakeOut animate. Not saved: every
	 * graphic opens off air, so a level saved with two graphics up in one slot can't open with them overlapping.
	 */
	UPROPERTY(EditAnywhere, Transient, BlueprintReadOnly, Category = "Graphic|Transition")
	bool bOnAir = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", UIMax = "2", Units = "s"))
	float TransitionSeconds = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition")
	ECCTransitionStyle TransitionStyle = ECCTransitionStyle::WipeAndSlide;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition")
	ECCTransitionDirection TransitionDirection = ECCTransitionDirection::Up;

	/** How far (px) WipeAndSlide travels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0"))
	float SlideDistance = 40.f;

	/**
	 * Cards and the tower swing in on a vertical hinge at their outer edge (the edge nearer the frame), from
	 * SwingAngle degrees and SwingDepth px back, and out the same way; Staged cards still stage their own parts.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition")
	bool bSwingIn3D = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "89", Units = "deg"))
	float SwingAngle = 75.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0"))
	float SwingDepth = 260.f;

	/** A swing takes at least this long (TransitionSeconds if longer). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", UIMax = "2", Units = "s"))
	float SwingSeconds = 0.7f;

	/** While a card swings in (not Staged ones), its parts appear row by row, top to bottom. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition")
	bool bStaggerRows = true;

	/**
	 * On TakeIn a lighter band sweeps once across each plate (left to right), above the plate and below everything
	 * drawn on it, so no text is ever covered. Starts SweepDelay of the way through the transition.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition")
	bool bLightSweep = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0.05", UIMax = "2", Units = "s"))
	float SweepSeconds = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float SweepDelay = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "1"))
	float SweepWidth = 110.f;

	/** Scores roll when they change on air: the old value slides up and fades out as the new one rises in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition")
	bool bRollScores = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0.05", UIMax = "1", Units = "s"))
	float RollSeconds = 0.35f;

	/** How far the band lightens the plate toward white (0..1, in linear light). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Transition", meta = (ClampMin = "0", ClampMax = "1"))
	float SweepStrength = 0.015f;

	// ---------- Layout shared by all graphics (px) ----------

	/**
	 * Moves everything the graphic draws by this much on the canvas (px, + = right / down) without moving the actor,
	 * so a placed graphic can make room (the lower third and the left slot sit higher to clear the credit strip).
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Graphic|Layout")
	FVector2D LayoutOffset = FVector2D::ZeroVector;

	/** Vertical nudge for all text (px, + = down), to correct for a font's baseline. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Layout")
	float TextVerticalOffset = 0.f;

	/** Distance along X between layers (plate -> blocks -> text), to avoid z-fighting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Layout", meta = (ClampMin = "0.01"))
	float LayerSpacing = 0.5f;

	/** Thickness of the shape slabs along X. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Layout", meta = (ClampMin = "0.01"))
	float ShapeThickness = 0.1f;

	/**
	 * Depth (px) of the edge slab behind each plate (every box on layer 0), so a plate reads as a solid slab
	 * when it turns. 0 = flat. The slab is the plate's colour darkened to PlateEdgeShade.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Layout", meta = (ClampMin = "0"))
	float PlateDepth = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Layout", meta = (ClampMin = "0", ClampMax = "1"))
	float PlateEdgeShade = 0.6f;

	// ---------- Look ----------

	/** Font for this graphic. Empty = Project Settings > Common Court Graphics > Default Font. Must be Offline. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Look")
	TObjectPtr<UFont> Font;

	/** Unlit shape material for this graphic. Empty = Project Settings default, then the engine's lit BasicShapeMaterial. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Look")
	TObjectPtr<UMaterialInterface> ShapeMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Look")
	FName ColorParameterName = TEXT("Color");

	/** Material for all text. Default: engine UnlitText (unlit, uses the text colour). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Look")
	TObjectPtr<UMaterialInterface> TextMaterial;

	/**
	 * Text colour reaches the material as a raw vertex colour. When true, the sRGB hex is converted to
	 * linear first so it matches the shapes. Turn off if text looks too dark.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Look", AdvancedDisplay)
	bool bLinearizeTextColors = true;

	// ---------- Data ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphic|Data")
	FString DelayedText = TEXT("DATA DELAYED");

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Graphic|Data")
	bool bDataDelayed = false;

	// ---------- Slot (read-only) ----------

	/**
	 * Set by each class. TakeIn takes whatever else is on air in this slot out first, and is refused if the
	 * graphic would overlap an on-air graphic in another slot.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Graphic|Slot")
	ECCSlot Slot = ECCSlot::Card;

	/** "x,y,w,h" px on the 1920x1080 canvas (updated when the graphic is built or taken in). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Graphic|Slot")
	FString CanvasRect;

	/** Inside title safe (96 / 54 px margins). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Graphic|Slot")
	bool bInTitleSafe = true;

	/**
	 * Faces ProgramCamera (Rotation Z -90). Facing away, the camera sees the back of the plate and none of the
	 * one-sided text, lines or markers, and the layout is mirrored; TakeIn refuses.
	 */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Graphic|Slot")
	bool bFacesCamera = true;

	/** What the last TakeIn did: "on air", "on air (took X out of slot card)", "refused: overlaps X" or
	 *  "refused: faces away from the camera". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Graphic|Slot")
	FString LastTakeIn;

	/**
	 * True while this graphic is handing parts of itself over to Other on screen (the leader tower's rows flying
	 * into the photo finish card): the frame check reports their overlap as a hand-off, not a collision.
	 */
	virtual bool IsHandingOffTo(const ACCGraphicBase* Other) const { return false; }

protected:
	// ---------- Subclass hooks ----------

	/** Refreshes the CanvasRect / bInTitleSafe / bFacesCamera read-backs (a graphic whose size changes calls it). */
	void UpdateCanvasRect();

	virtual FVector2D GetGraphicSize() const { return FVector2D(100.f, 100.f); }

	/** The graphic's extent in its own px (origin top-left), for slots and overlap. Default: the box. */
	virtual FBox2D GetLayoutBounds() const { return FBox2D(FVector2D::ZeroVector, GetGraphicSize()); }

	/** Text the fit audit leaves alone: it is meant to run past the graphic's edges (a crawl). */
	virtual bool MayOverhang(const UTextRenderComponent* Text) const { return false; }
	virtual void CommitLatestToShown() {}
	virtual void ApplyLook() {}
	virtual void ApplyLayout() {}
	virtual void RefreshContent() {}

	// ---------- Helpers ----------

	/** The shared palette (project settings). */
	static const FCCPalette& SharedPalette();
	/** This graphic's palette: the shared one, with its team accent if SetTeamAccent gave one. */
	const FCCPalette& Palette() const;
	/** Set by SetTeamAccent; the shared palette with Accent and AccentInk replaced. */
	TSharedPtr<FCCPalette> TeamPalette;

	/** Linear transition progress: 0 = off air, 1 = fully on. */
	float GetTransitionProgress() const { return Progress; }

	/** For Staged transitions: eased 0..1 for the slice [From, To] of the transition (reverses on the way out). */
	float StageAmount(float From, float To) const;

	/** true while any part of the graphic should be drawn. */
	bool IsShowing() const { return Progress > 0.f; }

	/** Width (px) of a text component as drawn now; 0 when empty. */
	static float TextWidth(const UTextRenderComponent* Text);

	/** Resets the text's horizontal scale, then narrows it to fit Room px if needed. Returns the drawn width. */
	static float FitTextWidth(UTextRenderComponent* Text, float Room);
	/** Upper-cases the text if it has any lower-case letter (house style). */
	static void EnforceCaps(UTextRenderComponent* Text);

	/**
	 * Per-frame animation besides TakeIn/TakeOut (value highlights, pop-ins, crawls): StartAnimation()
	 * calls TickAnimation every frame, editor viewport included, until it returns false.
	 */
	void StartAnimation();
	virtual bool TickAnimation(float DeltaSeconds) { return false; }

	/** Trims In to MaxLen characters. Returns true if it trimmed (the caller logs its own warning). */
	static bool TrimToLength(const FString& In, int32 MaxLen, FString& Out);

	/**
	 * As TrimToLength, but at the last word boundary that fits ("NEW YORK YANKEES", 12 -> "NEW YORK"); a hard
	 * cut only when no boundary fits (one long word). Trailing spaces are dropped. Returns true if it trimmed.
	 */
	static bool TrimToWord(const FString& In, int32 MaxLen, FString& Out);

	/** For constructors: a cube slab / a text component under Content. */
	UStaticMeshComponent* MakeBox(const TCHAR* Name);
	UTextRenderComponent* MakeText(const TCHAR* Name);

	FVector ToLocal(float X, float Y, int32 Layer) const;
	void PlaceBox(UStaticMeshComponent* Box, float X, float Y, float W, float H, int32 Layer) const;
	void PlaceText(UTextRenderComponent* Text, float X, float Y, float Size, int32 Layer = 2) const;

	/** Colours Box through a dynamic instance of the resolved shape material. */
	void ApplyShapeColor(UStaticMeshComponent* Box, TObjectPtr<UMaterialInstanceDynamic>& MID, const FColor& Color);

	/**
	 * Call after Text has its new value and the layout has run: if the graphic is fully on air and the value
	 * changed from OldValue (not empty), the old value rolls up and fades into Background's colour while the new
	 * one rises in from below and fades up. Background is the box the text sits on.
	 */
	void RollText(UTextRenderComponent* Text, const FString& OldValue, UStaticMeshComponent* Background);

	/** Font, text material and colour for one text component. */
	void ApplyTextStyle(UTextRenderComponent* Text, const FColor& Srgb) const;

	FColor ToTextColor(const FColor& Srgb) const;

	/** Instance value, else Project Settings, else engine fallback (set by ResolveLook). */
	UPROPERTY(Transient)
	TObjectPtr<UFont> ResolvedFont;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> ResolvedShapeMaterial;

	/** true once something has been copied to the shown values. */
	bool bHasShown = false;

private:
	void ResolveLook();
	void StartTransition(float Target);
	bool TickTransition(float DeltaSeconds);
	void ApplyTransition();
	/** Every part hangs off Content (a level saved before Content existed can hold them on the root). */
	void AttachPartsToContent();
	/** Off air: hides every rendered part of the graphic itself, not only through Content. */
	void HideAllParts();
	/** Off air at once, no out-animation: for a graphic another one replaces in the same spot. */
	void CutOut();
	/** This graphic swings in 3D (card or tower slot, bSwingIn3D, not Cut). */
	bool UsesSwing() const;
	float EffectiveTransitionSeconds() const;
	/** Row-by-row reveal during a swing in; EndStagger shows what it hid and re-lays out. */
	void StaggerParts();
	void EndStagger(bool bShow);
	/** The darker slab behind a layer-0 box (created on first use, never saved). */
	void PlacePlateEdge(UStaticMeshComponent* Face, float X, float Y, float W, float H);

	/** Plate -> its edge slab, the edge's material, and each plate's colour. Transient: rebuilt on load. */
	UPROPERTY(Transient)
	TMap<TObjectPtr<UStaticMeshComponent>, TObjectPtr<UStaticMeshComponent>> PlateEdges;

	UPROPERTY(Transient)
	TMap<TObjectPtr<UStaticMeshComponent>, TObjectPtr<UMaterialInstanceDynamic>> PlateEdgeMIDs;

	TMap<TWeakObjectPtr<UStaticMeshComponent>, FColor> BoxColors;

	/** The light sweep: each plate's rect (px) as last placed, its band, the band's material, and the clock. */
	TMap<TWeakObjectPtr<UStaticMeshComponent>, FBox2D> PlateRects;

	UPROPERTY(Transient)
	TMap<TObjectPtr<UStaticMeshComponent>, TObjectPtr<UStaticMeshComponent>> PlateSweeps;

	UPROPERTY(Transient)
	TMap<TObjectPtr<UStaticMeshComponent>, TObjectPtr<UMaterialInstanceDynamic>> PlateSweepMIDs;

	float SweepTime = 0.f;
	FTSTicker::FDelegateHandle SweepTicker;
	bool OnSweepTicker(float DeltaSeconds);
	/** Places every band at sweep position T (0..1); T < 0 hides them. */
	void PlaceSweeps(float T);
	UStaticMeshComponent* MakeRuntimeBox();

	/** Score rolls in progress: the text, its rest place and colours, and the copy showing the old value. */
	struct FCCRoll
	{
		TWeakObjectPtr<UTextRenderComponent> Text;
		TWeakObjectPtr<UTextRenderComponent> Old;
		FVector Rest = FVector::ZeroVector;
		FColor Ink;
		FColor Back;
		float Elapsed = 0.f;
	};
	TArray<FCCRoll> Rolls;

	UPROPERTY(Transient)
	TMap<TObjectPtr<UTextRenderComponent>, TObjectPtr<UTextRenderComponent>> RollCopies;

	FTSTicker::FDelegateHandle RollTicker;
	bool OnRollTicker(float DeltaSeconds);
	/** Puts one roll at time T (0..1); T >= 1 leaves the text at rest in its colour and hides the copy. */
	void PlaceRoll(const FCCRoll& Roll, float T) const;
	TSet<TWeakObjectPtr<UPrimitiveComponent>> StaggerHidden;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> FallbackShapeMaterial;

	/** 0 = off air, 1 = fully on; eased when applied. */
	float Progress = 1.f;
	float TargetProgress = 1.f;
	bool bContentVisible = true;
	FTSTicker::FDelegateHandle TransitionTicker;
	FTSTicker::FDelegateHandle AnimationTicker;
	bool OnAnimationTicker(float DeltaSeconds);

	// Text fit audit: every visible text inside the graphic's own box, checked once per settled state on air
	// (the same texts in the same places two ticks running, no transition under way). Overflows go to the log
	// as "TEXTFIT|graphic|part|text|left/top/right/bottom px" (scripts/check_text_fit.sh reads them).
	FTSTicker::FDelegateHandle AuditTicker;
	bool OnAuditTicker(float DeltaSeconds);
	uint32 AuditLastSignature = 0;
	uint32 AuditDoneSignature = 0;
	TSet<FString> AuditReported;

	bool bWarnedFallbackMaterial = false;
	bool bWarnedRuntimeFont = false;
	bool bWarnedFontPages = false;
};
