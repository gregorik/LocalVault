// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT

#include "SLocalVaultBrowser.h"

#include "DesktopPlatformModule.h"
#include "Editor.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "IDesktopPlatform.h"
#include "ISettingsModule.h"
#include "LocalVaultEngineVersions.h"
#include "LocalVaultStyle.h"
#include "Misc/DateTime.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Styling/AppStyle.h"
#include "Styling/StyleColors.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "SLocalVaultBrowser"

namespace
{
FText FormatBytesShort(int64 Bytes)
{
	if (Bytes <= 0)
	{
		return LOCTEXT("ZeroSize", "—");
	}
	return FText::AsMemory(static_cast<uint64>(Bytes), EMemoryUnitStandard::IEC);
}

FText FormatTimestamp(int64 Ticks)
{
	if (Ticks <= 0)
	{
		return LOCTEXT("Never", "Never");
	}
	return FText::AsDateTime(FDateTime(Ticks), EDateTimeStyle::Short, EDateTimeStyle::Short);
}

FString VaultStateText(const FLocalVaultAssetInfo& Asset)
{
	if (Asset.bBackupVerified)
	{
		return TEXT("Verified");
	}
	if (!Asset.BackupPath.IsEmpty())
	{
		return TEXT("In vault");
	}
	if (Asset.bIsDownloaded)
	{
		return TEXT("Local only");
	}
	return TEXT("Source missing");
}

FSlateColor VaultStateColor(const FLocalVaultAssetInfo& Asset)
{
	if (Asset.bBackupVerified)
	{
		return FStyleColors::Success;
	}
	if (!Asset.BackupPath.IsEmpty())
	{
		return FStyleColors::AccentBlue;
	}
	if (Asset.bIsDownloaded)
	{
		return FStyleColors::Hover2;
	}
	return FStyleColors::Warning;
}

FName VaultStateIcon(const FLocalVaultAssetInfo& Asset)
{
	if (Asset.bBackupVerified)
	{
		return TEXT("vault-check");
	}
	if (!Asset.BackupPath.IsEmpty())
	{
		return TEXT("vault");
	}
	return Asset.bIsDownloaded ? TEXT("folder") : TEXT("warning");
}

TSharedRef<SWidget> MakeBadgePill(FName IconName, const FText& Label, const FSlateColor& Tint)
{
	return SNew(SBorder)
		.BorderImage(FLocalVaultStyle::Brush("LocalVault.Pill"))
		.Padding(FMargin(6.f, 2.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 4.f, 0.f)
			[
				SNew(SImage)
				.Image(FLocalVaultStyle::Icon(IconName))
				.DesiredSizeOverride(FVector2D(12.f, 12.f))
				.ColorAndOpacity(Tint)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(Label)
				.TextStyle(&FLocalVaultStyle::Text("Small"))
				.ColorAndOpacity(Tint)
			]
		];
}

TSharedRef<SWidget> MakeIconButton(FName IconName, const FText& Label, const FText& Tooltip, TAttribute<bool> bEnabled, FOnClicked OnClicked)
{
	return SNew(SButton)
		.ButtonStyle(FAppStyle::Get(), "Button")
		.ContentPadding(FMargin(8.f, 4.f))
		.ToolTipText(Tooltip)
		.IsEnabled(MoveTemp(bEnabled))
		.OnClicked(MoveTemp(OnClicked))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Label.IsEmpty() ? 0.f : 5.f, 0.f)
			[
				SNew(SImage)
				.Image(FLocalVaultStyle::Icon(IconName))
				.DesiredSizeOverride(FVector2D(14.f, 14.f))
				.ColorAndOpacity(FSlateColor::UseForeground())
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Visibility(Label.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible)
				.Text(Label)
				.TextStyle(&FLocalVaultStyle::Text("Body"))
			]
		];
}

TSharedRef<SWidget> MakeKeyValueRow(const FText& Key, const FText& Value)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 2.f, 10.f, 2.f)
		[
			SNew(SBox).WidthOverride(92.f)
			[
				SNew(STextBlock)
				.Text(Key)
				.TextStyle(&FLocalVaultStyle::Text("Muted"))
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 2.f)
		[
			SNew(STextBlock)
			.Text(Value)
			.TextStyle(&FLocalVaultStyle::Text("Small"))
			.AutoWrapText(true)
		];
}
} // namespace

void SLocalVaultBrowser::Construct(const FArguments&)
{
	if (GEditor)
	{
		Subsystem = GEditor->GetEditorSubsystem<ULocalVaultSubsystem>();
	}

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildHeader()
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SSeparator).Thickness(1.f)
		]
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SSplitter)
			.Orientation(Orient_Horizontal)
			+ SSplitter::Slot().Value(0.18f).MinSize(175.f)
			[
				BuildLeftRail()
			]
			+ SSplitter::Slot().Value(0.54f).MinSize(320.f)
			[
				BuildLibraryCanvas()
			]
			+ SSplitter::Slot().Value(0.28f).MinSize(250.f)
			[
				SNew(SBorder)
				.BorderImage(FLocalVaultStyle::Brush("LocalVault.Rail"))
				.Padding(FMargin(12.f, 10.f))
				[
					SAssignNew(DrawerBox, SBox)
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SSeparator).Thickness(1.f)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildStatusBar()
		]
	];

	if (Subsystem.IsValid())
	{
		UpdatedHandle = Subsystem->OnVaultUpdated.AddSP(this, &SLocalVaultBrowser::RefreshAll);
	}

	RefreshAll();
}

SLocalVaultBrowser::~SLocalVaultBrowser()
{
	if (Subsystem.IsValid())
	{
		Subsystem->OnVaultUpdated.Remove(UpdatedHandle);
	}
}

FReply SLocalVaultBrowser::OnPreviewKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.IsControlDown() && InKeyEvent.GetKey() == EKeys::F && SearchBox.IsValid())
	{
		FSlateApplication::Get().SetKeyboardFocus(SearchBox);
		return FReply::Handled();
	}
	return SCompoundWidget::OnPreviewKeyDown(MyGeometry, InKeyEvent);
}

