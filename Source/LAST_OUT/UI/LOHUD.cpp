#include "UI/LOHUD.h"

#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "Components/BoxComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "GameFramework/GameStateBase.h"
#include "Framework/Application/SlateApplication.h"
#include "Game/LOGameMode.h"
#include "Interaction/LOInteraction.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Player/LOUserSettings.h"
#include "Styling/CoreStyle.h"
#include "UI/LOStyle.h"
#include "World/LOSecurity.h"
#include "World/LOWorldActors.h"
#include "World/LOVehicle.h"
#include "World/LOCashPile.h"
#include "World/LOBase.h"
#include "World/LOInfra.h"
#include "World/LORoadblock.h"
#include "World/LOShopCounter.h"
#include "World/LOSafeArea.h"
#include "Game/LOShops.h"

static const FLinearColor Amber(0.80f, 0.56f, 0.06f);
static const FLinearColor Panel(0.008f, 0.01f, 0.006f, 0.7f);
static const FLinearColor Money(0.38f, 0.85f, 0.22f);
static const FLinearColor Cyan(0.3f, 0.85f, 0.75f);
static const FLinearColor Dim(0.55f, 0.56f, 0.5f);
static const FLinearColor HudInk(0.92f, 0.9f, 0.84f);
static const FLinearColor Hot(0.9f, 0.18f, 0.06f);
static const FLinearColor ExitGreen(0.3f, 0.9f, 0.3f);
/** A ringing alarm. */
static const FLinearColor AlarmRed(1.f, 0.18f, 0.1f);
/** Your own map waypoint. */
static const FLinearColor WaypointColor(1.f, 0.82f, 0.25f);
static constexpr float MapSpan = 16000.f;
static constexpr float MapView = 9000.f;

static FLinearColor GetRoleColor(ELOPlayerRole Role)
{
	return Role == ELOPlayerRole::Bluefor ? FLinearColor(0.2f, 0.45f, 1.f) : Role == ELOPlayerRole::Raider ? FLinearColor(1.f, 0.25f, 0.12f) : FLinearColor(0.75f, 0.7f, 0.45f);
}

static FName GetRoleIcon(const ALOPlayerState* PS)
{
	return PS->PlayerRole == ELOPlayerRole::Bluefor ? FName("Badge") : PS->PlayerRole == ELOPlayerRole::Raider ? (PS->bMaskOn ? FName("Mask") : FName("Skull")) : FName("House");
}

float ALOHUD::Put(const FString& Text, const FLinearColor& Color, float X, float Y, float Size, float Align, uint8 Face)
{
	if (Text.IsEmpty() || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer())
	{
		return 0.f;
	}
	// Slate sizes are points at 96 dpi.
	const FSlateFontInfo Style = FCoreStyle::GetDefaultFontStyle(Face == 2 ? "BlackItalic" : Face == 1 ? "BoldCondensedItalic" : "Bold", FMath::Max(7, FMath::RoundToInt(Size * U * 0.75f)));
	if (!TextFont)
	{
		TextFont = NewObject<UFont>(this);
		TextFont->FontCacheType = EFontCacheType::Runtime;
		if (Style.CompositeFont.IsValid())
		{
			TextFont->GetMutableInternalCompositeFont() = *Style.CompositeFont;
		}
	}
	const FSlateFontInfo Font(TextFont, Style.Size, Style.TypefaceFontName);
	const float Width = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font).X;
	X -= Width * Align;
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), Font, Color);
	Item.EnableShadow(FLinearColor(0, 0, 0, 0.75f), FVector2D(1.5f * U, 1.5f * U));
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
	return Width;
}

void ALOHUD::Plate(float X, float Y, float W, float H, float Alpha)
{
	Box(FLinearColor(Panel.R, Panel.G, Panel.B, Alpha), X, Y, W, H);
	if (UTexture2D* Grime = LOStyle::Texture(TEXT("Grime")))
	{
		DrawTexture(Grime, X, Y, W, H, 0.f, 0.f, W / 256.f, H / 256.f, FLinearColor(1.f, 1.f, 1.f, 0.035f), BLEND_Translucent);
	}
}

void ALOHUD::Slant(const FLinearColor& Color, float X, float Y, float W, float H, float Skew)
{
	const FVector2D A(X + Skew, Y), B(X + W + Skew, Y), C(X + W, Y + H), D(X, Y + H);
	FCanvasTriangleItem First(A, B, C, GWhiteTexture);
	First.SetColor(Color);
	First.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(First);
	FCanvasTriangleItem Second(A, C, D, GWhiteTexture);
	Second.SetColor(Color);
	Second.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Second);
}

void ALOHUD::Icon(FName Name, float X, float Y, float Size, const FLinearColor& Color)
{
	// Icons live in Icons/; shapes shared with the menus (Disc) sit one folder up.
	UTexture2D* Picture = LOStyle::Texture(TEXT("Icons/") + Name.ToString());
	if (!Picture)
	{
		Picture = LOStyle::Texture(Name.ToString());
	}
	if (Picture)
	{
		DrawTexture(Picture, X, Y, Size, Size, 0.f, 0.f, 1.f, 1.f, Color, BLEND_Translucent);
	}
}

float ALOHUD::KeyCap(const FString& Key, float X, float Y, float Size)
{
	const float Pad = 5.f * U;
	const float Width = FMath::Max(Size * 1.25f * U, Put(Key, FLinearColor::Transparent, -10000.f, 0.f, Size, 0.f, 1) + Pad * 2.f);
	Box(HudInk, X, Y, Width, Size * 1.35f * U);
	Put(Key, FLinearColor(0.02f, 0.02f, 0.015f), X + Width * 0.5f, Y + Size * 0.08f * U, Size, 0.5f, 1);
	return Width;
}

void ALOHUD::DrawHUD()
{
	Super::DrawHUD();
	// Name signs turn to whoever is looking and fade out of the picture at a distance.
	if (const APlayerCameraManager* View = GetOwningPlayerController() ? GetOwningPlayerController()->PlayerCameraManager.Get() : nullptr)
	{
		const FVector Eye = View->GetCameraLocation();
		for (TActorIterator<ALOInteractableActor> It(GetWorld()); It; ++It)
		{
			if (UTextRenderComponent* Sign = It->Sign)
			{
				const FVector To = Eye - Sign->GetComponentLocation();
				Sign->SetHiddenInGame(To.SizeSquared() > FMath::Square(3500.0));
				Sign->SetWorldRotation(FRotator(0, To.Rotation().Yaw, 0));
			}
		}
	}
	const ALOPlayerController* PC = Cast<ALOPlayerController>(GetOwningPlayerController());
	const ALOPlayerState* PS = PC ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS)
	{
		return;
	}
	const ALOCharacter* Character = PC->GetPawn<ALOCharacter>();
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	U = FMath::Max(0.6f, H / 1080.f);

	DrawStatus(PS);
	for (int32 Index = 0; Index < PC->Messages.Num(); ++Index)
	{
		// Notices: a slanted dark strip with a yellow edge, stacked under the compass.
		const FString Text = PC->Messages[Index].Value.ToString().ToUpper();
		const float Y = 120.f * U + Index * 38.f * U;
		const float TextW = Put(Text, FLinearColor::Transparent, -10000.f, 0.f, 19.f, 0.f, 1);
		Slant(FLinearColor(0.01f, 0.012f, 0.008f, 0.78f), W * 0.5f - TextW * 0.5f - 22.f * U, Y - 3.f * U, TextW + 44.f * U, 32.f * U, 8.f * U);
		Box(Amber, W * 0.5f - TextW * 0.5f - 22.f * U, Y - 3.f * U, 4.f * U, 32.f * U);
		Put(Text, HudInk, W * 0.5f, Y, 19.f, 0.5f, 1);
	}
	// Alarms: a flashing red strip each, under the notices. Server-wide ones say so.
	{
		const double Real = FPlatformTime::Seconds();
		const bool bFlash = FMath::Fmod(Real, 0.8) < 0.5;
		float Y = 120.f * U + PC->Messages.Num() * 38.f * U + 4.f * U;
		const APawn* Me = GetOwningPawn();
		for (const TPair<FGuid, TPair<double, FLOAlarm>>& Pair : PC->Alarms)
		{
			const FLOAlarm& Alarm = Pair.Value.Value;
			if (Alarm.Seconds > 0.f && Real - Pair.Value.Key > Alarm.Seconds)
			{
				continue;
			}
			FString Text = (Alarm.bServerWide ? TEXT("SERVER ALERT  //  ") : TEXT("ALARM  //  ")) + Alarm.Title.ToString().ToUpper();
			if (!Alarm.Place.IsEmpty())
			{
				Text += TEXT("  //  ") + Alarm.Place.ToString().ToUpper();
			}
			if (Me)
			{
				Text += FString::Printf(TEXT("  %dM"), FMath::RoundToInt(FVector::Dist(Alarm.Location, Me->GetActorLocation()) / 100.0));
			}
			const float TextW = Put(Text, FLinearColor::Transparent, -10000.f, 0.f, 20.f, 0.f, 1);
			const FLinearColor Fill = bFlash ? FLinearColor(0.55f, 0.04f, 0.02f, 0.88f) : FLinearColor(0.22f, 0.02f, 0.01f, 0.85f);
			Slant(Fill, W * 0.5f - TextW * 0.5f - 52.f * U, Y - 3.f * U, TextW + 92.f * U, 34.f * U, 8.f * U);
			Icon(Alarm.bServerWide ? FName("Radio") : FName("Drill"), W * 0.5f - TextW * 0.5f - 38.f * U, Y + 1.f * U, 24.f * U, HudInk);
			Put(Text, HudInk, W * 0.5f + 8.f * U, Y, 20.f, 0.5f, 1);
			Y += 40.f * U;
		}
	}
	if (Character && !Character->IsDead())
	{
		const FVector Here = Character->GetActorLocation();
		if (bWaypoint && FVector::Dist2D(Here, Waypoint) < 1500.0)
		{
			bWaypoint = false; // Reached.
		}
		DrawMinimap(PC, PS, Here);
		DrawCompass(PC, PS, Here);
		DrawObjective(PC, Character);
		DrawCrew(PS, Character);
		DrawWeapons(PS, Character);
		DrawPrompts(PC, PS, Character);
		if (PC->GetPage() == ELOMenuPage::Map)
		{
			DrawBigMap(PC, PS, Here);
		}
	}
	else if (!PS->bExtracted && !PS->bShiftOver)
	{
		Box(FLinearColor(0.f, 0.f, 0.f, 0.35f), 0.f, H * 0.38f, W, 150.f * U);
		Put(TEXT("YOU ARE DOWN"), Hot, W * 0.5f, H * 0.38f + 18.f * U, 64.f, 0.5f, 2);
		Put(TEXT("BACK ON YOUR FEET IN A MOMENT"), Dim, W * 0.5f, H * 0.38f + 100.f * U, 18.f, 0.5f, 1);
	}
}

