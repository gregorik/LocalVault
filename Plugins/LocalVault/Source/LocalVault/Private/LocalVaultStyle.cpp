// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT

#include "LocalVaultStyle.h"

#include "Brushes/SlateImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "Styling/SlateTypes.h"
#include "Styling/StyleColors.h"

#define LOCTEXT_NAMESPACE "LocalVaultStyle"

TSharedPtr<FSlateStyleSet> FLocalVaultStyle::StyleSet;

namespace
{
const TCHAR* const CoreIconFiles[] =
{
	TEXT("logo"), TEXT("library"), TEXT("vault"), TEXT("vault-check"), TEXT("engine"), TEXT("compat"),
	TEXT("grid"), TEXT("list"), TEXT("filter"), TEXT("refresh"), TEXT("folder"), TEXT("open"),
	TEXT("star"), TEXT("plus"), TEXT("close"), TEXT("settings"), TEXT("warning"), TEXT("check"),
	TEXT("info"), TEXT("backup"), TEXT("verify"), TEXT("trash"), TEXT("stop")
};

FString CoreResourcesDir()
{
	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("LocalVault"));
	return Plugin.IsValid() ? Plugin->GetBaseDir() / TEXT("Resources") : FPaths::ProjectPluginsDir() / TEXT("LocalVault/Resources");
}
} // namespace

FName FLocalVaultStyle::GetStyleSetName()
{
	static const FName Name(TEXT("LocalVaultCoreStyle"));
	return Name;
}

void FLocalVaultStyle::Initialize()
{
	if (StyleSet.IsValid())
	{
		return;
	}

	StyleSet = MakeShared<FSlateStyleSet>(GetStyleSetName());
	StyleSet->SetContentRoot(CoreResourcesDir());
	FSlateStyleSet* Style = StyleSet.Get();

	const FVector2D Icon16(16.0, 16.0);
	const FVector2D Icon20Size(20.0, 20.0);
	for (const TCHAR* File : CoreIconFiles)
	{
		Style->Set(*FString::Printf(TEXT("LocalVault.Icon.%s"), File),
			new FSlateVectorImageBrush(Style->RootToContentDir(FString::Printf(TEXT("Icons/%s"), File), TEXT(".svg")), Icon16));
		Style->Set(*FString::Printf(TEXT("LocalVault.Icon20.%s"), File),
			new FSlateVectorImageBrush(Style->RootToContentDir(FString::Printf(TEXT("Icons/%s"), File), TEXT(".svg")), Icon20Size));
	}

	Style->Set("LocalVault.Header", new FSlateRoundedBoxBrush(FStyleColors::Header, 0.0f));
	Style->Set("LocalVault.Rail", new FSlateRoundedBoxBrush(FStyleColors::Panel, 0.0f));
	Style->Set("LocalVault.Canvas", new FSlateRoundedBoxBrush(FStyleColors::Recessed, 0.0f));
	Style->Set("LocalVault.Card", new FSlateRoundedBoxBrush(FStyleColors::Panel, 6.0f, FStyleColors::Hover, 1.0f));
	Style->Set("LocalVault.Card.Selected", new FSlateRoundedBoxBrush(FStyleColors::Panel, 6.0f, FStyleColors::Primary, 2.0f));
	Style->Set("LocalVault.Kpi", new FSlateRoundedBoxBrush(FStyleColors::Panel, 8.0f, FStyleColors::Hover, 1.0f));
	Style->Set("LocalVault.Chip", new FSlateRoundedBoxBrush(FStyleColors::Input, 11.0f, FStyleColors::Hover, 1.0f));
	Style->Set("LocalVault.Pill", new FSlateRoundedBoxBrush(FStyleColors::Input, 9.0f));
	Style->Set("LocalVault.RailItem", new FSlateRoundedBoxBrush(FStyleColors::Transparent, 5.0f));
	Style->Set("LocalVault.RailItem.Active", new FSlateRoundedBoxBrush(FStyleColors::Select, 5.0f));
	Style->Set("LocalVault.Section", new FSlateRoundedBoxBrush(FStyleColors::Panel, 6.0f));

	const FTextBlockStyle Normal = FCoreStyle::Get().GetWidgetStyle<FTextBlockStyle>("NormalText");
	auto MakeText = [&Normal](const char* Weight, int32 Size, const FSlateColor& Color)
	{
		FTextBlockStyle TextStyle = Normal;
		TextStyle.SetFont(FCoreStyle::GetDefaultFontStyle(Weight, Size));
		TextStyle.SetColorAndOpacity(Color);
		return TextStyle;
	};

	Style->Set("LocalVault.Text.Title", MakeText("Bold", 15, FStyleColors::ForegroundHover));
	Style->Set("LocalVault.Text.Heading", MakeText("Bold", 11, FStyleColors::ForegroundHover));
	Style->Set("LocalVault.Text.Body", MakeText("Regular", 9, FStyleColors::Foreground));
	Style->Set("LocalVault.Text.Strong", MakeText("Bold", 9, FStyleColors::ForegroundHover));
	Style->Set("LocalVault.Text.Small", MakeText("Regular", 8, FStyleColors::Foreground));
	Style->Set("LocalVault.Text.Muted", MakeText("Regular", 8, FStyleColors::Hover2));
	Style->Set("LocalVault.Text.KpiValue", MakeText("Bold", 17, FStyleColors::ForegroundHover));
	Style->Set("LocalVault.Text.Eyebrow", MakeText("Bold", 7, FStyleColors::Hover2));

	FSlateStyleRegistry::RegisterSlateStyle(*StyleSet);
}