TSharedRef<SWidget> SLocalVaultBrowser::BuildHeader()
{
	const auto IsIdle = [this]() { return Subsystem.IsValid() && !Subsystem->IsOperationInProgress(); };

	return SNew(SBorder)
		.BorderImage(FLocalVaultStyle::Brush("LocalVault.Header"))
		.Padding(FMargin(14.f, 10.f))
		[
			SNew(SHorizontalBox)
			// Brand mark + title
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 16.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(SImage)
					.Image(FLocalVaultStyle::Icon20("logo"))
					.DesiredSizeOverride(FVector2D(24.f, 24.f))
					.ColorAndOpacity(FLocalVaultStyle::Accent())
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(LOCTEXT("BrandTitle", "LocalVault Core"))
						.TextStyle(&FLocalVaultStyle::Text("Title"))
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(LOCTEXT("BrandSub", "GREGORIGIN  ·  0.2  ·  MIT"))
						.TextStyle(&FLocalVaultStyle::Text("Eyebrow"))
					]
				]
			]
			// Search box
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)
			[
				SAssignNew(SearchBox, SSearchBox)
				.HintText(LOCTEXT("SearchHint", "Search titles, publishers, IDs, tags, collections, engine (Ctrl+F)"))
				.OnTextChanged_Lambda([this](const FText& NewText)
				{
					SearchText = NewText.ToString();
					RefreshAssets();
				})
			]
			// Live state pill
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f)
			[
				SNew(SBorder)
				.BorderImage(FLocalVaultStyle::Brush("LocalVault.Pill"))
				.Padding(FMargin(8.f, 4.f))
				[
					SNew(STextBlock)
					.TextStyle(&FLocalVaultStyle::Text("Small"))
					.ColorAndOpacity_Lambda([this]()
					{
						return (Subsystem.IsValid() && Subsystem->IsOperationInProgress())
							? FStyleColors::Warning
							: FStyleColors::Success;
					})
					.Text_Lambda([this]()
					{
						return (Subsystem.IsValid() && Subsystem->IsOperationInProgress())
							? LOCTEXT("PillBusy", "● Working")
							: LOCTEXT("PillReady", "● Offline Ready");
					})
				]
			]
			// Primary header buttons
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 6.f, 0.f)
			[
				MakeIconButton("refresh", LOCTEXT("ScanCache", "Scan Cache"),
					LOCTEXT("ScanCacheTip", "Scan the local Fab cache folder offline (no network requests)."),
					TAttribute<bool>::CreateLambda(IsIdle),
					FOnClicked::CreateLambda([this]()
					{
						if (Subsystem.IsValid()) { Subsystem->RefreshOwnedAssets(); }
						return FReply::Handled();
					}))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 6.f, 0.f)
			[
				MakeIconButton("plus", LOCTEXT("ImportFolder", "Import Folder"),
					LOCTEXT("ImportFolderTip", "Register a local unpacked asset pack folder (Gumroad, itch.io, or studio pack) in the catalog."),
					TAttribute<bool>::CreateLambda(IsIdle),
					FOnClicked::CreateLambda([this]()
					{
						OpenImportFolderDialog();
						return FReply::Handled();
					}))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 6.f, 0.f)
			[
				MakeIconButton("folder", FText::GetEmpty(),
					LOCTEXT("OpenVaultTip", "Open the LocalVault Core storage root in Explorer."),
					true,
					FOnClicked::CreateLambda([this]()
					{
						if (Subsystem.IsValid()) { OpenFolderPath(Subsystem->GetStorageRoot()); }
						return FReply::Handled();
					}))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				MakeIconButton("settings", FText::GetEmpty(),
					LOCTEXT("PrefsTip", "Open Project Settings > Plugins > LocalVault Core."),
					true,
					FOnClicked::CreateLambda([this]()
					{
						OpenPreferences();
						return FReply::Handled();
					}))
			]
		];
}

TSharedRef<SWidget> SLocalVaultBrowser::BuildLeftRail()
{
	return SNew(SBorder)
		.BorderImage(FLocalVaultStyle::Brush("LocalVault.Rail"))
		.Padding(FMargin(8.f, 10.f))
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot().Padding(4.f, 0.f, 4.f, 6.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("RailStatuses", "STATUSES"))
				.TextStyle(&FLocalVaultStyle::Text("Eyebrow"))
			]
			+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 12.f)
			[
				SAssignNew(RailStatusBox, SVerticalBox)
			]
			+ SScrollBox::Slot().Padding(4.f, 0.f, 4.f, 6.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("RailCollections", "COLLECTIONS"))
				.TextStyle(&FLocalVaultStyle::Text("Eyebrow"))
			]
			+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 12.f)
			[
				SAssignNew(RailCollectionBox, SVerticalBox)
			]
			+ SScrollBox::Slot().Padding(4.f, 0.f, 4.f, 6.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("RailTags", "TAGS"))
				.TextStyle(&FLocalVaultStyle::Text("Eyebrow"))
			]
			+ SScrollBox::Slot()
			[
				SAssignNew(RailTagBox, SVerticalBox)
			]
		];
}

TSharedRef<SWidget> SLocalVaultBrowser::BuildLibraryCanvas()
{
	return SNew(SBorder)
		.BorderImage(FLocalVaultStyle::Brush("LocalVault.Canvas"))
		.Padding(FMargin(12.f, 10.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
			[
				BuildKpiStrip()
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				BuildToolbar()
			]
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SAssignNew(ViewSwitcher, SWidgetSwitcher)
				.WidgetIndex_Lambda([this]()
				{
					if (FilteredAssets.IsEmpty())
					{
						return 2;
					}
					return bGridView ? 0 : 1;
				})
				// 0: Grid
				+ SWidgetSwitcher::Slot()
				[
					SAssignNew(TileView, STileView<FAssetItem>)
					.ListItemsSource(&FilteredAssets)
					.ItemWidth(220.f)
					.ItemHeight(124.f)
					.ItemAlignment(EListItemAlignment::LeftAligned)
					.SelectionMode(ESelectionMode::Multi)
					.ClearSelectionOnClick(false)
					.OnGenerateTile(this, &SLocalVaultBrowser::GenerateTile)
					.OnSelectionChanged_Lambda([this](FAssetItem, ESelectInfo::Type) { SyncSelectionFromView(true); })
				]
				// 1: List
				+ SWidgetSwitcher::Slot()
				[
					SAssignNew(ListView, SListView<FAssetItem>)
					.ListItemsSource(&FilteredAssets)
					.SelectionMode(ESelectionMode::Multi)
					.ClearSelectionOnClick(false)
					.OnGenerateRow(this, &SLocalVaultBrowser::GenerateRow)
					.OnSelectionChanged_Lambda([this](FAssetItem, ESelectInfo::Type) { SyncSelectionFromView(false); })
				]
				// 2: Empty state
				+ SWidgetSwitcher::Slot()
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(SBorder)
					.BorderImage(FLocalVaultStyle::Brush("LocalVault.Card"))
					.Padding(FMargin(24.f, 18.f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 6.f)
						[
							SNew(SImage)
							.Image(FLocalVaultStyle::Icon20("logo"))
							.DesiredSizeOverride(FVector2D(32.f, 32.f))
							.ColorAndOpacity(FLocalVaultStyle::Muted())
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 4.f)
						[
							SNew(STextBlock)
							.Text_Lambda([this]()
							{
								return AllAssets.IsEmpty()
									? LOCTEXT("EmptyCatalogTitle", "No local assets tracked yet")
									: LOCTEXT("EmptyFilterTitle", "No assets match the current filter");
							})
							.TextStyle(&FLocalVaultStyle::Text("Heading"))
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SNew(STextBlock)
							.Text_Lambda([this]()
							{
								return AllAssets.IsEmpty()
									? LOCTEXT("EmptyCatalogHint", "Click Scan Cache to discover downloaded Fab payloads, or Import Folder for any local pack.")
									: LOCTEXT("EmptyFilterHint", "Clear the search query or click a filter chip to broaden the list.");
							})
							.TextStyle(&FLocalVaultStyle::Text("Muted"))
							.AutoWrapText(true)
						]
					]
				]
			]
		];
}

TSharedRef<SWidget> SLocalVaultBrowser::BuildKpiStrip()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 8.f, 0.f)
		[
			BuildKpiCard("library", LOCTEXT("KpiLibrary", "LIBRARY"),
				[this]() { return CountTotal; }, ESmartFilter::All,
				[]() { return FStyleColors::AccentBlue; })
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 8.f, 0.f)
		[
			BuildKpiCard("vault-check", LOCTEXT("KpiVaulted", "IN VAULT"),
				[this]() { return CountVaulted; }, ESmartFilter::InVault,
				[]() { return FStyleColors::Success; })
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 8.f, 0.f)
		[
			BuildKpiCard("verify", LOCTEXT("KpiVerify", "TO VERIFY"),
				[this]() { return CountToVerify; }, ESmartFilter::NeedsVerification,
				[]() { return FStyleColors::Warning; })
		]
		+ SHorizontalBox::Slot().FillWidth(1.f)
		[
			BuildKpiCard("compat", LOCTEXT("KpiIncompatible", "INCOMPATIBLE"),
				[this]() { return CountIncompatible; }, ESmartFilter::Incompatible,
				[this]() { return CountIncompatible > 0 ? FStyleColors::Error : FStyleColors::Hover2; })
		];
}