// ---------------------------------------------------------------- Map

bool ALOHUD::GetMapMark(const AActor* Place, const ALOPlayerState* PS, FLOMapMark& Out)
{
	const FLinearColor Plain(0.85f, 0.8f, 0.6f);
	auto Set = [&Out](FName Icon, const FLinearColor& Color, float Dot = 10.f, bool bEdge = false) { Out = { Icon, Color, Dot, bEdge }; return true; };
	if (const ALOVehicle* Car = Cast<ALOVehicle>(Place))
	{
		return Car->OwnerName == PS->GetPlayerName() && Set("Vehicle", Amber, 11.f, true);
	}
	if (Place->IsA<ALOExtractionPoint>())
	{
		return Set("Flag", FLinearColor(0.3f, 0.9f, 0.3f), 11.f, PS->PlayerRole == ELOPlayerRole::Raider);
	}
	if (Place->IsA<ALODutyTerminal>())
	{
		return Set("Badge", FLinearColor(0.25f, 0.5f, 1.f), 11.f);
	}
	// Sell points: the market always; the Fence only shows to someone masked (it moves every server).
	if (Place->IsA<ALOMarketTerminal>() || (Place->IsA<ALOFence>() && PS->bMaskOn) || Place->IsA<ALOSmugglerVan>())
	{
		return Set("Cash", Money);
	}
	if (const ALOSupplyTarget* Job = Cast<ALOSupplyTarget>(Place))
	{
		// Robbable spots get a pictogram each, as on a city map.
		const FString Id = Job->ObjectiveId.ToString();
		const FName Pictogram = Id.StartsWith(TEXT("Exchange")) ? (Id.Contains(TEXT("Case")) ? FName("Gem") : Id.Contains(TEXT("Gold")) ? FName("Gold") : FName("Bank"))
			: Id == TEXT("FuelDepot") ? FName("Jerrycan") : Id == TEXT("ColdStore") ? FName("Medkit") : Id == TEXT("SignalRoom") ? FName("Radio") : Id == TEXT("GridStore") ? FName("Cell")
			: Id == TEXT("FreightCage") ? FName("Crate") : Id == TEXT("MilitaryPost") || Id == TEXT("BunkerCache") ? FName("Rifle") : FName("Target");
		return Set(Pictogram, FLinearColor(0.92f, 0.88f, 0.78f));
	}
	if (const ALOShopCounter* Shop = Cast<ALOShopCounter>(Place))
	{
		// Street stores: each with its own pictogram, in shop gold.
		const FLOShopRow* Store = LOShops::FindStore(Shop->ShopId);
		return Store && Set(Store->IconName.IsNone() ? FName("Cash") : Store->IconName, FLinearColor(1.f, 0.78f, 0.35f));
	}
	// Safe area (North Plaza): supply terminals, lockers, the casino tables and the barter door.
	if (const ALOSafeDesk* Desk = Cast<ALOSafeDesk>(Place))
	{
		const FLinearColor Safe(0.45f, 0.95f, 0.75f);
		return Set(Desk->Service == ELODeskService::Stash ? FName("Atm") : Desk->Service == ELODeskService::Board ? FName("Board") : FName("Crate"), Safe);
	}
	if (Place->IsA<ALOLocker>())
	{
		return Set("Key", Plain);
	}
	if (Place->IsA<ALORouletteTable>())
	{
		return Set("Roulette", FLinearColor(1.f, 0.78f, 0.35f));
	}
	if (Place->IsA<ALOBarterDoor>())
	{
		return Set("Door", Plain);
	}
	if (Place->IsA<ALOOutfitter>())
	{
		return Set("Rifle", Plain);
	}
	if (Place->IsA<ALOMotorPool>())
	{
		return Set("Key", Plain);
	}
	if (const ALOInfraSite* Site = Cast<ALOInfraSite>(Place))
	{
		return Site->Kind != ELOInfraKind::None && Set(Site->Kind == ELOInfraKind::Armoury ? FName("Rifle") : Site->Kind == ELOInfraKind::Quartermaster ? FName("Vest") : FName("Wrench"), FLinearColor(0.55f, 0.75f, 0.45f));
	}
	if (const ALOPlot* Plot = Cast<ALOPlot>(Place))
	{
		return Plot->OwnerName == PS->GetPlayerName() && Set("House", Cyan, 11.f, true);
	}
	return false;
}

