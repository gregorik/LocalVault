// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "LocalVaultSubsystem.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Views/STileView.h"

class SBox;
class SHorizontalBox;
class SSearchBox;
class SVerticalBox;
class SWidgetSwitcher;

/** Modern 1.0-inspired offline browser for LocalVault Core 0.2. */
class SLocalVaultBrowser : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLocalVaultBrowser) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SLocalVaultBrowser() override;
	virtual FReply OnPreviewKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	enum class ESmartFilter : uint8
	{
		All,
		LocalPayload,
		InVault,
		NotBackedUp,
		NeedsVerification,
		Incompatible,
		Wishlist
	};

	enum class ESortKey : uint8
	{
		Title,
		Size,
		Engine,
		Status
	};

	using FAssetItem = TSharedPtr<FLocalVaultAssetInfo>;

	TSharedRef<SWidget> BuildHeader();
	TSharedRef<SWidget> BuildLeftRail();
	TSharedRef<SWidget> BuildLibraryCanvas();
	TSharedRef<SWidget> BuildKpiStrip();
	TSharedRef<SWidget> BuildKpiCard(FName IconName, const FText& Label, TFunction<int32()> ValueFn, ESmartFilter TargetFilter, TFunction<FSlateColor()> TintFn);
	TSharedRef<SWidget> BuildToolbar();
	TSharedRef<SWidget> BuildStatusBar();

	TSharedRef<ITableRow> GenerateTile(FAssetItem Item, const TSharedRef<STableViewBase>& Owner);
	TSharedRef<ITableRow> GenerateRow(FAssetItem Item, const TSharedRef<STableViewBase>& Owner);

	void RebuildRail();
	void RebuildChips();
	void RebuildDrawer();
	TSharedRef<SWidget> BuildSingleAssetDrawer(const FLocalVaultAssetInfo& Asset);
	TSharedRef<SWidget> BuildMultiAssetDrawer(const TArray<FString>& Ids);
	TSharedRef<SWidget> BuildChipEditor(const FLocalVaultAssetInfo& Asset, bool bCollections);

	void RefreshAll();
	void RefreshAssets();
	void SyncSelectionFromView(bool bFromTiles);
	TArray<FString> GetSelectedIds() const;
	const FLocalVaultAssetInfo* FindTrackedAsset(const FString& AssetId) const;

	void SetSmartFilter(ESmartFilter NewFilter);
	void SetCollectionFilter(const FString& NewCollection);
	void SetTagFilter(const FString& NewTag);
	void OpenImportFolderDialog();
	void OpenPreferences();
	void OpenFolderPath(const FString& Path) const;

	static int64 PreferredSize(const FLocalVaultAssetInfo& Asset);
	static FText SmartFilterLabel(ESmartFilter Filter);
	static FText SortKeyLabel(ESortKey Key);

	TWeakObjectPtr<ULocalVaultSubsystem> Subsystem;
	FDelegateHandle UpdatedHandle;

	TArray<FLocalVaultAssetInfo> AllAssets;
	TArray<FAssetItem> FilteredAssets;
	TArray<FString> SelectedAssetIds;

	FString SearchText;
	ESmartFilter ActiveSmartFilter = ESmartFilter::All;
	FString ActiveCollection;
	FString ActiveTag;
	ESortKey SortKey = ESortKey::Title;
	bool bSortDescending = false;
	bool bGridView = true;
	bool bSyncingSelection = false;

	FString PendingTagText;
	FString PendingCollectionText;

	int32 CountTotal = 0;
	int32 CountLocal = 0;
	int32 CountVaulted = 0;
	int32 CountNotBackedUp = 0;
	int32 CountToVerify = 0;
	int32 CountIncompatible = 0;
	int32 CountWishlist = 0;

	TSharedPtr<SSearchBox> SearchBox;
	TSharedPtr<SVerticalBox> RailStatusBox;
	TSharedPtr<SVerticalBox> RailCollectionBox;
	TSharedPtr<SVerticalBox> RailTagBox;
	TSharedPtr<SHorizontalBox> ActiveChipsBox;
	TSharedPtr<SWidgetSwitcher> ViewSwitcher;
	TSharedPtr<STileView<FAssetItem>> TileView;
	TSharedPtr<SListView<FAssetItem>> ListView;
	TSharedPtr<SBox> DrawerBox;
};