TSharedRef<SWidget> SLocalVaultBrowser::BuildKpiCard(
	FName IconName,
	const FText& Label,
	TFunction<int32()> ValueFn,
	ESmartFilter TargetFilter,
	TFunction<FSlateColor()> TintFn)
{
	return SNew(SButton)
		.ButtonStyle(FAppStyle::Get(), "NoBorder")
		.ContentPadding(0.f)
		.OnClicked_Lambda([this, TargetFilter]()
		{
			SetSmartFilter(TargetFilter);
			return FReply::Handled();
		})
		[
			SNew(SBorder)
			.BorderImage_Lambda([this, TargetFilter]()
			{
				return (ActiveSmartFilter == TargetFilter && ActiveCollection.IsEmpty() && ActiveTag.IsEmpty())
					? FLocalVaultStyle::Brush("LocalVault.Card.Selected")
					: FLocalVaultStyle::Brush("LocalVault.Kpi");
			})
			.Padding(FMargin(12.f, 8.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(Label)
						.TextStyle(&FLocalVaultStyle::Text("Eyebrow"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
					[
						SNew(STextBlock)
						.Text_Lambda([ValueFn]() { return FText::AsNumber(ValueFn()); })
						.TextStyle(&FLocalVaultStyle::Text("KpiValue"))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
				[
					SNew(SImage)
					.Image(FLocalVaultStyle::Icon(IconName))
					.DesiredSizeOverride(FVector2D(16.f, 16.f))
					.ColorAndOpacity_Lambda([TintFn]() { return TintFn(); })
				]
			]
		];
}

TSharedRef<SWidget> SLocalVaultBrowser::BuildToolbar()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SAssignNew(ActiveChipsBox, SHorizontalBox)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f)
		[
			SNew(STextBlock)
			.TextStyle(&FLocalVaultStyle::Text("Muted"))
			.Text_Lambda([this]()
			{
				return FText::FromString(FString::Printf(TEXT("%d of %d"), FilteredAssets.Num(), AllAssets.Num()));
			})
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 6.f, 0.f)
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "Button")
			.ContentPadding(FMargin(8.f, 3.f))
			.ToolTipText(LOCTEXT("CycleSortTip", "Click to cycle sort order (Title, Size, Engine, Status)."))
			.OnClicked_Lambda([this]()
			{
				const int32 Next = (static_cast<int32>(SortKey) + 1) % 4;
				SortKey = static_cast<ESortKey>(Next);
				RefreshAssets();
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.TextStyle(&FLocalVaultStyle::Text("Small"))
				.Text_Lambda([this]()
				{
					return FText::Format(LOCTEXT("SortFmt", "Sort: {0}"), SortKeyLabel(SortKey));
				})
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "Button")
			.ContentPadding(FMargin(6.f, 3.f))
			.ToolTipText(LOCTEXT("ToggleSortDirTip", "Toggle ascending / descending sort."))
			.OnClicked_Lambda([this]()
			{
				bSortDescending = !bSortDescending;
				RefreshAssets();
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.TextStyle(&FLocalVaultStyle::Text("Small"))
				.Text_Lambda([this]() { return FText::FromString(bSortDescending ? TEXT("↓") : TEXT("↑")); })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 3.f, 0.f)
		[
			MakeIconButton("grid", FText::GetEmpty(), LOCTEXT("GridTip", "Grid view"), true,
				FOnClicked::CreateLambda([this]() { bGridView = true; return FReply::Handled(); }))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			MakeIconButton("list", FText::GetEmpty(), LOCTEXT("ListTip", "List view"), true,
				FOnClicked::CreateLambda([this]() { bGridView = false; return FReply::Handled(); }))
		];
}

TSharedRef<SWidget> SLocalVaultBrowser::BuildStatusBar()
{
	return SNew(SBorder)
		.BorderImage(FLocalVaultStyle::Brush("LocalVault.Header"))
		.Padding(FMargin(12.f, 6.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.TextStyle(&FLocalVaultStyle::Text("Small"))
				.ColorAndOpacity(FLocalVaultStyle::Muted())
				.Text_Lambda([this]()
				{
					return Subsystem.IsValid()
						? Subsystem->GetStatusText()
						: LOCTEXT("NoSub", "Editor subsystem unavailable.");
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f)
			[
				MakeIconButton("stop", LOCTEXT("CancelBtn", "Cancel"),
					LOCTEXT("CancelTip", "Stop the active backup, verification, or compatibility check between files."),
					TAttribute<bool>::CreateLambda([this]() { return Subsystem.IsValid() && Subsystem->IsOperationInProgress(); }),
					FOnClicked::CreateLambda([this]()
					{
						if (Subsystem.IsValid()) { Subsystem->CancelOperation(); }
						return FReply::Handled();
					}))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.TextStyle(&FLocalVaultStyle::Text("Muted"))
				.Text_Lambda([this]()
				{
					if (!Subsystem.IsValid())
					{
						return FText::GetEmpty();
					}
					return FText::FromString(FString::Printf(TEXT("Vault: %s  ·  %s"),
						*Subsystem->GetStorageRoot(), *Subsystem->GetVaultFreeSpaceText()));
				})
			]
		];
}

TSharedRef<ITableRow> SLocalVaultBrowser::GenerateTile(FAssetItem Item, const TSharedRef<STableViewBase>& Owner)
{
	const FString AssetId = Item->AssetId;
	const FText CompatBadgeText = !Item->MinimumEngine.IsEmpty()
		? FText::FromString(Item->MinimumEngine.StartsWith(TEXT("newer")) ? Item->MinimumEngine : Item->MinimumEngine + TEXT("+"))
		: FLocalVaultStyle::CompatLabel(Item->CompatStatus);

	return SNew(STableRow<FAssetItem>, Owner)
		.Padding(FMargin(4.f))
		[
			SNew(SBorder)
			.BorderImage_Lambda([this, AssetId]()
			{
				return SelectedAssetIds.Contains(AssetId)
					? FLocalVaultStyle::Brush("LocalVault.Card.Selected")
					: FLocalVaultStyle::Brush("LocalVault.Card");
			})
			.Padding(FMargin(10.f, 8.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[
						SNew(STextBlock)
						.Text(FText::FromString(Item->Title))
						.TextStyle(&FLocalVaultStyle::Text("Strong"))
						.AutoWrapText(false)
						.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.f, 0.f, 0.f, 0.f)
					[
						SNew(SImage)
						.Visibility(Item->bIsWishlisted ? EVisibility::Visible : EVisibility::Collapsed)
						.Image(FLocalVaultStyle::Icon("star"))
						.DesiredSizeOverride(FVector2D(13.f, 13.f))
						.ColorAndOpacity(FStyleColors::Warning)
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 6.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Item->Source + TEXT(" · ") + FormatBytesShort(PreferredSize(*Item)).ToString()))
					.TextStyle(&FLocalVaultStyle::Text("Muted"))
					.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
				]
				+ SVerticalBox::Slot().FillHeight(1.f)
				[
					SNew(SSpacer)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4.f, 4.f))
					+ SWrapBox::Slot()
					[
						MakeBadgePill(VaultStateIcon(*Item), FText::FromString(VaultStateText(*Item)), VaultStateColor(*Item))
					]
					+ SWrapBox::Slot()
					[
						MakeBadgePill("compat", CompatBadgeText, FLocalVaultStyle::CompatColor(Item->CompatStatus))
					]
				]
			]
		];
}

TSharedRef<ITableRow> SLocalVaultBrowser::GenerateRow(FAssetItem Item, const TSharedRef<STableViewBase>& Owner)
{
	const FString AssetId = Item->AssetId;
	const FText CompatBadgeText = !Item->MinimumEngine.IsEmpty()
		? FText::FromString(Item->MinimumEngine.StartsWith(TEXT("newer")) ? Item->MinimumEngine : Item->MinimumEngine + TEXT("+"))
		: FLocalVaultStyle::CompatLabel(Item->CompatStatus);

	return SNew(STableRow<FAssetItem>, Owner)
		.Padding(FMargin(2.f, 3.f))
		[
			SNew(SBorder)
			.BorderImage_Lambda([this, AssetId]()
			{
				return SelectedAssetIds.Contains(AssetId)
					? FLocalVaultStyle::Brush("LocalVault.Card.Selected")
					: FLocalVaultStyle::Brush("LocalVault.Card");
			})
			.Padding(FMargin(10.f, 6.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.38f).VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 5.f, 0.f)
					[
						SNew(SImage)
						.Visibility(Item->bIsWishlisted ? EVisibility::Visible : EVisibility::Collapsed)
						.Image(FLocalVaultStyle::Icon("star"))
						.DesiredSizeOverride(FVector2D(12.f, 12.f))
						.ColorAndOpacity(FStyleColors::Warning)
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(Item->Title))
						.TextStyle(&FLocalVaultStyle::Text("Strong"))
						.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
					]
				]
				+ SHorizontalBox::Slot().FillWidth(0.18f).VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Item->Source))
					.TextStyle(&FLocalVaultStyle::Text("Muted"))
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 6.f, 0.f)
				[
					MakeBadgePill(VaultStateIcon(*Item), FText::FromString(VaultStateText(*Item)), VaultStateColor(*Item))
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f)
				[
					MakeBadgePill("compat", CompatBadgeText, FLocalVaultStyle::CompatColor(Item->CompatStatus))
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(72.f).HAlign(HAlign_Right)
					[
						SNew(STextBlock)
						.Text(FormatBytesShort(PreferredSize(*Item)))
						.TextStyle(&FLocalVaultStyle::Text("Muted"))
					]
				]
			]
		];
}