void ALOHUD::DrawBigMap(const ALOPlayerController* PC, const ALOPlayerState* PS, const FVector& Here)
{
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	if (!BigPicture)
	{
		// The playable ground: every district box and every place you can use.
		FBox Area(ForceInit);
		for (TActorIterator<ALOZoneVolume> It(GetWorld()); It; ++It)
		{
			Area += It->Box->Bounds.GetBox();
		}
		for (TActorIterator<ALOInteractableActor> It(GetWorld()); It; ++It)
		{
			Area += It->GetActorLocation();
		}
		Area += Here;
		BigCentre = Area.GetCenter();
		BigSpan = FMath::Clamp(float(FMath::Max(Area.GetSize().X, Area.GetSize().Y)) * 1.06f, 6000.f, 240000.f);  // the whole archipelago fits
		BigPicture = NewObject<UTextureRenderTarget2D>(this);
		BigPicture->RenderTargetFormat = RTF_RGBA8_SRGB;
		BigPicture->ClearColor = FLinearColor(0.03f, 0.035f, 0.025f);
		const int32 Res = BigSpan > 60000.f ? 4096 : 2048;  // keep about half a metre a pixel on the wide map
		BigPicture->InitAutoFormat(Res, Res);
		USceneCaptureComponent2D* Camera = NewObject<USceneCaptureComponent2D>(this);
		Camera->TextureTarget = BigPicture;
		Camera->ProjectionType = ECameraProjectionMode::Orthographic;
		Camera->OrthoWidth = BigSpan;
		Camera->CaptureSource = SCS_BaseColor;
		Camera->bCaptureEveryFrame = false;
		Camera->bCaptureOnMovement = false;
		Camera->ShowFlags.SetFog(false);
		Camera->ShowFlags.SetSkeletalMeshes(false);
		Camera->ShowFlags.SetParticles(false);
		Camera->ShowFlags.SetTextRender(false);
		Camera->RegisterComponentWithWorld(GetWorld());
		Camera->SetWorldLocationAndRotation(FVector(BigCentre.X, BigCentre.Y, Area.Max.Z + 12000.0), FRotator(-90.f, 0.f, 0.f));
		Camera->CaptureScene();
		BigCamera = Camera;
		BigView = FVector2D(BigCentre.X, BigCentre.Y);
		BigZoom = 1.f;
	}
	Box(FLinearColor(0.f, 0.f, 0.f, 0.78f), 0.f, 0.f, W, H);
	const float Size = H * 0.84f, X = (W - Size) * 0.5f, Y = H * 0.1f;
	BigRect = FVector(X, Y, Size);
	const float ViewSpan = BigSpan / BigZoom;
	Plate(X - 6.f * U, Y - 6.f * U, Size + 12.f * U, Size + 12.f * U, 0.9f);
	DrawTexture(BigPicture, X, Y, Size, Size, 0.5f + float(BigView.Y - BigCentre.Y) / BigSpan - 0.5f / BigZoom, 0.5f - float(BigView.X - BigCentre.X) / BigSpan - 0.5f / BigZoom,
		1.f / BigZoom, 1.f / BigZoom, FLinearColor(1.f, 0.96f, 0.85f), BLEND_Opaque);
	// A thin yellow frame with heavier corners.
	const float F = 3.f * U, C = 40.f * U, L = X - F, T = Y - F, S = Size + 2.f * F;
	Box(Amber, L, T, S, F * 0.5f);
	Box(Amber, L, T + S - F * 0.5f, S, F * 0.5f);
	Box(Amber, L, T, F * 0.5f, S);
	Box(Amber, L + S - F * 0.5f, T, F * 0.5f, S);
	for (const FVector2D& Corner : { FVector2D(L, T), FVector2D(L + S - C, T), FVector2D(L, T + S - F), FVector2D(L + S - C, T + S - F) })
	{
		Box(Amber, Corner.X, Corner.Y, C, F);
	}
	for (const FVector2D& Corner : { FVector2D(L, T), FVector2D(L + S - F, T), FVector2D(L, T + S - C), FVector2D(L + S - F, T + S - C) })
	{
		Box(Amber, Corner.X, Corner.Y, F, C);
	}
	// North (+X) up, east (+Y) right, as on the minimap.
	auto ToScreen = [&](const FVector& At) { return FVector2D(X + Size * (0.5f + float(At.Y - BigView.Y) / ViewSpan), Y + Size * (0.5f - float(At.X - BigView.X) / ViewSpan)); };
	auto Inside = [&](const FVector2D& P) { return P.X > X && P.X < X + Size && P.Y > Y && P.Y < Y + Size; };
	// District names in their middle, biggest districts first; a name that would land on another is left out.
	TArray<const ALOZoneVolume*> Zones;
	for (TActorIterator<ALOZoneVolume> It(GetWorld()); It; ++It)
	{
		Zones.Add(*It);
	}
	Zones.Sort([](const ALOZoneVolume& A, const ALOZoneVolume& B) { return A.Box->Bounds.BoxExtent.SizeSquared2D() > B.Box->Bounds.BoxExtent.SizeSquared2D(); });
	TArray<FBox2D> Named;
	for (const ALOZoneVolume* Volume : Zones)
	{
		const FLOZoneRow& Zone = ULOGameSettings::FindZone(Volume->ZoneId);
		const FVector2D P = ToScreen(Volume->Box->Bounds.Origin);
		if (Zone.DisplayName.IsEmpty() || !Inside(P))
		{
			continue;
		}
		const FString Name = Zone.DisplayName.ToString().ToUpper();
		const float TextW = Put(Name, FLinearColor::Transparent, -10000.f, 0.f, 24.f, 0.f, 2);
		const FBox2D Rect(FVector2D(P.X - TextW * 0.5f - 6.f * U, P.Y - 16.f * U), FVector2D(P.X + TextW * 0.5f + 6.f * U, P.Y + 16.f * U));
		if (!Named.ContainsByPredicate([&Rect](const FBox2D& Other) { return Other.Intersect(Rect); }))
		{
			Named.Add(Rect);
			Put(Name, FLinearColor(1.f, 1.f, 1.f, 0.85f), P.X, P.Y - 14.f * U, 24.f, 0.5f, 2);
		}
	}
	auto Badge = [&](const FVector& At, const FLinearColor& Color, float Dot, FName IconName)
	{
		const FVector2D P = ToScreen(At);
		if (!Inside(P))
		{
			return;
		}
		const float D = Dot * 1.25f * U;
		Icon("Disc", P.X - D * 0.9f, P.Y - D * 0.9f, D * 1.8f, FLinearColor(0.f, 0.f, 0.f, 0.85f));
		Icon("Disc", P.X - D * 0.75f, P.Y - D * 0.75f, D * 1.5f, Color);
		Icon(IconName, P.X - D * 0.45f, P.Y - D * 0.45f, D * 0.9f, FLinearColor(0.02f, 0.02f, 0.015f));
	};
	// Exits this server opened (two fixed, one or two of the random ones), named so the random ones are easy to find.
	for (TActorIterator<ALOExitLine> It(GetWorld()); It; ++It)
	{
		const FVector2D P = ToScreen(It->GetActorLocation());
		if (It->bOpen && Inside(P))
		{
			Badge(It->GetActorLocation(), ExitGreen, 13.f, "Flag");
			Put(It->ExitName.ToString().ToUpper(), ExitGreen, P.X, P.Y + 16.f * U, 15.f, 0.5f, 1);
		}
	}
	// Safe-area gates: always named, at every zoom, because they are the way in and out.
	for (TActorIterator<ALOSafeGate> It(GetWorld()); It; ++It)
	{
		const FLinearColor Gate(0.45f, 0.95f, 0.75f);
		Badge(It->GetActorLocation(), Gate, 12.f, "Door");
		const FVector2D P = ToScreen(It->GetActorLocation());
		if (Inside(P))
		{
			const FString Name = FString::Printf(TEXT("%s GATE"), *It->GateName.ToString().ToUpper());
			const float TextW = Put(Name, FLinearColor::Transparent, -10000.f, 0.f, 13.f, 0.f, 1);
			Named.Add(FBox2D(FVector2D(P.X - TextW * 0.5f - 4.f * U, P.Y + 14.f * U), FVector2D(P.X + TextW * 0.5f + 4.f * U, P.Y + 32.f * U)));
			Box(FLinearColor(0.f, 0.f, 0.f, 0.7f), P.X - TextW * 0.5f - 4.f * U, P.Y + 14.f * U, TextW + 8.f * U, 18.f * U);
			Put(Name, Gate, P.X, P.Y + 14.f * U, 13.f, 0.5f, 1);
		}
	}
	for (TActorIterator<ALOInteractableActor> It(GetWorld()); It; ++It)
	{
		// Zoomed right out, the hundreds of loot spots would bury everything else: they show from about 600 m across.
		FLOMapMark Mark;
		if ((ViewSpan < 60000.f || !It->IsA<ALOSupplyTarget>()) && GetMapMark(*It, PS, Mark))
		{
			Badge(It->GetActorLocation(), Mark.Color, Mark.Dot, Mark.Icon);
			// Zoomed in, places get their names.
			const FVector2D P = ToScreen(It->GetActorLocation());
			const FText Title = ViewSpan < 32000.f ? It->GetInteractTitle() : FText::GetEmpty();
			if (!Title.IsEmpty() && Inside(P))
			{
				const FString Name = Title.ToString().ToUpper();
				const float TextW = Put(Name, FLinearColor::Transparent, -10000.f, 0.f, 12.f, 0.f, 1);
				// Packed rooms: a label that would sit on another one is left to the next zoom step.
				const FBox2D Rect(FVector2D(P.X - TextW * 0.5f - 4.f * U, P.Y + 14.f * U), FVector2D(P.X + TextW * 0.5f + 4.f * U, P.Y + 31.f * U));
				if (Named.ContainsByPredicate([&Rect](const FBox2D& Other) { return Other.Intersect(Rect); }))
				{
					continue;
				}
				Named.Add(Rect);
				Box(FLinearColor(0.f, 0.f, 0.f, 0.6f), P.X - TextW * 0.5f - 4.f * U, P.Y + 14.f * U, TextW + 8.f * U, 17.f * U);
				Put(Name, Mark.Color, P.X, P.Y + 14.f * U, 12.f, 0.5f, 1);
			}
		}
	}
	for (const TPair<FGuid, FLORaidAlert>& Pair : PC->Alerts)
	{
		Badge(Pair.Value.Location, Hot, 12.f, "Target");
	}
	for (const TPair<FGuid, TPair<double, FLOAlarm>>& Pair : PC->Alarms)
	{
		Badge(Pair.Value.Value.Location, AlarmRed, 13.f, "Drill");
	}
	if (bWaypoint)
	{
		const FVector2D P = ToScreen(Waypoint);
		if (Inside(P))
		{
			Icon("Pin", P.X - 14.f * U, P.Y - 28.f * U, 28.f * U, FLinearColor(0.f, 0.f, 0.f, 0.85f));
			Icon("Pin", P.X - 12.f * U, P.Y - 26.f * U, 24.f * U, WaypointColor);
			if (!WaypointName.IsEmpty())
			{
				Put(WaypointName.ToUpper(), WaypointColor, P.X, P.Y + 2.f * U, 13.f, 0.5f, 1);
			}
		}
	}
	for (TActorIterator<ALOCharacter> It(GetWorld()); It; ++It)
	{
		const ALOPlayerState* Other = It->GetPlayerState<ALOPlayerState>();
		if (Other && Other != PS && !It->IsDead() && PS->IsAlly(Other) && Other->PlayerRole == PS->PlayerRole)
		{
			const FVector2D P = ToScreen(It->GetActorLocation());
			Box(FLinearColor(0, 0, 0, 0.8f), P.X - 6.f * U, P.Y - 6.f * U, 12.f * U, 12.f * U);
			Box(Cyan, P.X - 4.5f * U, P.Y - 4.5f * U, 9.f * U, 9.f * U);
		}
	}
	if (PC->GuideTarget.IsValid())
	{
		Badge(PC->GuideTarget->GetActorLocation(), Cyan, 12.f, "Target");
	}
	// You: an arrow, held on the frame when the view is elsewhere.
	FVector2D Me = ToScreen(Here);
	Me.X = FMath::Clamp(Me.X, X + 14.f * U, X + Size - 14.f * U);
	Me.Y = FMath::Clamp(Me.Y, Y + 14.f * U, Y + Size - 14.f * U);
	const float Yaw = FMath::DegreesToRadians(PC->GetControlRotation().Yaw);
	const FVector2D Ahead(FMath::Sin(Yaw), -FMath::Cos(Yaw)), Side(-Ahead.Y, Ahead.X);
	FCanvasTriangleItem Shadow(Me + Ahead * 17.f * U, Me - Ahead * 11.f * U + Side * 11.f * U, Me - Ahead * 11.f * U - Side * 11.f * U, GWhiteTexture);
	Shadow.SetColor(FLinearColor(0, 0, 0, 0.9f));
	Canvas->DrawItem(Shadow);
	FCanvasTriangleItem Arrow(Me + Ahead * 13.f * U, Me - Ahead * 8.f * U + Side * 8.f * U, Me - Ahead * 8.f * U - Side * 8.f * U, GWhiteTexture);
	Arrow.SetColor(Cyan);
	Canvas->DrawItem(Arrow);
	// Title and key help.
	const FLOZoneRow& Zone = ULOGameSettings::FindZone(PS->ZoneId);
	Put(TEXT("MAP"), HudInk, X, Y - 62.f * U, 40.f, 0.f, 2);
	Put((Zone.DisplayName.IsEmpty() ? FString(TEXT("Ashford Reach")) : Zone.DisplayName.ToString()).ToUpper(), Amber, X + 110.f * U, Y - 46.f * U, 22.f, 0.f, 1);
	Put(TEXT("N"), HudInk, X + Size * 0.5f, Y + 4.f * U, 18.f, 0.5f, 1);
	if (BigZoom > 1.01f)
	{
		Put(FString::Printf(TEXT("x%.1f"), BigZoom), Amber, X + Size, Y - 46.f * U, 22.f, 1.f, 1);
	}
	if (bWaypoint)
	{
		Put(FString::Printf(TEXT("WAYPOINT  %dM"), FMath::RoundToInt(FVector::Dist2D(Waypoint, Here) / 100.0)), WaypointColor, X + Size, Y - 22.f * U, 15.f, 1.f, 1);
	}
	// Key help along the bottom edge.
	struct FHelp { const TCHAR* Key; const TCHAR* Text; };
	const FHelp Help[] = { { TEXT("WHEEL"), TEXT("ZOOM") }, { TEXT("DRAG"), TEXT("MOVE") }, { TEXT("RMB"), TEXT("WAYPOINT") }, { TEXT("SPACE"), TEXT("ON ME") }, { TEXT("N"), TEXT("CLOSE") } };
	float KeyX = X;
	for (const FHelp& Entry : Help)
	{
		KeyX += KeyCap(Entry.Key, KeyX, Y + Size + 14.f * U, 15.f) + 8.f * U;
		KeyX += Put(Entry.Text, HudInk, KeyX, Y + Size + 14.f * U, 15.f, 0.f, 1) + 22.f * U;
	}
}

FVector2D ALOHUD::MapToWorld(const FVector2D& At) const
{
	const float ViewSpan = BigSpan / BigZoom;
	return FVector2D(BigView.X - ((At.Y - BigRect.Y) / BigRect.Z - 0.5f) * ViewSpan, BigView.Y + ((At.X - BigRect.X) / BigRect.Z - 0.5f) * ViewSpan);
}

void ALOHUD::ClampBigView()
{
	// The view never leaves the picture.
	const double Room = BigSpan * (0.5 - 0.5 / BigZoom);
	BigView.X = FMath::Clamp(BigView.X, BigCentre.X - Room, BigCentre.X + Room);
	BigView.Y = FMath::Clamp(BigView.Y, BigCentre.Y - Room, BigCentre.Y + Room);
}

