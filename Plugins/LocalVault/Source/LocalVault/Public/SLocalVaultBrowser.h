// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT
#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "LocalVaultSubsystem.h"

class SLocalVaultBrowser : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLocalVaultBrowser) {} SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	virtual ~SLocalVaultBrowser() override;
private:
	TSharedRef<ITableRow> GenerateAssetRow(TSharedPtr<FLocalVaultAssetInfo> Item, const TSharedRef<STableViewBase>& Owner);
	TSharedRef<ITableRow> GenerateFilterRow(TSharedPtr<FString> Item, const TSharedRef<STableViewBase>& Owner);
	TSharedRef<SWidget> ActionButton(const FString& Label, int32 Action);
	FReply RunAction(int32 Action);
	void Refresh();
	void RefreshAssets();
	TArray<FString> SelectedIds() const;
	TWeakObjectPtr<ULocalVaultSubsystem> Subsystem;
	FDelegateHandle UpdatedHandle;
	TArray<TSharedPtr<FLocalVaultAssetInfo>> Assets;
	TArray<TSharedPtr<FString>> Filters;
	TSharedPtr<SListView<TSharedPtr<FLocalVaultAssetInfo>>> AssetList;
	TSharedPtr<SListView<TSharedPtr<FString>>> FilterList;
	TSharedPtr<class SEditableTextBox> MetadataText;
	FString Search;
	FString Filter = TEXT("All assets");
};