void SLocalVaultBrowser::RebuildRail()
{
	if (!RailStatusBox.IsValid() || !RailCollectionBox.IsValid() || !RailTagBox.IsValid())
	{
		return;
	}

	RailStatusBox->ClearChildren();
	RailCollectionBox->ClearChildren();
	RailTagBox->ClearChildren();

	auto AddRailButton = [](const TSharedPtr<SVerticalBox>& Box, const FText& Label, int32 Count, bool bActive, FOnClicked OnClicked)
	{
		Box->AddSlot().AutoHeight().Padding(0.f, 1.f)
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "NoBorder")
			.ContentPadding(0.f)
			.OnClicked(MoveTemp(OnClicked))
			[
				SNew(SBorder)
				.BorderImage(bActive ? FLocalVaultStyle::Brush("LocalVault.RailItem.Active") : FLocalVaultStyle::Brush("LocalVault.RailItem"))
				.Padding(FMargin(8.f, 4.f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(Label)
						.TextStyle(&FLocalVaultStyle::Text(bActive ? "Strong" : "Body"))
						.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 0.f, 0.f)
					[
						SNew(STextBlock)
						.Text(FText::AsNumber(Count))
						.TextStyle(&FLocalVaultStyle::Text("Muted"))
					]
				]
			]
		];
	};

	const TPair<ESmartFilter, int32> StatusRows[] =
	{
		{ ESmartFilter::All, CountTotal },
		{ ESmartFilter::LocalPayload, CountLocal },
		{ ESmartFilter::InVault, CountVaulted },
		{ ESmartFilter::NotBackedUp, CountNotBackedUp },
		{ ESmartFilter::NeedsVerification, CountToVerify },
		{ ESmartFilter::Incompatible, CountIncompatible },
		{ ESmartFilter::Wishlist, CountWishlist },
	};
	for (const auto& Row : StatusRows)
	{
		const bool bActive = ActiveSmartFilter == Row.Key && ActiveCollection.IsEmpty() && ActiveTag.IsEmpty();
		AddRailButton(RailStatusBox, SmartFilterLabel(Row.Key), Row.Value, bActive,
			FOnClicked::CreateLambda([this, Filter = Row.Key]() { SetSmartFilter(Filter); return FReply::Handled(); }));
	}

	TMap<FString, int32> CollectionCounts;
	TMap<FString, int32> TagCounts;
	for (const FLocalVaultAssetInfo& Asset : AllAssets)
	{
		for (const FString& C : Asset.Collections)
		{
			++CollectionCounts.FindOrAdd(C);
		}
		for (const FString& T : Asset.CustomTags)
		{
			++TagCounts.FindOrAdd(T);
		}
	}

	TArray<FString> SortedCollections;
	CollectionCounts.GetKeys(SortedCollections);
	SortedCollections.Sort();
	if (SortedCollections.IsEmpty())
	{
		RailCollectionBox->AddSlot().AutoHeight().Padding(8.f, 2.f)
		[
			SNew(STextBlock).Text(LOCTEXT("NoCollections", "No collections yet")).TextStyle(&FLocalVaultStyle::Text("Muted"))
		];
	}
	else
	{
		for (const FString& Name : SortedCollections)
		{
			AddRailButton(RailCollectionBox, FText::FromString(Name), CollectionCounts[Name], ActiveCollection == Name,
				FOnClicked::CreateLambda([this, Name]() { SetCollectionFilter(Name); return FReply::Handled(); }));
		}
	}

	TArray<FString> SortedTags;
	TagCounts.GetKeys(SortedTags);
	SortedTags.Sort();
	if (SortedTags.IsEmpty())
	{
		RailTagBox->AddSlot().AutoHeight().Padding(8.f, 2.f)
		[
			SNew(STextBlock).Text(LOCTEXT("NoTags", "No tags yet")).TextStyle(&FLocalVaultStyle::Text("Muted"))
		];
	}
	else
	{
		for (const FString& Name : SortedTags)
		{
			AddRailButton(RailTagBox, FText::FromString(Name), TagCounts[Name], ActiveTag == Name,
				FOnClicked::CreateLambda([this, Name]() { SetTagFilter(Name); return FReply::Handled(); }));
		}
	}
}

void SLocalVaultBrowser::RebuildChips()
{
	if (!ActiveChipsBox.IsValid())
	{
		return;
	}
	ActiveChipsBox->ClearChildren();

	auto AddChip = [this](const FString& Text, FOnClicked OnRemove)
	{
		ActiveChipsBox->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 6.f, 0.f)
		[
			SNew(SBorder)
			.BorderImage(FLocalVaultStyle::Brush("LocalVault.Chip"))
			.Padding(FMargin(8.f, 2.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 4.f, 0.f)
				[
					SNew(STextBlock).Text(FText::FromString(Text)).TextStyle(&FLocalVaultStyle::Text("Small"))
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "NoBorder")
					.ContentPadding(0.f)
					.OnClicked(MoveTemp(OnRemove))
					[
						SNew(SImage)
						.Image(FLocalVaultStyle::Icon("close"))
						.DesiredSizeOverride(FVector2D(10.f, 10.f))
						.ColorAndOpacity(FLocalVaultStyle::Muted())
					]
				]
			]
		];
	};

	if (ActiveSmartFilter != ESmartFilter::All)
	{
		AddChip(SmartFilterLabel(ActiveSmartFilter).ToString(), FOnClicked::CreateLambda([this]()
		{
			ActiveSmartFilter = ESmartFilter::All;
			RefreshAll();
			return FReply::Handled();
		}));
	}
	if (!ActiveCollection.IsEmpty())
	{
		AddChip(TEXT("Collection: ") + ActiveCollection, FOnClicked::CreateLambda([this]()
		{
			ActiveCollection.Empty();
			RefreshAll();
			return FReply::Handled();
		}));
	}
	if (!ActiveTag.IsEmpty())
	{
		AddChip(TEXT("Tag: ") + ActiveTag, FOnClicked::CreateLambda([this]()
		{
			ActiveTag.Empty();
			RefreshAll();
			return FReply::Handled();
		}));
	}
}