void ALOHUD::MapZoom(float Steps, const FVector2D& At)
{
	if (BigRect.Z <= 0.f)
	{
		return;
	}
	const bool bOver = At.X > BigRect.X && At.X < BigRect.X + BigRect.Z && At.Y > BigRect.Y && At.Y < BigRect.Y + BigRect.Z;
	const FVector2D Pointer = bOver ? At : FVector2D(BigRect.X + BigRect.Z * 0.5f, BigRect.Y + BigRect.Z * 0.5f);
	// The ground under the pointer stays under it.
	const FVector2D Before = MapToWorld(Pointer);
	BigZoom = FMath::Clamp(BigZoom * FMath::Pow(1.25f, Steps), 1.f, FMath::Max(6.f, BigSpan / 16000.f));
	const float ViewSpan = BigSpan / BigZoom;
	BigView.X = Before.X + ((Pointer.Y - BigRect.Y) / BigRect.Z - 0.5f) * ViewSpan;
	BigView.Y = Before.Y - ((Pointer.X - BigRect.X) / BigRect.Z - 0.5f) * ViewSpan;
	ClampBigView();
}

void ALOHUD::MapPan(const FVector2D& By)
{
	if (BigRect.Z > 0.f)
	{
		const float ViewSpan = BigSpan / BigZoom;
		BigView.X += By.Y / BigRect.Z * ViewSpan;
		BigView.Y -= By.X / BigRect.Z * ViewSpan;
		ClampBigView();
	}
}

void ALOHUD::MapReset(bool bOnMe)
{
	const APawn* Me = GetOwningPawn();
	if (bOnMe && Me)
	{
		BigZoom = FMath::Clamp(BigSpan / 20000.f, 1.f, FMath::Max(6.f, BigSpan / 16000.f));  // about 200 m across
		BigView = FVector2D(Me->GetActorLocation().X, Me->GetActorLocation().Y);
	}
	else
	{
		BigZoom = 1.f;
		BigView = FVector2D(BigCentre.X, BigCentre.Y);
	}
	ClampBigView();
}

void ALOHUD::MapPoint(const FVector2D& At)
{
	const ALOPlayerController* PC = Cast<ALOPlayerController>(GetOwningPlayerController());
	const ALOPlayerState* PS = PC ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
	const APawn* Me = GetOwningPawn();
	if (!PS || !Me || BigRect.Z <= 0.f || At.X < BigRect.X || At.X > BigRect.X + BigRect.Z || At.Y < BigRect.Y || At.Y > BigRect.Y + BigRect.Z)
	{
		return;
	}
	const float ViewSpan = BigSpan / BigZoom;
	const float PerPixel = ViewSpan / BigRect.Z;
	const FVector2D Ground = MapToWorld(At);
	// Clicking the waypoint again clears it.
	if (bWaypoint && FVector2D::Distance(Ground, FVector2D(Waypoint.X, Waypoint.Y)) < 18.f * U * PerPixel)
	{
		bWaypoint = false;
		return;
	}
	// Snap to a place you can see on the map, so a shop or an exit is easy to pick.
	double Best = FMath::Square(18.f * U * PerPixel);
	const AActor* Snap = nullptr;
	FString SnapName;
	for (TActorIterator<ALOExitLine> It(GetWorld()); It; ++It)
	{
		const double D = FVector2D::DistSquared(Ground, FVector2D(It->GetActorLocation().X, It->GetActorLocation().Y));
		if (It->bOpen && D < Best)
		{
			Best = D;
			Snap = *It;
			SnapName = It->ExitName.ToString();
		}
	}
	for (TActorIterator<ALOInteractableActor> It(GetWorld()); It; ++It)
	{
		FLOMapMark Mark;
		const double D = FVector2D::DistSquared(Ground, FVector2D(It->GetActorLocation().X, It->GetActorLocation().Y));
		if (D < Best && GetMapMark(*It, PS, Mark))
		{
			Best = D;
			Snap = *It;
			SnapName = It->GetInteractTitle().ToString();
		}
	}
	bWaypoint = true;
	Waypoint = Snap ? Snap->GetActorLocation() : FVector(Ground.X, Ground.Y, Me->GetActorLocation().Z);
	WaypointName = Snap ? SnapName : FString();
}

void ALOHUD::TakeMapPicture(const FVector& Here)
{
	if (!MapPicture)
	{
		MapPicture = NewObject<UTextureRenderTarget2D>(this);
		MapPicture->RenderTargetFormat = RTF_RGBA8_SRGB;
		MapPicture->ClearColor = FLinearColor(0.03f, 0.035f, 0.025f);
		MapPicture->InitAutoFormat(768, 768);
		MapCamera = NewObject<USceneCaptureComponent2D>(this);
		MapCamera->TextureTarget = MapPicture;
		MapCamera->ProjectionType = ECameraProjectionMode::Orthographic;
		MapCamera->OrthoWidth = MapSpan;
		MapCamera->CaptureSource = SCS_BaseColor;
		MapCamera->bCaptureEveryFrame = false;
		MapCamera->bCaptureOnMovement = false;
		MapCamera->ShowFlags.SetFog(false);
		MapCamera->ShowFlags.SetSkeletalMeshes(false);
		MapCamera->ShowFlags.SetParticles(false);
		MapCamera->ShowFlags.SetTextRender(false);
		MapCamera->RegisterComponentWithWorld(GetWorld());
	}
	MapCentre = Here;
	// Straight down, north (+X) at the top.
	MapCamera->SetWorldLocationAndRotation(FVector(Here.X, Here.Y, Here.Z + 9000.0), FRotator(-90.f, 0.f, 0.f));
	MapCamera->CaptureScene();
}

void ALOHUD::DrawMinimap(const ALOPlayerController* PC, const ALOPlayerState* PS, const FVector& Here)
{
	const float Size = 236.f * U, X = 26.f * U, Y = 26.f * U;
	const double Now = GetWorld()->GetTimeSeconds();
	if (FVector::Dist2D(Here, MapCentre) > (MapSpan - MapView) * 0.45f || (MapRetakes > 0 && Now > NextMapTake))
	{
		--MapRetakes;
		NextMapTake = Now + 4.0;
		TakeMapPicture(Here);
	}
	Plate(X - 4.f * U, Y - 4.f * U, Size + 8.f * U, Size + 8.f * U, 0.85f);
	if (MapPicture)
	{
		const float Span = MapView / MapSpan;
		const float Left = 0.5f + float(Here.Y - MapCentre.Y) / MapSpan - Span * 0.5f;
		const float Top = 0.5f - float(Here.X - MapCentre.X) / MapSpan - Span * 0.5f;
		// Warm, slightly washed map: reads like a field chart.
		DrawTexture(MapPicture, X, Y, Size, Size, Left, Top, Span, Span, FLinearColor(1.f, 0.96f, 0.85f), BLEND_Opaque);
	}
	// Sight-picture corners.
	if (UTexture2D* Corners = LOStyle::Texture(TEXT("Brackets")))
	{
		DrawTexture(Corners, X - 4.f * U, Y - 4.f * U, Size + 8.f * U, Size + 8.f * U, 0.f, 0.f, 1.f, 1.f, Amber, BLEND_Translucent);
	}
	auto Blip = [&](const FVector& At, const FLinearColor& Color, float Dot, bool bEdge, FName IconName = NAME_None)
	{
		FVector2D Off(float(At.Y - Here.Y) / MapView * Size, -float(At.X - Here.X) / MapView * Size);
		const float Limit = Size * 0.5f - Dot * U;
		if (FMath::Max(FMath::Abs(Off.X), FMath::Abs(Off.Y)) > Limit)
		{
			if (!bEdge)
			{
				return;
			}
			Off *= Limit / FMath::Max(FMath::Abs(Off.X), FMath::Abs(Off.Y));
		}
		const float D = Dot * U;
		const float CX = X + Size * 0.5f + Off.X, CY = Y + Size * 0.5f + Off.Y;
		if (!IconName.IsNone())
		{
			// Round badge with a pictogram, like the city map.
			Icon("Disc", CX - D * 0.9f, CY - D * 0.9f, D * 1.8f, FLinearColor(0.f, 0.f, 0.f, 0.85f));
			Icon("Disc", CX - D * 0.75f, CY - D * 0.75f, D * 1.5f, Color);
			Icon(IconName, CX - D * 0.45f, CY - D * 0.45f, D * 0.9f, FLinearColor(0.02f, 0.02f, 0.015f));
			return;
		}
		Box(FLinearColor(0, 0, 0, 0.8f), CX - D * 0.5f - 1.5f, CY - D * 0.5f - 1.5f, D + 3.f, D + 3.f);
		Box(Color, CX - D * 0.5f, CY - D * 0.5f, D, D);
	};
	for (TActorIterator<ALOExitLine> It(GetWorld()); It; ++It)
	{
		if (It->bOpen)
		{
			Blip(It->GetActorLocation(), ExitGreen, 11.f, PS->PlayerRole == ELOPlayerRole::Raider, "Flag");
		}
	}
	for (TActorIterator<ALOInteractableActor> It(GetWorld()); It; ++It)
	{
		FLOMapMark Mark;
		if (GetMapMark(*It, PS, Mark))
		{
			Blip(It->GetActorLocation(), Mark.Color, Mark.Dot, Mark.bEdge, Mark.Icon);
		}
	}
	for (TActorIterator<ALOCharacter> It(GetWorld()); It; ++It)
	{
		const ALOPlayerState* Other = It->GetPlayerState<ALOPlayerState>();
		if (Other && Other != PS && !It->IsDead() && PS->IsAlly(Other) && Other->PlayerRole == PS->PlayerRole)
		{
			Blip(It->GetActorLocation(), Cyan, 8.f, true);
		}
	}
	if (PC->GuideTarget.IsValid())
	{
		Blip(PC->GuideTarget->GetActorLocation(), Cyan, 11.f, true, "Target");
	}
	if (bWaypoint)
	{
		Blip(Waypoint, WaypointColor, 11.f, true, "Pin");
	}
	for (const TPair<FGuid, FLORaidAlert>& Pair : PC->Alerts)
	{
		Blip(Pair.Value.Location, Hot, 11.f, true, "Target");
	}
	for (const TPair<FGuid, TPair<double, FLOAlarm>>& Pair : PC->Alarms)
	{
		Blip(Pair.Value.Value.Location, AlarmRed, 11.f, Pair.Value.Value.bServerWide, "Drill");
	}
	// You: an arrow.
	const FVector2D Middle(X + Size * 0.5f, Y + Size * 0.5f);
	const float Yaw = FMath::DegreesToRadians(PC->GetControlRotation().Yaw);
	const FVector2D Ahead(FMath::Sin(Yaw), -FMath::Cos(Yaw)), Side(-Ahead.Y, Ahead.X);
	FCanvasTriangleItem Shadow(Middle + Ahead * 14.f * U, Middle - Ahead * 9.f * U + Side * 9.f * U, Middle - Ahead * 9.f * U - Side * 9.f * U, GWhiteTexture);
	Shadow.SetColor(FLinearColor(0, 0, 0, 0.9f));
	Canvas->DrawItem(Shadow);
	FCanvasTriangleItem Arrow(Middle + Ahead * 11.f * U, Middle - Ahead * 7.f * U + Side * 7.f * U, Middle - Ahead * 7.f * U - Side * 7.f * U, GWhiteTexture);
	Arrow.SetColor(Cyan);
	Canvas->DrawItem(Arrow);
	Put(TEXT("N"), HudInk, Middle.X, Y + 2.f * U, 15.f, 0.5f, 1);
	const FLOZoneRow& Zone = ULOGameSettings::FindZone(PS->ZoneId);
	// Zone name plate under the map, then a coloured safety tag.
	Plate(X - 4.f * U, Y + Size + 6.f * U, Size + 8.f * U, 58.f * U, 0.8f);
	Put((Zone.DisplayName.IsEmpty() ? FString(TEXT("Ashford Reach")) : Zone.DisplayName.ToString()).ToUpper(), HudInk, X + 4.f * U, Y + Size + 8.f * U, 26.f, 0.f, 2);
	const FLinearColor Tag = Zone.bAllowPvP ? Hot : FLinearColor(0.3f, 0.75f, 0.3f);
	Box(Tag, X + 4.f * U, Y + Size + 44.f * U, 6.f * U, 14.f * U);
	Put(Zone.bAllowPvP ? TEXT("CONTESTED - WEAPONS FREE") : TEXT("SAFE GROUND"), Tag, X + 16.f * U, Y + Size + 42.f * U, 14.f, 0.f, 1);
}