void FLocalVaultStyle::Shutdown()
{
	if (StyleSet.IsValid())
	{
		FSlateStyleRegistry::UnRegisterSlateStyle(*StyleSet);
		StyleSet.Reset();
	}
}

const ISlateStyle& FLocalVaultStyle::Get()
{
	if (!StyleSet.IsValid())
	{
		Initialize();
	}
	return *StyleSet;
}

const FSlateBrush* FLocalVaultStyle::Icon(FName Name)
{
	return Get().GetBrush(*FString::Printf(TEXT("LocalVault.Icon.%s"), *Name.ToString()));
}

const FSlateBrush* FLocalVaultStyle::Icon20(FName Name)
{
	return Get().GetBrush(*FString::Printf(TEXT("LocalVault.Icon20.%s"), *Name.ToString()));
}

const FSlateBrush* FLocalVaultStyle::Brush(FName Name)
{
	return Get().GetBrush(Name);
}

const FTextBlockStyle& FLocalVaultStyle::Text(FName Name)
{
	return Get().GetWidgetStyle<FTextBlockStyle>(*FString::Printf(TEXT("LocalVault.Text.%s"), *Name.ToString()));
}

FSlateColor FLocalVaultStyle::Accent()
{
	return FStyleColors::Primary;
}

FSlateColor FLocalVaultStyle::Muted()
{
	return FStyleColors::Hover2;
}

FSlateColor FLocalVaultStyle::CompatColor(ELocalVaultCompatStatus Status)
{
	switch (Status)
	{
	case ELocalVaultCompatStatus::Compatible:   return FStyleColors::Success;
	case ELocalVaultCompatStatus::Warnings:     return FStyleColors::Warning;
	case ELocalVaultCompatStatus::Incompatible: return FStyleColors::Error;
	default:                                    return FStyleColors::Hover2;
	}
}

FText FLocalVaultStyle::CompatLabel(ELocalVaultCompatStatus Status)
{
	switch (Status)
	{
	case ELocalVaultCompatStatus::Compatible:   return LOCTEXT("CompatOk", "Compatible");
	case ELocalVaultCompatStatus::Warnings:     return LOCTEXT("CompatWarn", "Warnings");
	case ELocalVaultCompatStatus::Incompatible: return LOCTEXT("CompatBad", "Incompatible");
	default:                                    return LOCTEXT("CompatUnknown", "Not checked");
	}
}

#undef LOCTEXT_NAMESPACE
