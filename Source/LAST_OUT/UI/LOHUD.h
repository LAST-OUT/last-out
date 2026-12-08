// LAST OUT - canvas HUD: minimap, compass, crew, weapon bar, prompts, progress and alerts.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "LOHUD.generated.h"

class ALOCharacter;
class ALOPlayerController;
class ALOPlayerState;
class USceneCaptureComponent2D;
class UFont;
class UTextureRenderTarget2D;

/** How a place shows on the minimap and the big map. */
struct FLOMapMark
{
	FName Icon;
	FLinearColor Color = FLinearColor::White;
	float Dot = 10.f;
	/** Pinned to the minimap edge when out of view. */
	bool bEdge = false;
};

UCLASS()
class LAST_OUT_API ALOHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** The N map, driven by the map page. Points are viewport pixels. Wheel zooms about the pointer. */
	void MapZoom(float Steps, const FVector2D& At);
	/** Drag: moves the map with the pointer. */
	void MapPan(const FVector2D& By);
	/** Right click: sets a waypoint (snapped to a nearby place), or clears it when clicked again. */
	void MapPoint(const FVector2D& At);
	/** Back to the whole map, or (bOnMe) zoomed in on you. */
	void MapReset(bool bOnMe);
	bool HasWaypoint() const { return bWaypoint; }

private:
	/** Size is in points on a 1080 high screen. Align 0 left, 0.5 centre, 1 right. */
	/** Face: 0 plain, 1 narrow slanted heading, 2 heavy slanted title. Returns the drawn width. */
	float Put(const FString& Text, const FLinearColor& Color, float X, float Y, float Size = 15.f, float Align = 0.f, uint8 Face = 0);
	void Box(const FLinearColor& Color, float X, float Y, float W, float H) { DrawRect(Color, X, Y, W, H); }
	/** Dark grimy plate, the base of every HUD block. */
	void Plate(float X, float Y, float W, float H, float Alpha = 0.72f);
	/** Slanted bar (parallelogram), leaning right by Skew pixels. */
	void Slant(const FLinearColor& Color, float X, float Y, float W, float H, float Skew);
	void Icon(FName Name, float X, float Y, float Size, const FLinearColor& Color);
	/** A white key cap with the key on it. Returns its width. */
	float KeyCap(const FString& Key, float X, float Y, float Size = 15.f);
	void DrawObjective(const ALOPlayerController* PC, const ALOCharacter* Character);
	void DrawMinimap(const ALOPlayerController* PC, const ALOPlayerState* PS, const FVector& Here);
	void DrawCompass(const ALOPlayerController* PC, const ALOPlayerState* PS, const FVector& Here);
	void DrawStatus(const ALOPlayerState* PS);
	void DrawCrew(const ALOPlayerState* PS, const ALOCharacter* Character);
	void DrawWeapons(const ALOPlayerState* PS, const ALOCharacter* Character);
	void DrawPrompts(const ALOPlayerController* PC, const ALOPlayerState* PS, const ALOCharacter* Character);
	/** Ticks (a ring for shotguns) sized to the real shot cone, kick after each shot, reload ring and hit markers. */
	void DrawCrosshair(const ALOPlayerController* PC, const ALOPlayerState* PS, const ALOCharacter* Character);
	float CrossGap = 0.f;
	void TakeMapPicture(const FVector& Here);
	/** The N page: the whole map, taken once from above, with every place you know of. */
	void DrawBigMap(const ALOPlayerController* PC, const ALOPlayerState* PS, const FVector& Here);
	static bool GetMapMark(const AActor* Place, const ALOPlayerState* PS, FLOMapMark& Out);

	/** Screen height / 1080. */
	float U = 1.f;
	/** The canvas only draws text that comes from a font object, so the style font gets one. */
	UPROPERTY(Transient) TObjectPtr<UFont> TextFont;
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> MapPicture;
	UPROPERTY(Transient) TObjectPtr<USceneCaptureComponent2D> MapCamera;
	FVector MapCentre = FVector(1.e9);
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> BigPicture;
	UPROPERTY(Transient) TObjectPtr<USceneCaptureComponent2D> BigCamera;
	FVector BigCentre = FVector::ZeroVector;
	float BigSpan = 20000.f;
	/** What the big map shows: its middle (world X, Y) and zoom (1 = the whole map). */
	FVector2D BigView = FVector2D::ZeroVector;
	float BigZoom = 1.f;
	/** Where the map was drawn last frame (X, Y, size in pixels), for the mouse. */
	FVector BigRect = FVector::ZeroVector;
	FVector2D MapToWorld(const FVector2D& At) const;
	void ClampBigView();
	/** The player's own waypoint, shown on both maps and the compass until reached. */
	bool bWaypoint = false;
	FVector Waypoint = FVector::ZeroVector;
	FString WaypointName;
	/** The first pictures can be taken before materials are ready, so a few more follow. */
	int32 MapRetakes = 4;
	double NextMapTake = 0.0;
};