void ALOHUD::DrawCompass(const ALOPlayerController* PC, const ALOPlayerState* PS, const FVector& Here)
{
	const float Width = 640.f * U, Mid = Canvas->ClipX * 0.5f, Y = 24.f * U;
	const float Yaw = PC->GetControlRotation().Yaw;
	// Dark band that fades at both ends.
	for (int32 Step = 0; Step < 16; ++Step)
	{
		const float Share = 1.f - FMath::Abs(Step - 7.5f) / 8.f;
		Box(FLinearColor(0.f, 0.f, 0.f, 0.42f * FMath::Min(1.f, Share * 2.f)), Mid - Width * 0.5f + Step * Width / 16.f, Y - 4.f * U, Width / 16.f + 1.f, 36.f * U);
	}
	auto Place = [&](float Bearing, float& OutX)
	{
		const float Off = FRotator::NormalizeAxis(Bearing - Yaw);
		OutX = Mid + Off / 75.f * Width * 0.5f;
		return FMath::Abs(Off) < 75.f;
	};
	static const TCHAR* Names[] = { TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"), TEXT("S"), TEXT("SW"), TEXT("W"), TEXT("NW") };
	for (int32 Step = 0; Step < 24; ++Step)
	{
		float X = 0.f;
		if (!Place(Step * 15.f, X))
		{
			continue;
		}
		if (Step % 3 == 0)
		{
			Put(Names[Step / 3], Step == 0 ? Amber : Step % 6 == 0 ? HudInk : Dim, X, Y, Step % 6 == 0 ? 23.f : 17.f, 0.5f, 1);
		}
		else
		{
			Put(FString::FromInt(Step * 15), FLinearColor(1, 1, 1, 0.35f), X, Y + 6.f * U, 11.f, 0.5f);
		}
	}
	Slant(Amber, Mid - 6.f * U, Y + 33.f * U, 12.f * U, 5.f * U, 0.f);
	auto Mark = [&](const FVector& At, const FLinearColor& Color)
	{
		float X = 0.f;
		if (Place((At - Here).Rotation().Yaw, X))
		{
			Icon("Pin", X - 9.f * U, Y + 34.f * U, 18.f * U, Color);
			const FString Distance = FString::Printf(TEXT("%dM"), FMath::RoundToInt(FVector::Dist(At, Here) / 100.0));
			const float TextW = Put(Distance, FLinearColor::Transparent, -10000.f, 0.f, 13.f, 0.f, 1);
			Box(FLinearColor(0.f, 0.f, 0.f, 0.7f), X - TextW * 0.5f - 5.f * U, Y + 54.f * U, TextW + 10.f * U, 18.f * U);
			Put(Distance, Color, X, Y + 54.f * U, 13.f, 0.5f, 1);
		}
	};
	if (PC->GuideTarget.IsValid())
	{
		Mark(PC->GuideTarget->GetActorLocation(), Cyan);
	}
	if (bWaypoint)
	{
		Mark(Waypoint, WaypointColor);
	}
	// A Raider always sees where the open exits are.
	if (PS->PlayerRole == ELOPlayerRole::Raider)
	{
		for (TActorIterator<ALOExitLine> It(GetWorld()); It; ++It)
		{
			if (It->bOpen)
			{
				Mark(It->GetActorLocation(), ExitGreen);
			}
		}
	}
	for (const TPair<FGuid, FLORaidAlert>& Pair : PC->Alerts)
	{
		Mark(Pair.Value.Location, Hot);
	}
	for (const TPair<FGuid, TPair<double, FLOAlarm>>& Pair : PC->Alarms)
	{
		Mark(Pair.Value.Value.Location, AlarmRed);
	}
}

// ---------------------------------------------------------------- Corners

void ALOHUD::DrawStatus(const ALOPlayerState* PS)
{
	const float X = Canvas->ClipX - 26.f * U;
	const FLinearColor Color = GetRoleColor(PS->PlayerRole);
	float Y = 22.f * U;
	// Money chip.
	const FString Cash = TEXT("$") + FText::AsNumber(PS->Currency).ToString();
	const float CashW = Put(Cash, FLinearColor::Transparent, -10000.f, 0.f, 34.f, 0.f, 2);
	Plate(X - CashW - 58.f * U, Y - 2.f * U, CashW + 66.f * U, 48.f * U, 0.75f);
	Icon("Cash", X - CashW - 50.f * U, Y + 8.f * U, 30.f * U, Money);
	Put(Cash, Money, X, Y + 1.f * U, 34.f, 1.f, 2);
	Y += 54.f * U;
	// Role tag: slanted colour block with icon.
	const FString RoleName = PS->PlayerRole == ELOPlayerRole::Bluefor ? TEXT("BLUEFOR ") + ULOGameSettings::GetRank(PS->RankIndex).DisplayName.ToString().ToUpper() : PS->PlayerRole == ELOPlayerRole::Raider ? TEXT("RAIDER") : TEXT("SETTLER");
	const FString RoleText = RoleName + (PS->bMaskOn ? TEXT("  //  MASKED") : PS->IsProtectedSettler() ? TEXT("  //  PROTECTED") : TEXT(""));
	const float RoleW = Put(RoleText, FLinearColor::Transparent, -10000.f, 0.f, 20.f, 0.f, 1);
	Slant(Color * FLinearColor(1.f, 1.f, 1.f, 0.9f), X - RoleW - 48.f * U, Y, RoleW + 54.f * U, 30.f * U, 8.f * U);
	Icon(GetRoleIcon(PS), X - RoleW - 36.f * U, Y + 4.f * U, 22.f * U, FLinearColor(0.02f, 0.02f, 0.015f));
	Put(RoleText, FLinearColor(0.02f, 0.02f, 0.015f), X - 2.f * U, Y + 2.f * U, 20.f, 1.f, 1);
	Y += 40.f * U;
	// Status chips: a dark plate, an icon in the status colour, the words. Newest worries at the top.
	auto Say = [&](FName IconName, const FString& Text, const FLinearColor& TextColor)
	{
		const float W = Put(Text, FLinearColor::Transparent, -10000.f, 0.f, 17.f, 0.f, 1);
		Plate(X - W - 40.f * U, Y - 2.f * U, W + 46.f * U, 26.f * U, 0.6f);
		Icon(IconName, X - W - 33.f * U, Y + 1.f * U, 20.f * U, TextColor);
		Put(Text, TextColor, X, Y, 17.f, 1.f, 1);
		Y += 30.f * U;
	};
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	const double Now = GameState ? GameState->GetServerWorldTimeSeconds() : 0.0;
	const bool bBlink = FMath::Fmod(GetWorld()->GetRealTimeSeconds(), 1.0) < 0.6;
	// A vault drill anywhere in this copy of the city: everyone hears the bell.
	for (TActorIterator<ALOVaultDoor> It(GetWorld()); It; ++It)
	{
		if (It->UsesPlacedDrill() && It->IsDrilling())
		{
			const int32 Left = FMath::CeilToInt(It->DrillSecondsLeft());
			Say("Drill", FString::Printf(TEXT("VAULT ALARM  %d:%02d"), Left / 60, Left % 60), bBlink ? Hot : Hot * 0.6f);
			break;
		}
	}
	if (const ALOCharacter* Rider = Cast<ALOCharacter>(GetOwningPawn()); Rider && Rider->Vehicle && Rider->Vehicle->IsFlat())
	{
		Say("Spikes", TEXT("TYRES SHREDDED"), bBlink ? Hot : Hot * 0.6f);
	}
	for (TActorIterator<ALOCashPile> It(GetWorld()); It; ++It)
	{
		if (It->SellerName == PS->GetPlayerName())
		{
			Say("Cash", FString::Printf(TEXT("CASH ON THE GROUND  $%s"), *FText::AsNumber(It->Amount).ToString()), bBlink ? FLinearColor(1.f, 0.85f, 0.3f) : FLinearColor(1.f, 0.85f, 0.3f) * 0.6f);
			break;
		}
	}
	if (const ALOCharacter* Me = Cast<ALOCharacter>(GetOwningPawn()); Me && Me->bSurrendered)
	{
		Say("Surrender", TEXT("HANDS UP"), FLinearColor(1.f, 0.85f, 0.3f));
	}
	if (PS->CellSeconds > 0)
	{
		Say("Handcuffs", FString::Printf(TEXT("HOLDING CELL  %d:%02d"), PS->CellSeconds / 60, PS->CellSeconds % 60), FLinearColor(1.f, 0.6f, 0.1f));
	}
	if (const int32 Contested = PS->Inventory.CountContested())
	{
		int64 Worth = 0;
		for (const FLOItemInstance& Item : PS->Inventory.Items)
		{
			Worth += Item.bContested ? ULOGameSettings::GetItemValue(Item) : 0;
		}
		Say("Bag", FString::Printf(TEXT("HOT GOODS  %d  ($%s)"), Contested, *FText::AsNumber(Worth).ToString()), FLinearColor(1.f, 0.6f, 0.1f));
	}
	if (PS->PlayerRole == ELOPlayerRole::Bluefor && PS->ShiftEndTime > 0.0 && GameState)
	{
		const int32 Left = FMath::Max(0, FMath::CeilToInt32(PS->ShiftEndTime - Now));
		Say("Badge", FString::Printf(TEXT("SHIFT  %d:%02d"), Left / 60, Left % 60), Left <= ULOGameSettings::Get().ShiftWarningSeconds ? FLinearColor(1.f, 0.35f, 0.2f) : Color);
	}
	if (PS->HasSalary())
	{
		Say("Cash", FString::Printf(TEXT("SALARY WAITING  $%s + %d ITEMS"), *FText::AsNumber(PS->PendingSalary).ToString(), PS->PendingSalaryItems), Money);
	}
	if (PS->bIncidentActive)
	{
		Say("Radio", TEXT("ACTIVE INCIDENT"), Hot);
	}
	if (PS->Offences > 0)
	{
		Say("Vehicle", FString::Printf(TEXT("RECKLESS DRIVING  %d / %d"), PS->Offences, ULOGameSettings::Get().OffenceLimit), FLinearColor(1.f, 0.6f, 0.1f));
	}	if (PS->Heat >= 0.5f)
	{
		// Wanted level: a row of skulls.
		const int32 Max = FMath::Max(1, FMath::RoundToInt(ULOGameSettings::Get().MaxHeat));
		const int32 Lit = FMath::FloorToInt(PS->Heat + 0.01f);
		for (int32 Index = 0; Index < Max; ++Index)
		{
			Icon("Skull", X - (Max - Index) * 30.f * U + 4.f * U, Y, 26.f * U, Index < Lit ? Hot : FLinearColor(0.f, 0.f, 0.f, 0.5f));
		}
		Put(PS->Heat >= ULOGameSettings::Get().TrackHeat ? TEXT("TRACKED") : TEXT("WANTED"), Hot, X - Max * 30.f * U - 8.f * U, Y + 2.f * U, 18.f, 1.f, 1);
	}
}

void ALOHUD::DrawObjective(const ALOPlayerController* PC, const ALOCharacter* Character)
{
	const AActor* Guide = PC->GuideTarget.Get();
	if (!Guide)
	{
		return;
	}
	// Objective card under the status block, on the right.
	const float W = 300.f * U, X = Canvas->ClipX - 26.f * U - W, Y = 250.f * U;
	Plate(X, Y, W, 64.f * U, 0.75f);
	Box(Cyan, X, Y, 4.f * U, 64.f * U);
	Put(TEXT("OBJECTIVE"), Cyan, X + 14.f * U, Y + 4.f * U, 13.f, 0.f, 1);
	Put(PC->GuideLabel.ToString().ToUpper(), HudInk, X + 14.f * U, Y + 22.f * U, 19.f, 0.f, 1);
	Put(FString::Printf(TEXT("%dM"), FMath::RoundToInt(FVector::Dist(Guide->GetActorLocation(), Character->GetActorLocation()) / 100.0)), Cyan, X + W - 10.f * U, Y + 4.f * U, 16.f, 1.f, 1);
}

void ALOHUD::DrawCrew(const ALOPlayerState* PS, const ALOCharacter* Character)
{
	const float X = 26.f * U, W = 320.f * U, H = Canvas->ClipY;
	const FLOItemInstance* Vest = PS->PlayerRole == ELOPlayerRole::Bluefor ? nullptr : PS->Inventory.Worn(ELOGearSlot::Armor);
	const FLOItemRow* VestRow = Vest ? ULOGameSettings::FindItem(Vest->ItemId) : nullptr;
	const FLinearColor RoleColor = GetRoleColor(PS->PlayerRole);
	// Player card: role badge, name, segmented health, armour.
	float Y = H - 96.f * U;
	Plate(X, Y, W, 72.f * U, 0.78f);
	Box(RoleColor, X, Y, W, 3.f * U);
	Icon("Disc", X + 8.f * U, Y + 12.f * U, 48.f * U, RoleColor);
	Icon(GetRoleIcon(PS), X + 18.f * U, Y + 22.f * U, 28.f * U, FLinearColor(0.02f, 0.02f, 0.015f));
	const float BX = X + 66.f * U, BW = W - 76.f * U;
	Put(PS->GetPlayerName().ToUpper(), HudInk, BX, Y + 6.f * U, 18.f, 0.f, 1);
	Put(FString::FromInt(FMath::CeilToInt(Character->Health)), HudInk, X + W - 10.f * U, Y + 6.f * U, 18.f, 1.f, 2);
	const float Share = FMath::Clamp(Character->Health / Character->GetMaxHealth(), 0.f, 1.f);
	const int32 Segments = 10;
	const float SegW = (BW - (Segments - 1) * 2.f * U) / Segments;
	for (int32 Index = 0; Index < Segments; ++Index)
	{
		const float Fill = FMath::Clamp(Share * Segments - Index, 0.f, 1.f);
		const float SX = BX + Index * (SegW + 2.f * U);
		Box(FLinearColor(0.f, 0.f, 0.f, 0.6f), SX, Y + 34.f * U, SegW, 14.f * U);
		Box(Share < 0.3f ? Hot : FLinearColor(0.45f, 0.8f, 0.25f), SX, Y + 34.f * U, SegW * Fill, 14.f * U);
	}
	// Plates and vest share one bar under the health.
	const float Plate01 = FMath::Clamp(Character->Armor / 100.f, 0.f, 1.f);
	const float Wear = VestRow && VestRow->Protection > 0 ? float(Vest->Charge) / VestRow->Protection : 0.f;
	Box(FLinearColor(0.f, 0.f, 0.f, 0.6f), BX, Y + 52.f * U, BW, 7.f * U);
	Box(FLinearColor(0.3f, 0.55f, 0.95f), BX, Y + 52.f * U, BW * Wear, 7.f * U);
	Box(FLinearColor(0.85f, 0.9f, 1.f), BX, Y + 52.f * U, BW * Plate01, 3.f * U);

	// Air: ten bubbles over the hotbar, shown only while holding your breath or getting it back; red when nearly out.
	if (Character->Breath < ALOCharacter::MaxBreath - 0.05f)
	{
		const float Air = FMath::Clamp(Character->Breath / ALOCharacter::MaxBreath, 0.f, 1.f);
		const bool bLow = Air < 0.25f;
		const bool bBlink = bLow && FMath::Fmod(GetWorld()->GetRealTimeSeconds(), 0.5) < 0.25;
		const FLinearColor Fill = bLow ? (bBlink ? Hot : Hot * 0.6f) : FLinearColor(0.45f, 0.85f, 1.f);
		const float Mid = Canvas->ClipX * 0.5f, AY = H - 150.f * U, Dot = 16.f * U, Gap = 6.f * U;
		const int32 Bubbles = 10;
		const float Row = Bubbles * Dot + (Bubbles - 1) * Gap;
		Plate(Mid - Row * 0.5f - 12.f * U, AY - 24.f * U, Row + 24.f * U, Dot + 34.f * U, 0.6f);
		Put(Character->IsUnderWater() ? TEXT("AIR") : TEXT("BREATHING"), bLow ? Hot : HudInk, Mid, AY - 22.f * U, 13.f, 0.5f, 1);
		for (int32 Index = 0; Index < Bubbles; ++Index)
		{
			const float Left = FMath::Clamp(Air * Bubbles - Index, 0.f, 1.f);
			const float BubbleX = Mid - Row * 0.5f + Index * (Dot + Gap);
			Box(FLinearColor(0.f, 0.f, 0.f, 0.55f), BubbleX, AY, Dot, Dot);
			Box(Fill, BubbleX + Dot * 0.5f * (1.f - Left), AY + Dot * 0.5f * (1.f - Left), Dot * Left, Dot * Left);
		}
	}

	Y -= 10.f * U;
	for (TActorIterator<ALOCharacter> It(GetWorld()); It; ++It)
	{
		const ALOPlayerState* Other = It->GetPlayerState<ALOPlayerState>();
		if (*It == Character || !Other || It->IsDead() || !PS->IsAlly(Other) || Other->PlayerRole != PS->PlayerRole)
		{
			continue;
		}
		const bool bParty = PS->PartyId.IsValid() && PS->PartyId == Other->PartyId;
		const FLinearColor Color = bParty ? Cyan : FLinearColor(1.f, 0.8f, 0.4f);
		const float OtherShare = FMath::Clamp(It->Health / FMath::Max(1.f, It->GetMaxHealth()), 0.f, 1.f);
		const FVector Screen = Project(It->GetActorLocation() + FVector(0, 0, 125.f));
		if (Screen.Z > 0.f)
		{
			Put(Other->GetPlayerName(), Color, Screen.X, Screen.Y, 16.f, 0.5f, 1);
			Box(FLinearColor(0.f, 0.f, 0.f, 0.6f), Screen.X - 28.f * U, Screen.Y + 22.f * U, 56.f * U, 4.f * U);
			Box(FLinearColor(0.45f, 0.8f, 0.25f), Screen.X - 28.f * U, Screen.Y + 22.f * U, 56.f * U * OtherShare, 4.f * U);
		}
		if (bParty)
		{
			// Party list rows above the card.
			Y -= 38.f * U;
			Plate(X, Y, W * 0.8f, 32.f * U, 0.7f);
			Box(Cyan, X, Y, 3.f * U, 32.f * U);
			Icon("Person", X + 9.f * U, Y + 6.f * U, 20.f * U, Cyan);
			Put(Other->GetPlayerName().ToUpper(), Color, X + 36.f * U, Y + 2.f * U, 15.f, 0.f, 1);
			Box(FLinearColor(0.f, 0.f, 0.f, 0.6f), X + 36.f * U, Y + 23.f * U, W * 0.8f - 46.f * U, 4.f * U);
			Box(FLinearColor(0.45f, 0.8f, 0.25f), X + 36.f * U, Y + 23.f * U, (W * 0.8f - 46.f * U) * OtherShare, 4.f * U);
		}
	}
}

void ALOHUD::DrawWeapons(const ALOPlayerState* PS, const ALOCharacter* Character)
{
	const float Right = Canvas->ClipX - 26.f * U, Bottom = Canvas->ClipY - 26.f * U;
	const bool bCop = PS->PlayerRole == ELOPlayerRole::Bluefor;
	const float CardH = 70.f * U;
	float X = Right;
	// Hotbar: square-ish cards with a key cap, an icon and a rarity strip, laid right to left.
	auto Card = [&](const FString& Key, const FString& Name, FName IconName, int32 Tier, bool bInHand, float CardW)
	{
		X -= CardW;
		Plate(X, Bottom - CardH, CardW, CardH, bInHand ? 0.85f : 0.68f);
		Box(LOStyle::Rarity(Tier), X, Bottom - 5.f * U, CardW, 5.f * U);
		if (bInHand)
		{
			Box(Amber, X, Bottom - CardH, CardW, 3.f * U);
		}
		Icon(IconName, X + CardW * 0.5f - 18.f * U, Bottom - CardH + 10.f * U, 36.f * U, bInHand ? HudInk : FLinearColor(1.f, 1.f, 1.f, 0.6f));
		KeyCap(Key, X + 5.f * U, Bottom - CardH + 5.f * U, 12.f);
		Put(Name, bInHand ? HudInk : Dim, X + CardW * 0.5f, Bottom - 26.f * U, 12.f, 0.5f, 1);
		X -= 6.f * U;
	};
	auto Count = [PS](const TCHAR* Id) { return PS->Inventory.Count(Id); };
	Card(TEXT("6"), FString::Printf(TEXT("PLATES x%d"), Count(TEXT("PlateSet"))), "Vest", 0, false, 88.f * U);
	Card(TEXT("H"), FString::Printf(TEXT("MED KIT x%d"), Count(TEXT("MedKit"))), "Medkit", 0, false, 88.f * U);
	const FLOItemInstance* Held = PS->GetHeldItem();
	if (bCop)
	{
		Card(TEXT("1"), (ULOGameSettings::GetRank(PS->RankIndex).DisplayName.ToString() + (PS->RankIndex >= 1 ? TEXT(" rifle") : TEXT(" pistol"))).ToUpper(), PS->RankIndex >= 1 ? FName("Rifle") : FName("Pistol"), FMath::Min(4, PS->RankIndex + 1), true, 150.f * U);
	}
	else
	{
		for (const ELOGearSlot Slot : { ELOGearSlot::Sidearm, ELOGearSlot::Primary })
		{
			const FLOItemInstance* Item = PS->Inventory.Worn(Slot);
			const FLOItemRow* Row = Item ? ULOGameSettings::FindItem(Item->ItemId) : nullptr;
			const bool bSide = Slot == ELOGearSlot::Sidearm;
			const bool bInHand = Item ? Item == Held : bSide && !Held;
			Card(bSide ? TEXT("2") : TEXT("1"), (Row ? Row->DisplayName.ToString() : bSide ? FString(TEXT("Street pistol")) : FString(TEXT("Empty"))).ToUpper(),
				Item ? LOStyle::ItemIcon(Item->ItemId) : bSide ? FName("Pistol") : FName("Rifle"), Row ? Row->Tier : 0, bInHand && PS->PlayerRole == ELOPlayerRole::Raider, 150.f * U);
		}
	}
	if (PS->PlayerRole != ELOPlayerRole::Settler)
	{
		const FLOWeaponStats Weapon = PS->GetWeapon();
		const float Y = Bottom - CardH - 70.f * U;
		if (Character->ReloadUntil > 0.0)
		{
			Put(TEXT("RELOADING"), Amber, Right, Y + 14.f * U, 30.f, 1.f, 2);
		}
		else
		{
			const FString Spare = Weapon.AmmoId.IsNone() ? FString(TEXT("--")) : FString::FromInt(Count(*Weapon.AmmoId.ToString()));
			const float SpareW = Put(TEXT("/ ") + Spare, Dim, Right, Y + 22.f * U, 24.f, 1.f, 1);
			Put(FString::FromInt(Character->Loaded), Character->Loaded * 4 <= Weapon.Magazine ? Hot : HudInk, Right - SpareW - 8.f * U, Y, 52.f, 1.f, 2);
			Icon("Ammo", Right - SpareW - 110.f * U, Y + 14.f * U, 34.f * U, FLinearColor(1.f, 1.f, 1.f, 0.5f));
		}
	}
}

// ---------------------------------------------------------------- Centre

void ALOHUD::DrawCrosshair(const ALOPlayerController* PC, const ALOPlayerState* PS, const ALOCharacter* Character)
{
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	const FVector2D C(W * 0.5f, H * 0.5f);
	const FLOWeaponStats Weapon = PS->GetWeapon();
	const double Now = GetWorld()->GetTimeSeconds();
	// The gap is the real shot cone at the current field of view, so every round lands inside the ticks.
	const float Fov = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetFOVAngle() : 90.f;
	// Same scale ServerFire uses: moving, crouched, aiming and sights all change the cone.
	const float Cone = Weapon.Spread * Character->GetSpreadScale();
	const bool bSights = Character->IsUsingSights();
	const float ConePixels = FMath::Tan(FMath::DegreesToRadians(Cone)) / FMath::Tan(FMath::DegreesToRadians(Fov * 0.5f)) * W * 0.5f;
	const float Kick = FMath::Clamp(1.f - float(Now - Character->GetLastShotTime()) / 0.2f, 0.f, 1.f);
	const float Want = FMath::Max(5.f * U, ConePixels) + Kick * 6.f * U;
	CrossGap = CrossGap <= 0.f ? Want : FMath::FInterpTo(CrossGap, Want, GetWorld()->GetDeltaSeconds(), 18.f);
	const float Gap = CrossGap;
	const float Thin = FMath::Max(1.5f, 2.f * U), Rim = Thin + 2.f;
	// Greyed while the gun can't fire (sprinting, in the air); warm while aiming.
	const bool bReady = Character->CanShootNow();
	const FLinearColor Tick = !bReady ? FLinearColor(0.7f, 0.7f, 0.7f, 0.4f) : Character->IsAiming() ? FLinearColor(1.f, 0.93f, 0.78f, 0.95f) : FLinearColor(1.f, 1.f, 1.f, 0.92f);
	const FLinearColor Shade(0.f, 0.f, 0.f, bReady ? 0.5f : 0.25f);
	auto Stroke = [this](const FVector2D& A, const FVector2D& B, float Thick, const FLinearColor& Color) { Canvas->K2_DrawLine(A, B, Thick, Color); };
	auto Ring = [&](float Radius, float From, float To, float Thick, const FLinearColor& Color)
	{
		const int32 Steps = FMath::Max(6, FMath::RoundToInt32((To - From) / (2.f * PI) * 48.f));
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			const float A = From + (To - From) * Step / Steps, B = From + (To - From) * (Step + 1) / Steps;
			Stroke(C + FVector2D(FMath::Sin(A), -FMath::Cos(A)) * Radius, C + FVector2D(FMath::Sin(B), -FMath::Cos(B)) * Radius, Thick, Color);
		}
	};
	if (bSights)
	{
		// Down the sights the gun's own sight does the work: just the centre dot.
	}
	else if (Weapon.Pellets > 1)
	{
		// Scatter guns: a ring the pellets land in.
		Ring(Gap, 0.f, 2.f * PI, Rim, Shade);
		Ring(Gap, 0.f, 2.f * PI, Thin * 0.75f, Tick);
	}
	else
	{
		const float Long = 8.f * U;
		const FVector2D Dirs[] = { FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) };
		for (const FVector2D& Dir : Dirs)
		{
			Stroke(C + Dir * (Gap - 1.f), C + Dir * (Gap + Long + 1.f), Rim, Shade);
		}
		for (const FVector2D& Dir : Dirs)
		{
			Stroke(C + Dir * Gap, C + Dir * (Gap + Long), Thin, Tick);
		}
	}
	// The dot is the only mark down the sights, so it is larger there (readable at 720p over bright sand).
	const float Dot = FMath::Max(bSights ? 3.f : 1.f, (bSights ? 2.5f : 1.f) * U);
	Box(Shade, C.X - Dot - 1.f * U, C.Y - Dot - 1.f * U, 2.f * (Dot + 1.f * U), 2.f * (Dot + 1.f * U));
	Box(Tick, C.X - Dot, C.Y - Dot, 2.f * Dot, 2.f * Dot);

	// Reload: a ring filling clockwise.
	if (Character->ReloadUntil > 0.0 && GetWorld()->GetGameState())
	{
		const float Left = float(Character->ReloadUntil - GetWorld()->GetGameState()->GetServerWorldTimeSeconds());
		const float Done = FMath::Clamp(1.f - Left / FMath::Max(0.2f, Weapon.ReloadSeconds), 0.f, 1.f);
		const float Radius = Gap + 16.f * U;
		Ring(Radius, 0.f, 2.f * PI, 4.f * U, FLinearColor(0.f, 0.f, 0.f, 0.35f));
		Ring(Radius, 0.f, 2.f * PI * Done, 3.f * U, Amber);
		Put(TEXT("RELOADING"), Amber, C.X, C.Y + Radius + 6.f * U, 12.f, 0.5f, 1);
	}

	// Hit marker: four short slashes; orange for the head, red and larger for a kill.
	const float Age = float(GetWorld()->GetRealTimeSeconds() - PC->HitMarkerTime);
	if (Age >= 0.f && Age < 0.4f)
	{
		const bool bKill = (PC->HitMarkerFlags & 4) != 0, bHead = (PC->HitMarkerFlags & 2) != 0;
		const FLinearColor Mark = (bKill ? FLinearColor(1.f, 0.12f, 0.08f) : bHead ? FLinearColor(1.f, 0.6f, 0.1f) : FLinearColor::White).CopyWithNewOpacity(1.f - Age / 0.4f);
		const float Inner = Gap + 3.f * U, Outer = Inner + (bKill ? 13.f : 9.f) * U;
		for (const FVector2D& Dir : { FVector2D(1, 1), FVector2D(-1, 1), FVector2D(1, -1), FVector2D(-1, -1) })
		{
			const FVector2D D = Dir.GetSafeNormal();
			Stroke(C + D * Inner, C + D * Outer, (bKill ? 3.f : 2.f) * U + 2.f, Shade * Mark.A);
			Stroke(C + D * Inner, C + D * Outer, (bKill ? 3.f : 2.f) * U, Mark);
		}
	}
}

