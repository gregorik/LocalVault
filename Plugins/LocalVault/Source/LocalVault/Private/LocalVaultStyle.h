// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "LocalVaultSubsystem.h"
#include "Styling/SlateColor.h"

class FSlateStyleSet;
class ISlateStyle;
struct FSlateBrush;
struct FTextBlockStyle;

/** Native editor-palette Slate style set and SVG icons for LocalVault Core. */
class FLocalVaultStyle
{
public:
	static void Initialize();
	static void Shutdown();
	static const ISlateStyle& Get();
	static FName GetStyleSetName();

	static const FSlateBrush* Icon(FName Name);
	static const FSlateBrush* Icon20(FName Name);
	static const FSlateBrush* Brush(FName Name);
	static const FTextBlockStyle& Text(FName Name);

	static FSlateColor Accent();
	static FSlateColor Muted();
	static FSlateColor CompatColor(ELocalVaultCompatStatus Status);
	static FText CompatLabel(ELocalVaultCompatStatus Status);

private:
	static TSharedPtr<FSlateStyleSet> StyleSet;
};