void SLocalVaultBrowser::RebuildDrawer()
{
	if (!DrawerBox.IsValid())
	{
		return;
	}

	if (SelectedAssetIds.IsEmpty())
	{
		DrawerBox->SetContent(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 16.f, 0.f, 6.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("DrawerEmptyTitle", "Asset Details"))
				.TextStyle(&FLocalVaultStyle::Text("Heading"))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Text(LOCTEXT("DrawerEmptyHint", "Select one or more assets to run checksum-verified backups, inspect UE 5.5–5.9 package headers, open folders, or edit tags and collections."))
				.TextStyle(&FLocalVaultStyle::Text("Muted"))
				.AutoWrapText(true)
			]);
		return;
	}

	if (SelectedAssetIds.Num() == 1)
	{
		if (const FLocalVaultAssetInfo* Asset = FindTrackedAsset(SelectedAssetIds[0]))
		{
			DrawerBox->SetContent(BuildSingleAssetDrawer(*Asset));
			return;
		}
	}

	DrawerBox->SetContent(BuildMultiAssetDrawer(SelectedAssetIds));
}

TSharedRef<SWidget> SLocalVaultBrowser::BuildSingleAssetDrawer(const FLocalVaultAssetInfo& Asset)
{
	const FString AssetId = Asset.AssetId;
	const FString LocalPath = Asset.LocalPath;
	const FString BackupPath = Asset.BackupPath;
	const bool bWishlisted = Asset.bIsWishlisted;
	const auto IsIdle = [this]() { return Subsystem.IsValid() && !Subsystem->IsOperationInProgress(); };

	const FText CompatBadgeText = !Asset.MinimumEngine.IsEmpty()
		? FText::FromString(Asset.MinimumEngine.StartsWith(TEXT("newer")) ? Asset.MinimumEngine : Asset.MinimumEngine + TEXT("+"))
		: FLocalVaultStyle::CompatLabel(Asset.CompatStatus);

	TSharedRef<SWrapBox> ModulesWrap = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4.f, 4.f));
	for (const FString& Mod : Asset.ScriptModules)
	{
		ModulesWrap->AddSlot()
		[
			SNew(SBorder)
			.BorderImage(FLocalVaultStyle::Brush("LocalVault.Chip"))
			.Padding(FMargin(6.f, 2.f))
			[
				SNew(STextBlock).Text(FText::FromString(Mod)).TextStyle(&FLocalVaultStyle::Text("Small"))
			]
		];
	}

	return SNew(SScrollBox)
		// Title & pills
		+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 4.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Asset.Title))
			.TextStyle(&FLocalVaultStyle::Text("Title"))
			.AutoWrapText(true)
		]
		+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Asset.Author + TEXT("  ·  ") + Asset.Source))
			.TextStyle(&FLocalVaultStyle::Text("Muted"))
			.AutoWrapText(true)
		]
		+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 10.f)
		[
			SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5.f, 5.f))
			+ SWrapBox::Slot()[MakeBadgePill(VaultStateIcon(Asset), FText::FromString(VaultStateText(Asset)), VaultStateColor(Asset))]
			+ SWrapBox::Slot()[MakeBadgePill("compat", CompatBadgeText, FLocalVaultStyle::CompatColor(Asset.CompatStatus))]
			+ SWrapBox::Slot()
			[
				SNew(SBox).Visibility(bWishlisted ? EVisibility::Visible : EVisibility::Collapsed)
				[
					MakeBadgePill("star", LOCTEXT("WishPill", "Wishlisted"), FStyleColors::Warning)
				]
			]
		]
		// Primary actions
		+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 10.f)
		[
			SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6.f, 6.f))
			+ SWrapBox::Slot()
			[
				MakeIconButton("backup", LOCTEXT("ActBackup", "Back Up"),
					LOCTEXT("ActBackupTip", "Create an immutable SHA-1 checksum-verified backup snapshot."),
					TAttribute<bool>::CreateLambda([IsIdle, bHasLocal = Asset.bIsDownloaded]() { return IsIdle() && bHasLocal; }),
					FOnClicked::CreateLambda([this, AssetId]()
					{
						if (Subsystem.IsValid()) { Subsystem->BackupAssets({ AssetId }); }
						return FReply::Handled();
					}))
			]
			+ SWrapBox::Slot()
			[
				MakeIconButton("verify", LOCTEXT("ActVerify", "Verify"),
					LOCTEXT("ActVerifyTip", "Re-hash backup files on disk and compare against LocalVaultManifest.json."),
					TAttribute<bool>::CreateLambda([IsIdle, bHasBackup = !Asset.BackupPath.IsEmpty()]() { return IsIdle() && bHasBackup; }),
					FOnClicked::CreateLambda([this, AssetId]()
					{
						if (Subsystem.IsValid()) { Subsystem->VerifyAssets({ AssetId }); }
						return FReply::Handled();
					}))
			]
			+ SWrapBox::Slot()
			[
				MakeIconButton("compat", LOCTEXT("ActCompat", "Check Compat"),
					LOCTEXT("ActCompatTip", "Inspect .uasset/.umap package headers without loading UObjects (UE 5.5–5.9)."),
					TAttribute<bool>::CreateLambda(IsIdle),
					FOnClicked::CreateLambda([this, AssetId]()
					{
						if (Subsystem.IsValid()) { Subsystem->CheckCompatibility({ AssetId }); }
						return FReply::Handled();
					}))
			]
			+ SWrapBox::Slot()
			[
				MakeIconButton("star", bWishlisted ? LOCTEXT("ActUnwish", "Unwishlist") : LOCTEXT("ActWish", "Wishlist"),
					LOCTEXT("ActWishTip", "Toggle local wishlist flag."),
					TAttribute<bool>::CreateLambda(IsIdle),
					FOnClicked::CreateLambda([this, AssetId, bWishlisted]()
					{
						if (Subsystem.IsValid()) { Subsystem->SetAssetWishlistState(AssetId, !bWishlisted); }
						return FReply::Handled();
					}))
			]
			+ SWrapBox::Slot()
			[
				MakeIconButton("open", LOCTEXT("ActSrcFolder", "Source"),
					LOCTEXT("ActSrcFolderTip", "Open source folder in Explorer."),
					!LocalPath.IsEmpty(),
					FOnClicked::CreateLambda([this, LocalPath]() { OpenFolderPath(LocalPath); return FReply::Handled(); }))
			]
			+ SWrapBox::Slot()
			[
				MakeIconButton("folder", LOCTEXT("ActBakFolder", "Backup"),
					LOCTEXT("ActBakFolderTip", "Open latest vault backup folder in Explorer."),
					!BackupPath.IsEmpty(),
					FOnClicked::CreateLambda([this, BackupPath]() { OpenFolderPath(BackupPath); return FReply::Handled(); }))
			]
			+ SWrapBox::Slot()
			[
				MakeIconButton("trash", LOCTEXT("ActRemove", "Remove"),
					LOCTEXT("ActRemoveTip", "Remove this record from the Core catalog index. Files on disk are never deleted."),
					TAttribute<bool>::CreateLambda(IsIdle),
					FOnClicked::CreateLambda([this, AssetId]()
					{
						if (Subsystem.IsValid()) { Subsystem->RemoveTrackedAsset(AssetId); }
						return FReply::Handled();
					}))
			]
		]
		// Error callout (if any)
		+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, Asset.LastOperationError.IsEmpty() ? 0.f : 10.f)
		[
			SNew(SBorder)
			.Visibility(Asset.LastOperationError.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible)
			.BorderImage(FLocalVaultStyle::Brush("LocalVault.Card"))
			.Padding(FMargin(8.f, 6.f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Asset.LastOperationError))
				.TextStyle(&FLocalVaultStyle::Text("Small"))
				.ColorAndOpacity(FStyleColors::Warning)
				.AutoWrapText(true)
			]
		]
		// Storage & status section
		+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 10.f)
		[
			SNew(SBorder)
			.BorderImage(FLocalVaultStyle::Brush("LocalVault.Section"))
			.Padding(FMargin(10.f, 8.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
				[
					SNew(STextBlock).Text(LOCTEXT("SecStatus", "STORAGE & CUSTODY")).TextStyle(&FLocalVaultStyle::Text("Eyebrow"))
				]
				+ SVerticalBox::Slot().AutoHeight()[MakeKeyValueRow(LOCTEXT("KvId", "Asset ID"), FText::FromString(Asset.AssetId))]
				+ SVerticalBox::Slot().AutoHeight()[MakeKeyValueRow(LOCTEXT("KvLocalSize", "Source size"), FormatBytesShort(Asset.LocalSizeBytes))]
				+ SVerticalBox::Slot().AutoHeight()[MakeKeyValueRow(LOCTEXT("KvBakSize", "Backup size"), FormatBytesShort(Asset.BackupSizeBytes))]
				+ SVerticalBox::Slot().AutoHeight()[MakeKeyValueRow(LOCTEXT("KvLastBak", "Last backup"), FormatTimestamp(Asset.LastBackupTicks))]
				+ SVerticalBox::Slot().AutoHeight()[MakeKeyValueRow(LOCTEXT("KvSrc", "Source path"), FText::FromString(LocalPath.IsEmpty() ? TEXT("—") : LocalPath))]
				+ SVerticalBox::Slot().AutoHeight()[MakeKeyValueRow(LOCTEXT("KvBak", "Backup path"), FText::FromString(BackupPath.IsEmpty() ? TEXT("—") : BackupPath))]
			]
		]
		// Header-only compatibility section
		+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 10.f)
		[
			SNew(SBorder)
			.BorderImage(FLocalVaultStyle::Brush("LocalVault.Section"))
			.Padding(FMargin(10.f, 8.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
				[
					SNew(STextBlock).Text(LOCTEXT("SecCompat", "COMPATIBILITY (HEADER-ONLY)")).TextStyle(&FLocalVaultStyle::Text("Eyebrow"))
				]
				+ SVerticalBox::Slot().AutoHeight()[MakeKeyValueRow(LOCTEXT("KvCompatVerdict", "Verdict"), FLocalVaultStyle::CompatLabel(Asset.CompatStatus))]
				+ SVerticalBox::Slot().AutoHeight()[MakeKeyValueRow(LOCTEXT("KvMinEng", "Min engine"), FText::FromString(Asset.MinimumEngine.IsEmpty() ? TEXT("—") : Asset.MinimumEngine))]
				+ SVerticalBox::Slot().AutoHeight()[MakeKeyValueRow(LOCTEXT("KvPkgs", "Packages"), FText::FromString(FString::Printf(TEXT("%d (%d cooked, %d too new)"), Asset.PackageCount, Asset.CookedPackageCount, Asset.TooNewPackageCount)))]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 4.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Asset.CompatSummary.IsEmpty() ? TEXT("Click Check Compat to inspect .uasset/.umap headers without loading assets.") : Asset.CompatSummary))
					.TextStyle(&FLocalVaultStyle::Text("Muted"))
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
				[
					SNew(SVerticalBox)
					.Visibility(Asset.ScriptModules.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
					[
						SNew(STextBlock).Text(LOCTEXT("KvMods", "Referenced /Script/ modules")).TextStyle(&FLocalVaultStyle::Text("Muted"))
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						ModulesWrap
					]
				]
			]
		]
		// Tags & Collections editors
		+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 10.f)
		[
			BuildChipEditor(Asset, false)
		]
		+ SScrollBox::Slot()
		[
			BuildChipEditor(Asset, true)
		];
}