void ALOHUD::DrawPrompts(const ALOPlayerController* PC, const ALOPlayerState* PS, const ALOCharacter* Character)
{
	const float W = Canvas->ClipX, H = Canvas->ClipY, Mid = W * 0.5f;
	auto Bar = [&](float Y, float Share, const FLinearColor& Color, const FString& Text)
	{
		const float BarW = 320.f * U;
		Plate(Mid - BarW * 0.5f - 4.f * U, Y - 4.f * U, BarW + 8.f * U, 17.f * U, 0.8f);
		Box(Color, Mid - BarW * 0.5f, Y, BarW * FMath::Clamp(Share, 0.f, 1.f), 9.f * U);
		Put(Text.ToUpper(), HudInk, Mid, Y + 16.f * U, 16.f, 0.5f, 1);
	};
	if (PS->SocialInvites.Num() > 0)
	{
		Put(TEXT("INVITE WAITING   [P] PARTY"), Cyan, Mid, 92.f * U, 18.f, 0.5f, 1);
	}
	if (PS->CellSeconds > 0)
	{
		Box(FLinearColor(0.f, 0.f, 0.f, 0.4f), 0.f, H * 0.2f - 10.f * U, W, 110.f * U);
		Put(TEXT("HOLDING CELL"), Amber, Mid, H * 0.2f, 48.f, 0.5f, 2);
		Put(FString::Printf(TEXT("RELEASED IN %d:%02d"), PS->CellSeconds / 60, PS->CellSeconds % 60), HudInk, Mid, H * 0.2f + 62.f * U, 22.f, 0.5f, 1);
	}
	if (PS->MaskReadyTime > 0.0 && GetWorld()->GetGameState())
	{
		const float Left = float(PS->MaskReadyTime - GetWorld()->GetGameState()->GetServerWorldTimeSeconds());
		Bar(H * 0.72f, 1.f - Left / FMath::Max(0.1f, ULOGameSettings::Get().MaskSeconds), Hot, TEXT("Masking up   [M] cancel"));
	}
	if (Character->Vehicle)
	{
		// Speedo: big slanted number over a dark wedge.
		Slant(FLinearColor(0.f, 0.f, 0.f, 0.5f), Mid - 120.f * U, H - 168.f * U, 240.f * U, 104.f * U, 14.f * U);
		Put(FString::FromInt(FMath::RoundToInt(FMath::Abs(Character->Vehicle->GetSpeed()) * 0.036f)), HudInk, Mid, H - 166.f * U, 62.f, 0.5f, 2);
		Put(FString::Printf(TEXT("KM/H   //   HULL %d"), FMath::CeilToInt(Character->Vehicle->Health)), Amber, Mid, H - 94.f * U, 15.f, 0.5f, 1);
		float KX = Mid - 110.f * U;
		KX += KeyCap(TEXT("E"), KX, H - 58.f * U, 13.f) + 6.f * U;
		KX += Put(TEXT("GET OUT"), Dim, KX, H - 58.f * U, 14.f, 0.f, 1) + 18.f * U;
		KX += KeyCap(TEXT("T"), KX, H - 58.f * U, 13.f) + 6.f * U;
		Put(TEXT("TRUNK"), Dim, KX, H - 58.f * U, 14.f, 0.f, 1);
	}
	if (Character->IsDown())
	{
		Put(TEXT("KNOCKED DOWN"), Hot, Mid, H * 0.56f, 36.f, 0.5f, 2);
	}
	if (Character->bSurrendered)
	{
		Icon("Surrender", Mid - 18.f * U, H * 0.56f - 44.f * U, 36.f * U, HudInk);
		Put(TEXT("HANDS UP   [G] TO LOWER THEM"), FLinearColor(1.f, 0.8f, 0.3f), Mid, H * 0.56f, 20.f, 0.5f, 1);
	}
	if (PS->PlayerRole != ELOPlayerRole::Settler && !Character->IsDown() && !Character->bSurrendered && !(Character->Vehicle && Character->VehicleSeat == 0))
	{
		DrawCrosshair(PC, PS, Character);
	}
	else if (!Character->IsDown())
	{
		// Small dot with a dark rim, readable on bright ground.
		Box(FLinearColor(0.f, 0.f, 0.f, 0.45f), Mid - 3.f * U, H * 0.5f - 3.f * U, 6.f * U, 6.f * U);
		Box(FLinearColor(1, 1, 1, 0.85f), Mid - 2.f * U, H * 0.5f - 2.f * U, 4.f * U, 4.f * U);
	}
	const ULOInteractionComponent* Interaction = Character->Interaction;
	const ULOUserSettings& Settings = ULOUserSettings::Get();
	const FString Key = Settings.InteractKey.GetDisplayName().ToString();
	if (Interaction->GetState().Target)
	{
		Bar(H * 0.66f, Interaction->GetProgress(), Amber, Settings.InteractMode == ELOInteractMode::Hold ? FString(TEXT("Release to cancel")) : FString::Printf(TEXT("[%s] Cancel"), *Key));
	}
	else if (const ILOInteractable* Target = Cast<ILOInteractable>(PC->Candidate.Get()))
	{
		// Interaction: key cap + slanted dark label to the right of the crosshair, like a context menu row.
		FText Reason;
		const bool bCan = Target->CanInteract(Character, Reason);
		const FString Text = (Settings.InteractMode == ELOInteractMode::Hold ? TEXT("HOLD  ") : TEXT("")) + Target->GetInteractPrompt(Character).ToString().ToUpper();
		// Header with the object's name (its sign), then the option row with a key cap and an outlined row.
		FString Title;
		if (const ALOInteractableActor* Thing = Cast<ALOInteractableActor>(PC->Candidate.Get()))
		{
			Title = Thing->GetInteractTitle().ToString().ToUpper();
			Title.ReplaceInline(TEXT("\n"), TEXT("  "));
		}
		const float PX = Mid + 40.f * U;
		float PY = H * 0.5f - 6.f * U;
		const float TextW = Put(Text, FLinearColor::Transparent, -10000.f, 0.f, 17.f, 0.f, 1);
		const float TitleW = Put(Title, FLinearColor::Transparent, -10000.f, 0.f, 21.f, 0.f, 1);
		const float RowW = FMath::Max(TextW + 30.f * U, TitleW + 24.f * U);
		if (!Title.IsEmpty())
		{
			Plate(PX + 26.f * U, PY, RowW, 32.f * U, 0.85f);
			Box(Amber, PX + 26.f * U, PY, 4.f * U, 32.f * U);
			Put(Title, HudInk, PX + 38.f * U, PY + 3.f * U, 21.f, 0.f, 1);
			PY += 36.f * U;
		}
		KeyCap(Key, PX, PY + 5.f * U, 13.f);
		Box(FLinearColor(0.01f, 0.012f, 0.008f, 0.85f), PX + 26.f * U, PY, RowW, 30.f * U);
		const FLinearColor Edge = bCan ? FLinearColor(0.75f, 0.85f, 0.2f) : Dim;
		Box(Edge, PX + 26.f * U, PY, RowW, 2.f * U);
		Box(Edge, PX + 26.f * U, PY + 28.f * U, RowW, 2.f * U);
		Box(Edge, PX + 26.f * U, PY, 2.f * U, 30.f * U);
		Box(Edge, PX + 24.f * U + RowW, PY, 2.f * U, 30.f * U);
		Put(Text, bCan ? HudInk : Dim, PX + 26.f * U + RowW * 0.5f, PY + 4.f * U, 17.f, 0.5f, 1);
		const float PYReason = PY + 6.f * U;
		if (!bCan)
		{
			Put(Reason.ToString(), FLinearColor(1.f, 0.55f, 0.35f), PX + 26.f * U, PYReason + 30.f * U, 15.f);
		}
	}
	if (const AActor* Guide = PC->GuideTarget.Get())
	{
		const FVector Screen = Project(Guide->GetActorLocation() + FVector(0, 0, 170.f));
		if (Screen.Z > 0.f)
		{
			Icon("Target", Screen.X - 13.f * U, Screen.Y - 30.f * U, 26.f * U, Cyan);
			Put(FString::Printf(TEXT("%s  %dM"), *PC->GuideLabel.ToString().ToUpper(), FMath::RoundToInt(FVector::Dist(Guide->GetActorLocation(), Character->GetActorLocation()) / 100.0)), Cyan, Screen.X, Screen.Y, 16.f, 0.5f, 1);
		}
	}
	if (PS->PlayerRole == ELOPlayerRole::Bluefor)
	{
		for (const TPair<FGuid, FLORaidAlert>& Pair : PC->Alerts)
		{
			const FVector Screen = Project(FVector(Pair.Value.Location) + FVector(0, 0, 200.f));
			if (Screen.Z > 0.f)
			{
				Icon("Target", Screen.X - 13.f * U, Screen.Y - 30.f * U, 26.f * U, Hot);
				Put(FString::Printf(TEXT("%s  %dM"), *Pair.Value.ObjectiveName.ToString().ToUpper(), FMath::RoundToInt(FVector::Dist(Pair.Value.Location, Character->GetActorLocation()) / 100.0)), Hot, Screen.X, Screen.Y, 16.f, 0.5f, 1);
			}
		}
	}
	// Key hints along the bottom middle.
	struct FHint { const TCHAR* Key; const TCHAR* Label; };
	const FHint Hints[] = { { TEXT("TAB"), TEXT("GEAR") }, { TEXT("U"), TEXT("LOGISTICS") }, { TEXT("P"), TEXT("PARTY") }, { TEXT("K"), TEXT("CODEX") }, { TEXT("N"), TEXT("MAP") }, { TEXT("O"), TEXT("SETTINGS") } };
	float HintW = 0.f;
	for (const FHint& Hint : Hints)
	{
		HintW += FMath::Max(12.f * 1.25f * U, Put(Hint.Key, FLinearColor::Transparent, -10000.f, 0.f, 12.f, 0.f, 1) + 10.f * U) + 6.f * U + Put(Hint.Label, FLinearColor::Transparent, -10000.f, 0.f, 13.f, 0.f, 1) + 18.f * U;
	}
	float HX = Mid - HintW * 0.5f;
	for (const FHint& Hint : Hints)
	{
		HX += KeyCap(Hint.Key, HX, H - 36.f * U, 12.f) + 6.f * U;
		HX += Put(Hint.Label, FLinearColor(1, 1, 1, 0.55f), HX, H - 36.f * U, 13.f, 0.f, 1) + 18.f * U;
	}
}
