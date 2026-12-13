#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CCFrameCheck.generated.h"

/**
 * Pixel checks on the program output: renders one frame through the level's ProgramCamera (a camera actor
 * labelled ProgramCamera, docs/FRAME.md C), measures every visible text string of every on-air graphic, and checks
 * that nothing of an off-air graphic renders and that no two graphics overlap.
 * Called over Remote Control on the class default object:
 *   /Script/CommonCourtBroadcast.Default__CCFrameCheck  CheckProgramText
 */
UCLASS()
class COMMONCOURTBROADCAST_API UCCFrameCheck : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Renders 1920x1080 through ProgramCamera, saves it to Saved/CCChecks/<FrameName>.png (FrameName: letters,
	 * digits, - and _; empty means "program"), and returns one line per visible, non-empty text component of each
	 * on-air CC graphic:
	 *   "Actor|Component|x,y,w,h|ink|switches|verdict|inkleft,inkright"
	 * x,y,w,h: the string's box in the frame (px). ink: the fraction of the box in the text's own colour.
	 * switches: average ink/background changes along a pixel row. verdict: OK, SOLID (drawn as a block: no letter
	 * shapes), MISSING (nothing drawn) or SMALL (box under 6 px wide or 14 px tall; shape not judged). inkleft,inkright: the first and last
	 * frame columns holding ink (empty when none was measured), to check that neighbouring letters don't overlap.
	 * Then the whole-frame lines, all starting with "@" (each but @graphic is a problem):
	 *   "@graphic|Actor|x,y,w,h"            an on-air graphic and the frame box its visible parts cover
	 *   "@expect|missing|Actor" / "@expect|extra|Actor"   on air vs ExpectOnAir
	 *   "@offair|Actor|Component|x,y,w,h"   a part of an off-air graphic that is visible (it renders)
	 *   "@overlap|ActorA|ActorB|x,y,w,h"    two graphics with visible parts in the same place
	 *   "@stray|x,y,w,h|<pixels>|<near>"    lit pixels outside every on-air graphic; near: off-air graphics there
	 * ExpectOnAir: comma-separated actor names (CCScoreBug_1) or classes (CCScoreBug) that should be on air, and
	 * nothing else; "none" for an empty frame; empty to skip that check.
	 * The first line is "frame|WxH|<png path>|<strings>|<problems>", or "error|<why>".
	 */
	UFUNCTION(BlueprintCallable, Category = "CC|Checks")
	static TArray<FString> CheckProgramText(const FString& ExpectOnAir, const FString& FrameName);

	/**
	 * Motion check, on what the operator sees: reads the editor's level viewport (the one piloting ProgramCamera;
	 * if none is, the first perspective viewport is set to pilot it) on Frames consecutive engine frames (1-30),
	 * measures the text edges inside Region ("x,y,w,h" in program-canvas px, 1920x1080), and writes
	 * Saved/CCChecks/<FrameName>-motion.txt (plus a PNG crop per frame) when done. Returns at once:
	 *   "started|<viewport WxH>|<frame rect in the viewport>|<region in the viewport>" or "error|<why>".
	 * Each frame's line in the file: "frame|i|<mean edge width px>|<edges per row>|<edges per column>|<contrast>|<edges>",
	 * then "done". A smeared or doubled frame has wider edges, or more of them, than the same text at rest.
	 */
	UFUNCTION(BlueprintCallable, Category = "CC|Checks")
	static FString StartMotionCapture(const FString& FrameName, int32 Frames, const FString& Region);
};