TSharedRef<SWidget> SLocalVaultBrowser::BuildMultiAssetDrawer(const TArray<FString>& Ids)
{
	const auto IsIdle = [this]() { return Subsystem.IsValid() && !Subsystem->IsOperationInProgress(); };

	return SNew(SScrollBox)
		+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 4.f)
		[
			SNew(STextBlock)
			.Text(FText::Format(LOCTEXT("MultiTitle", "{0} assets selected"), FText::AsNumber(Ids.Num())))
			.TextStyle(&FLocalVaultStyle::Text("Title"))
		]
		+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 10.f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("MultiSub", "Run batch backup, checksum verification, header compatibility checks, or metadata edits."))
			.TextStyle(&FLocalVaultStyle::Text("Muted"))
			.AutoWrapText(true)
		]
		+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 12.f)
		[
			SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6.f, 6.f))
			+ SWrapBox::Slot()
			[
				MakeIconButton("backup", LOCTEXT("BulkBackup", "Back Up Selected"), LOCTEXT("BulkBackupTip", "Back up all selected assets."),
					TAttribute<bool>::CreateLambda(IsIdle),
					FOnClicked::CreateLambda([this, Ids]() { if (Subsystem.IsValid()) { Subsystem->BackupAssets(Ids); } return FReply::Handled(); }))
			]
			+ SWrapBox::Slot()
			[
				MakeIconButton("verify", LOCTEXT("BulkVerify", "Verify Selected"), LOCTEXT("BulkVerifyTip", "Verify backups of all selected assets."),
					TAttribute<bool>::CreateLambda(IsIdle),
					FOnClicked::CreateLambda([this, Ids]() { if (Subsystem.IsValid()) { Subsystem->VerifyAssets(Ids); } return FReply::Handled(); }))
			]
			+ SWrapBox::Slot()
			[
				MakeIconButton("compat", LOCTEXT("BulkCompat", "Check Compat"), LOCTEXT("BulkCompatTip", "Inspect package headers for all selected assets."),
					TAttribute<bool>::CreateLambda(IsIdle),
					FOnClicked::CreateLambda([this, Ids]() { if (Subsystem.IsValid()) { Subsystem->CheckCompatibility(Ids); } return FReply::Handled(); }))
			]
			+ SWrapBox::Slot()
			[
				MakeIconButton("star", LOCTEXT("BulkWish", "Wishlist"), LOCTEXT("BulkWishTip", "Mark selected assets as wishlisted."),
					TAttribute<bool>::CreateLambda(IsIdle),
					FOnClicked::CreateLambda([this, Ids]()
					{
						if (Subsystem.IsValid()) { for (const FString& Id : Ids) { Subsystem->SetAssetWishlistState(Id, true); } }
						return FReply::Handled();
					}))
			]
			+ SWrapBox::Slot()
			[
				MakeIconButton("close", LOCTEXT("BulkUnwish", "Unwishlist"), LOCTEXT("BulkUnwishTip", "Clear wishlist flag on selected assets."),
					TAttribute<bool>::CreateLambda(IsIdle),
					FOnClicked::CreateLambda([this, Ids]()
					{
						if (Subsystem.IsValid()) { for (const FString& Id : Ids) { Subsystem->SetAssetWishlistState(Id, false); } }
						return FReply::Handled();
					}))
			]
		]
		+ SScrollBox::Slot()
		[
			SNew(SBorder)
			.BorderImage(FLocalVaultStyle::Brush("LocalVault.Section"))
			.Padding(FMargin(10.f, 8.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
				[
					SNew(STextBlock).Text(LOCTEXT("BulkMeta", "BATCH TAGS & COLLECTIONS")).TextStyle(&FLocalVaultStyle::Text("Eyebrow"))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
				[
					SNew(SEditableTextBox)
					.Text(FText::FromString(PendingTagText))
					.HintText(LOCTEXT("BulkMetaHint", "Tag or collection name"))
					.OnTextChanged_Lambda([this](const FText& NewText) { PendingTagText = NewText.ToString(); })
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6.f, 6.f))
					+ SWrapBox::Slot()
					[
						MakeIconButton("plus", LOCTEXT("BulkAddTag", "Add Tag"), FText::GetEmpty(), TAttribute<bool>::CreateLambda(IsIdle),
							FOnClicked::CreateLambda([this, Ids]()
							{
								if (Subsystem.IsValid()) { for (const FString& Id : Ids) { Subsystem->AddCustomTagToAsset(Id, PendingTagText); } }
								return FReply::Handled();
							}))
					]
					+ SWrapBox::Slot()
					[
						MakeIconButton("close", LOCTEXT("BulkRemTag", "Remove Tag"), FText::GetEmpty(), TAttribute<bool>::CreateLambda(IsIdle),
							FOnClicked::CreateLambda([this, Ids]()
							{
								if (Subsystem.IsValid()) { for (const FString& Id : Ids) { Subsystem->RemoveCustomTagFromAsset(Id, PendingTagText); } }
								return FReply::Handled();
							}))
					]
					+ SWrapBox::Slot()
					[
						MakeIconButton("plus", LOCTEXT("BulkAddCol", "Add Collection"), FText::GetEmpty(), TAttribute<bool>::CreateLambda(IsIdle),
							FOnClicked::CreateLambda([this, Ids]()
							{
								if (Subsystem.IsValid()) { for (const FString& Id : Ids) { Subsystem->AddAssetToCollection(Id, PendingTagText); } }
								return FReply::Handled();
							}))
					]
					+ SWrapBox::Slot()
					[
						MakeIconButton("close", LOCTEXT("BulkRemCol", "Remove Collection"), FText::GetEmpty(), TAttribute<bool>::CreateLambda(IsIdle),
							FOnClicked::CreateLambda([this, Ids]()
							{
								if (Subsystem.IsValid()) { for (const FString& Id : Ids) { Subsystem->RemoveAssetFromCollection(Id, PendingTagText); } }
								return FReply::Handled();
							}))
					]
				]
			]
		];
}

