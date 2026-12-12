#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "Components/TextRenderComponent.h"
#include "CCQBDuel.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/** One quarterback's line as received. Stats are display strings, compared as such to find changes. */
struct FCCDuelSide
{
	FString Passer;
	FString Team;
	FString Stats[4]; // "33/46", "478", "6", "3"
	FString Note;
};

/**
 * Quarterback duel for a Classic replay (card slot, 640x500 plus a REPLAY tag above it; the stat card's spot):
 *
 *   QB DUEL                                                  kicker (DATA DELAYED replaces it)
 *   PATRICK MAHOMES                          JARED GOFF      names; team codes under them
 *   KC                                              LAR
 *        33/46            CMP/ATT            31/49
 *         478               YDS               413           a value that just changed is underlined in accent
 *          6                TD                 4
 *          3                INT                0
 *                                       +1 RUSH TD          note under each side (e.g. a QB's rushing TD)
 *   Play-by-play data: nflverse (nflverse-data / nflfastR), CC BY 4.0
 *
 * Away on the left, home on the right, as the bug. Underlines last HighlightSeconds after the update that
 * changed the value, so a viewer can see what the last play did.
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC QB Duel"))
class COMMONCOURTBROADCAST_API ACCQBDuel : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	static constexpr int32 NumStats = 4; // CMP/ATT, YDS, TD, INT

	ACCQBDuel();

	/**
	 * Sets both lines in one call. Per side: Passer (required), Team, CmpAtt ("33-46"), Yards, TD, INT, Note
	 * (free text under the line, e.g. "+1 RUSH TD", or empty). Credit: the data credit line (required).
	 * Refused (logged, nothing changes) if a passer or the credit is empty, a CmpAtt isn't
	 * completions-attempts with completions <= attempts, or TD / INT is negative.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "QBDuel")
	void UpdateQBDuel(const FString& AwayPasser, const FString& AwayTeam, const FString& AwayCmpAtt, int32 AwayYards, int32 AwayTD, int32 AwayINT, const FString& AwayNote,
		const FString& HomePasser, const FString& HomeTeam, const FString& HomeCmpAtt, int32 HomeYards, int32 HomeTD, int32 HomeINT, const FString& HomeNote,
		const FString& Credit);

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UStaticMeshComponent> CardPanel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UStaticMeshComponent> TopEdge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UStaticMeshComponent> LabelColumn;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UStaticMeshComponent> ReplayPlate;

	/** Accent underlines under changed values, and the REPLAY tag's frame. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UInstancedStaticMeshComponent> Underlines;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UInstancedStaticMeshComponent> Frames;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UTextRenderComponent> KickerText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UTextRenderComponent> AwayNameText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UTextRenderComponent> HomeNameText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UTextRenderComponent> AwayTeamText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UTextRenderComponent> HomeTeamText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TArray<TObjectPtr<UTextRenderComponent>> LabelTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TArray<TObjectPtr<UTextRenderComponent>> AwayValueTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TArray<TObjectPtr<UTextRenderComponent>> HomeValueTexts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UTextRenderComponent> AwayNoteText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UTextRenderComponent> HomeNoteText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UTextRenderComponent> CreditText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QBDuel|Components")
	TObjectPtr<UTextRenderComponent> ReplayText;

	// ---------- Layout and data limits ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QBDuel|Layout", meta = (ClampMin = "100"))
	float CardWidth = 640.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QBDuel|Layout", meta = (ClampMin = "100"))
	float CardHeight = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QBDuel|Layout", meta = (ClampMin = "10"))
	float ReplayTagHeight = 52.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QBDuel|Layout", meta = (ClampMin = "0"))
	float ReplayTagGap = 12.f;

	/** How long a changed value stays underlined. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QBDuel|Layout", meta = (ClampMin = "0.1"))
	float HighlightSeconds = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QBDuel|Data", meta = (ClampMin = "1"))
	int32 MaxPasserLength = 22;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QBDuel|Data", meta = (ClampMin = "1"))
	int32 MaxNoteLength = 24;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QBDuel|Data", meta = (ClampMin = "1"))
	int32 MaxCreditLength = 80;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QBDuel|Data")
	FString Kicker = TEXT("QB DUEL");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "QBDuel|Data")
	FString ReplayTagText = TEXT("REPLAY");

	// ---------- Latest received (held while data is delayed) ----------

	/** "passer|team|cmp/att|yds|td|int|note" per side, for reading back. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "QBDuel|Data")
	FString AwayValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "QBDuel|Data")
	FString HomeValue;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "QBDuel|Data")
	FString CreditValue;

	// ---------- On screen (read-only, for checks) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "QBDuel|On Screen")
	FString ShownAwayPasser;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "QBDuel|On Screen")
	FString ShownHomePasser;

	/** "cmp/att|yds|td|int", e.g. "33/46|478|6|3". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "QBDuel|On Screen")
	FString ShownAwayLine;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "QBDuel|On Screen")
	FString ShownHomeLine;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "QBDuel|On Screen")
	FString ShownAwayNote;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "QBDuel|On Screen")
	FString ShownHomeNote;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "QBDuel|On Screen")
	FString ShownTeams;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "QBDuel|On Screen")
	FString ShownCredit;

	/** Values the last shown update changed, e.g. ["home CMP/ATT", "home YDS"]; empty when the passers changed. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "QBDuel|On Screen")
	TArray<FString> ShownChanged;

	/** Underlines drawn now (0 once HighlightSeconds have passed). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "QBDuel|On Screen")
	int32 UnderlinesVisible = 0;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(CardWidth, CardHeight); }
	virtual FBox2D GetLayoutBounds() const override;
	virtual void CommitLatestToShown() override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;
	virtual bool TickAnimation(float DeltaSeconds) override;

private:
	UInstancedStaticMeshComponent* MakeISM(const TCHAR* Name);
	void PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size, EHorizTextAligment Align) const;
	void AddBar(UInstancedStaticMeshComponent* ISM, float X, float Y, float W, float H) const;
	static bool ParseCmpAtt(const FString& In, int32& Cmp, int32& Att);
	FString Line(const FCCDuelSide& Side) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;

	FCCDuelSide LatestAway, LatestHome, ShownAway, ShownHome;

	/** Per value: 0..3 away, 4..7 home. */
	bool bChanged[2 * NumStats] = {};
	float HighlightLeft = 0.f;
};
