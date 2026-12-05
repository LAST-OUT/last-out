// LAST OUT - one place for the look: colours, fonts, pictures and the small pieces every menu is made of.
// Pictures are PNGs in Content/Slate/LastOut, drawn by Tools/MakeUiArt.ps1. Swap a file to change the art.
#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"

class SWidget;
class UTexture2D;

namespace LOStyle
{
	// Military palette: charcoal, olive drab, sand, range yellow.
	extern const FLinearColor Accent;      // lime, the one loud colour
	extern const FLinearColor AccentText;  // text on an accent fill
	extern const FLinearColor Olive;
	extern const FLinearColor OliveDark;
	extern const FLinearColor Panel;       // page background
	extern const FLinearColor PanelLight;  // cards and rows
	extern const FLinearColor Field;       // empty grid cells, inputs
	extern const FLinearColor Sand;
	extern const FLinearColor Text;
	extern const FLinearColor Dim;
	extern const FLinearColor Money;
	extern const FLinearColor Danger;
	extern const FLinearColor Bluefor;
	extern const FLinearColor Infamy;

	/** Heavy slanted capitals, for titles. */
	FSlateFontInfo Title(int32 Size);
	/** Narrow slanted capitals, for headings, tabs and buttons. */
	FSlateFontInfo Heading(int32 Size);
	/** Plain readable text. */
	FSlateFontInfo Body(int32 Size);

	/** A picture from Content/Slate/LastOut (no extension). Tiled pictures repeat. */
	const FSlateBrush* Brush(FName Name);
	/** An icon from Content/Slate/LastOut/Icons. */
	const FSlateBrush* Icon(FName Name);
	/** The same pictures as textures, for the canvas HUD. */
	UTexture2D* Texture(const FString& RelativePath);
	/** Which icon an item shows. */
	FName ItemIcon(FName ItemId);
	/** The rendered picture of an item (Content/Slate/LastOut/Items/<ItemId>.png, made by the shot tour's -LOItemShots), or null. */
	const FSlateBrush* ItemPicture(FName ItemId);

	/** Flat textured button, tinted by ButtonColorAndOpacity. */
	const FButtonStyle& ButtonStyle();

	// Pieces.
	TSharedRef<SWidget> Label(const FText& Value, int32 Size = 14, FLinearColor Color = FLinearColor::White);
	TSharedRef<SWidget> HeadingText(const FText& Value, int32 Size, FLinearColor Color = FLinearColor::White);
	/** Big page title with a faint giant copy behind it and a short accent bar, as on every page. */
	TSharedRef<SWidget> PageTitle(const FText& Value, const FText& Kicker = FText::GetEmpty(), int32 Size = 38);
	/** Money / currency chip: icon, amount. */
	TSharedRef<SWidget> Chip(FName IconName, const FText& Value, FLinearColor Color);
	/** Slanted button, accent filled when bOn. */
	TSharedRef<SWidget> SlantButton(const FText& Label, TFunction<void()> Action, bool bOn = false, int32 Size = 17, FName IconName = NAME_None);
	/** Wide menu button with an icon, as in the main menu list. */
	TSharedRef<SWidget> MenuRow(const FText& Label, FName IconName, TFunction<void()> Action, bool bOn = false);
	/** Accent "do it" button. */
	TSharedRef<SWidget> BigButton(const FText& Label, TFunction<void()> Action, FLinearColor Fill = FLinearColor(-1, -1, -1));
	/** Flat button with no texture: brighter on hover. */
	const FButtonStyle& FlatStyle();
	/** Main menu word: big white slanted capitals, no box, lime on hover. */
	TSharedRef<SWidget> MenuWord(const FText& Label, TFunction<void()> Action, int32 Size = 40);
	/** Square pick tile (grey, lime frame and tick when chosen) holding any content. */
	TSharedRef<SWidget> PickTile(TSharedRef<SWidget> Content, bool bOn, float Size, TFunction<void()> Action);
	/** Section heading in lime slanted capitals, as over each tile grid. */
	TSharedRef<SWidget> Section(const FText& Value, int32 Size = 28);
	/** Key hint: a small key cap and a word ("ESC  CLOSE"). Clickable when Action is set. */
	TSharedRef<SWidget> KeyHint(const FText& Key, const FText& Label, TFunction<void()> Action = nullptr);
	/** Rarity coloured tile with an icon, a name and a count. */
	TSharedRef<SWidget> ItemTile(FName ItemId, const FText& Name, const FText& Corner, FLinearColor Rarity, float Size, TFunction<void()> Action, bool bSelected = false);
	/** Panel box with grime and an optional top stripe. */
	TSharedRef<SWidget> Card(TSharedRef<SWidget> Content, FLinearColor Fill = FLinearColor(-1, -1, -1), float Pad = 16.f);
	/** Thin hazard stripe. */
	TSharedRef<SWidget> Hazard(float Height = 6.f);
	/** The rarity colours, 0 plain to 4. */
	FLinearColor Rarity(int32 Tier);
}