TSharedRef<SWidget> SLocalVaultBrowser::BuildChipEditor(const FLocalVaultAssetInfo& Asset, bool bCollections)
{
	const FString AssetId = Asset.AssetId;
	const TArray<FString>& Values = bCollections ? Asset.Collections : Asset.CustomTags;
	const auto IsIdle = [this]() { return Subsystem.IsValid() && !Subsystem->IsOperationInProgress(); };

	TSharedRef<SWrapBox> Chips = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4.f, 4.f));
	for (const FString& Value : Values)
	{
		Chips->AddSlot()
		[
			SNew(SBorder)
			.BorderImage(FLocalVaultStyle::Brush("LocalVault.Chip"))
			.Padding(FMargin(7.f, 2.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 4.f, 0.f)
				[
					SNew(STextBlock).Text(FText::FromString(Value)).TextStyle(&FLocalVaultStyle::Text("Small"))
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "NoBorder")
					.ContentPadding(0.f)
					.IsEnabled_Lambda(IsIdle)
					.OnClicked_Lambda([this, AssetId, Value, bCollections]()
					{
						if (Subsystem.IsValid())
						{
							if (bCollections) { Subsystem->RemoveAssetFromCollection(AssetId, Value); }
							else { Subsystem->RemoveCustomTagFromAsset(AssetId, Value); }
						}
						return FReply::Handled();
					})
					[
						SNew(SImage)
						.Image(FLocalVaultStyle::Icon("close"))
						.DesiredSizeOverride(FVector2D(10.f, 10.f))
						.ColorAndOpacity(FLocalVaultStyle::Muted())
					]
				]
			]
		];
	}

	return SNew(SBorder)
		.BorderImage(FLocalVaultStyle::Brush("LocalVault.Section"))
		.Padding(FMargin(10.f, 8.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(STextBlock)
				.Text(bCollections ? LOCTEXT("SecCols", "COLLECTIONS") : LOCTEXT("SecTags", "TAGS"))
				.TextStyle(&FLocalVaultStyle::Text("Eyebrow"))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Values.IsEmpty() ? 0.f : 6.f)
			[
				Chips
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 6.f, 0.f)
				[
					SNew(SEditableTextBox)
					.Text(FText::FromString(bCollections ? PendingCollectionText : PendingTagText))
					.HintText(bCollections ? LOCTEXT("AddColHint", "Add collection...") : LOCTEXT("AddTagHint", "Add tag..."))
					.OnTextChanged_Lambda([this, bCollections](const FText& NewText)
					{
						if (bCollections) { PendingCollectionText = NewText.ToString(); }
						else { PendingTagText = NewText.ToString(); }
					})
					.OnTextCommitted_Lambda([this, AssetId, bCollections](const FText& Text, ETextCommit::Type CommitType)
					{
						if (CommitType == ETextCommit::OnEnter && Subsystem.IsValid())
						{
							const FString Value = Text.ToString();
							if (bCollections)
							{
								PendingCollectionText.Empty();
								Subsystem->AddAssetToCollection(AssetId, Value);
							}
							else
							{
								PendingTagText.Empty();
								Subsystem->AddCustomTagToAsset(AssetId, Value);
							}
						}
					})
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					MakeIconButton("plus", LOCTEXT("AddBtn", "Add"), FText::GetEmpty(), TAttribute<bool>::CreateLambda(IsIdle),
						FOnClicked::CreateLambda([this, AssetId, bCollections]()
						{
							if (Subsystem.IsValid())
							{
								if (bCollections)
								{
									const FString Value = PendingCollectionText;
									PendingCollectionText.Empty();
									Subsystem->AddAssetToCollection(AssetId, Value);
								}
								else
								{
									const FString Value = PendingTagText;
									PendingTagText.Empty();
									Subsystem->AddCustomTagToAsset(AssetId, Value);
								}
							}
							return FReply::Handled();
						}))
				]
			]
		];
}

void SLocalVaultBrowser::RefreshAll()
{
	AllAssets.Reset();
	if (Subsystem.IsValid())
	{
		AllAssets = Subsystem->GetAllTrackedAssets();
	}

	CountTotal = AllAssets.Num();
	CountLocal = 0;
	CountVaulted = 0;
	CountNotBackedUp = 0;
	CountToVerify = 0;
	CountIncompatible = 0;
	CountWishlist = 0;

	for (const FLocalVaultAssetInfo& Asset : AllAssets)
	{
		if (Asset.bIsDownloaded) { ++CountLocal; }
		if (!Asset.BackupPath.IsEmpty())
		{
			++CountVaulted;
			if (!Asset.bBackupVerified) { ++CountToVerify; }
		}
		else
		{
			++CountNotBackedUp;
		}
		if (Asset.CompatStatus == ELocalVaultCompatStatus::Incompatible) { ++CountIncompatible; }
		if (Asset.bIsWishlisted) { ++CountWishlist; }
	}

	if (!ActiveCollection.IsEmpty() && Subsystem.IsValid() && !Subsystem->GetAllCollections().Contains(ActiveCollection))
	{
		ActiveCollection.Empty();
	}
	if (!ActiveTag.IsEmpty() && Subsystem.IsValid() && !Subsystem->GetAllUniqueTags().Contains(ActiveTag))
	{
		ActiveTag.Empty();
	}

	RebuildRail();
	RebuildChips();
	RefreshAssets();
}

void SLocalVaultBrowser::RefreshAssets()
{
	const TArray<FString> PreviousSelection = SelectedAssetIds;
	FilteredAssets.Reset();

	for (const FLocalVaultAssetInfo& Asset : AllAssets)
	{
		if (!SearchText.IsEmpty())
		{
			const FString Haystack = Asset.Title + TEXT(" ") + Asset.Author + TEXT(" ") + Asset.AssetId + TEXT(" ")
				+ Asset.Source + TEXT(" ") + Asset.MinimumEngine + TEXT(" ")
				+ FString::Join(Asset.CustomTags, TEXT(" ")) + TEXT(" ") + FString::Join(Asset.Collections, TEXT(" "));
			if (!Haystack.Contains(SearchText))
			{
				continue;
			}
		}

		if (ActiveSmartFilter == ESmartFilter::LocalPayload && !Asset.bIsDownloaded) { continue; }
		if (ActiveSmartFilter == ESmartFilter::InVault && Asset.BackupPath.IsEmpty()) { continue; }
		if (ActiveSmartFilter == ESmartFilter::NotBackedUp && !Asset.BackupPath.IsEmpty()) { continue; }
		if (ActiveSmartFilter == ESmartFilter::NeedsVerification && (Asset.BackupPath.IsEmpty() || Asset.bBackupVerified)) { continue; }
		if (ActiveSmartFilter == ESmartFilter::Incompatible && Asset.CompatStatus != ELocalVaultCompatStatus::Incompatible) { continue; }
		if (ActiveSmartFilter == ESmartFilter::Wishlist && !Asset.bIsWishlisted) { continue; }
		if (!ActiveCollection.IsEmpty() && !Asset.Collections.Contains(ActiveCollection)) { continue; }
		if (!ActiveTag.IsEmpty() && !Asset.CustomTags.Contains(ActiveTag)) { continue; }

		FilteredAssets.Add(MakeShared<FLocalVaultAssetInfo>(Asset));
	}

	FilteredAssets.Sort([this](const FAssetItem& A, const FAssetItem& B)
	{
		int32 Cmp = 0;
		switch (SortKey)
		{
		case ESortKey::Title:
			Cmp = A->Title.Compare(B->Title, ESearchCase::IgnoreCase);
			break;
		case ESortKey::Size:
			Cmp = PreferredSize(*A) < PreferredSize(*B) ? -1 : (PreferredSize(*A) > PreferredSize(*B) ? 1 : 0);
			break;
		case ESortKey::Engine:
			Cmp = LocalVaultEngineVersions::Compare(A->MinimumEngine, B->MinimumEngine);
			break;
		case ESortKey::Status:
			Cmp = VaultStateText(*A).Compare(VaultStateText(*B), ESearchCase::IgnoreCase);
			break;
		}
		if (Cmp == 0)
		{
			Cmp = A->Title.Compare(B->Title, ESearchCase::IgnoreCase);
		}
		return bSortDescending ? (Cmp > 0) : (Cmp < 0);
	});

	bSyncingSelection = true;
	if (TileView.IsValid())
	{
		TileView->ClearSelection();
		TileView->RequestListRefresh();
	}
	if (ListView.IsValid())
	{
		ListView->ClearSelection();
		ListView->RequestListRefresh();
	}

	SelectedAssetIds.Reset();
	for (const FAssetItem& Item : FilteredAssets)
	{
		if (PreviousSelection.Contains(Item->AssetId))
		{
			SelectedAssetIds.Add(Item->AssetId);
			if (TileView.IsValid()) { TileView->SetItemSelection(Item, true); }
			if (ListView.IsValid()) { ListView->SetItemSelection(Item, true); }
		}
	}
	bSyncingSelection = false;

	RebuildDrawer();
}

void SLocalVaultBrowser::SyncSelectionFromView(bool bFromTiles)
{
	if (bSyncingSelection)
	{
		return;
	}

	bSyncingSelection = true;
	SelectedAssetIds.Reset();
	const TArray<FAssetItem> Chosen = bFromTiles
		? (TileView.IsValid() ? TileView->GetSelectedItems() : TArray<FAssetItem>())
		: (ListView.IsValid() ? ListView->GetSelectedItems() : TArray<FAssetItem>());

	for (const FAssetItem& Item : Chosen)
	{
		if (Item.IsValid())
		{
			SelectedAssetIds.AddUnique(Item->AssetId);
		}
	}

	if (bFromTiles && ListView.IsValid())
	{
		ListView->ClearSelection();
		for (const FAssetItem& Item : Chosen) { ListView->SetItemSelection(Item, true); }
	}
	else if (!bFromTiles && TileView.IsValid())
	{
		TileView->ClearSelection();
		for (const FAssetItem& Item : Chosen) { TileView->SetItemSelection(Item, true); }
	}
	bSyncingSelection = false;

	RebuildDrawer();
}

TArray<FString> SLocalVaultBrowser::GetSelectedIds() const
{
	return SelectedAssetIds;
}

const FLocalVaultAssetInfo* SLocalVaultBrowser::FindTrackedAsset(const FString& AssetId) const
{
	return AllAssets.FindByPredicate([&AssetId](const FLocalVaultAssetInfo& Asset)
	{
		return Asset.AssetId == AssetId;
	});
}

void SLocalVaultBrowser::SetSmartFilter(ESmartFilter NewFilter)
{
	ActiveSmartFilter = NewFilter;
	ActiveCollection.Empty();
	ActiveTag.Empty();
	RefreshAll();
}

void SLocalVaultBrowser::SetCollectionFilter(const FString& NewCollection)
{
	ActiveCollection = (ActiveCollection == NewCollection) ? FString() : NewCollection;
	RefreshAll();
}

void SLocalVaultBrowser::SetTagFilter(const FString& NewTag)
{
	ActiveTag = (ActiveTag == NewTag) ? FString() : NewTag;
	RefreshAll();
}

void SLocalVaultBrowser::OpenImportFolderDialog()
{
	if (!Subsystem.IsValid())
	{
		return;
	}
	IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
	if (!DesktopPlatform)
	{
		return;
	}

	FString ChosenFolder;
	const void* ParentWindow = FSlateApplication::Get().FindBestParentWindowHandleForDialogs(AsShared());
	if (DesktopPlatform->OpenDirectoryDialog(ParentWindow, TEXT("Select Local Asset Pack Folder"), FPaths::ProjectDir(), ChosenFolder))
	{
		Subsystem->ImportLocalFolder(ChosenFolder);
	}
}

void SLocalVaultBrowser::OpenPreferences()
{
	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
	{
		SettingsModule->ShowViewer(TEXT("Project"), TEXT("Plugins"), TEXT("LocalVaultSettings"));
	}
}

void SLocalVaultBrowser::OpenFolderPath(const FString& Path) const
{
	if (Path.IsEmpty())
	{
		return;
	}
	const FString Folder = IFileManager::Get().DirectoryExists(*Path) ? Path : FPaths::GetPath(Path);
	if (!Folder.IsEmpty() && IFileManager::Get().DirectoryExists(*Folder))
	{
		FPlatformProcess::ExploreFolder(*Folder);
	}
}

int64 SLocalVaultBrowser::PreferredSize(const FLocalVaultAssetInfo& Asset)
{
	return Asset.BackupSizeBytes > 0 ? Asset.BackupSizeBytes : Asset.LocalSizeBytes;
}

FText SLocalVaultBrowser::SmartFilterLabel(ESmartFilter Filter)
{
	switch (Filter)
	{
	case ESmartFilter::All:               return LOCTEXT("FiltAll", "All assets");
	case ESmartFilter::LocalPayload:      return LOCTEXT("FiltLocal", "Local payload");
	case ESmartFilter::InVault:           return LOCTEXT("FiltVault", "In vault");
	case ESmartFilter::NotBackedUp:       return LOCTEXT("FiltNoBak", "Not backed up");
	case ESmartFilter::NeedsVerification: return LOCTEXT("FiltVerify", "Needs verification");
	case ESmartFilter::Incompatible:      return LOCTEXT("FiltIncompat", "Incompatible");
	case ESmartFilter::Wishlist:          return LOCTEXT("FiltWish", "Wishlist");
	default:                              return LOCTEXT("FiltFallback", "All assets");
	}
}

FText SLocalVaultBrowser::SortKeyLabel(ESortKey Key)
{
	switch (Key)
	{
	case ESortKey::Title:  return LOCTEXT("SortTitle", "Title");
	case ESortKey::Size:   return LOCTEXT("SortSize", "Size");
	case ESortKey::Engine: return LOCTEXT("SortEngine", "Engine");
	case ESortKey::Status: return LOCTEXT("SortStatus", "Status");
	default:               return LOCTEXT("SortFallback", "Title");
	}
}

#undef LOCTEXT_NAMESPACE
