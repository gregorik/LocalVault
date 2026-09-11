// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT
#include "SLocalVaultBrowser.h"
#include "Editor.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Paths.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Text/STextBlock.h"

void SLocalVaultBrowser::Construct(const FArguments&)
{
	if (GEditor) { Subsystem = GEditor->GetEditorSubsystem<ULocalVaultSubsystem>(); }
	ChildSlot
	[
		SNew(SBorder).Padding(12)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("LOCALVAULT CORE  /  0.1")))
				.Font(FAppStyle::GetFontStyle("BoldFont"))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
			[
				SNew(SSearchBox).HintText(FText::FromString(TEXT("Search title, publisher, asset ID, tags, or collections")))
				.OnTextChanged_Lambda([this](const FText& Text) { Search = Text.ToString(); RefreshAssets(); })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
			[
				SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6, 6))
				+ SWrapBox::Slot()[ActionButton(TEXT("Scan local cache"), 0)]
				+ SWrapBox::Slot()[ActionButton(TEXT("Back up selected"), 1)]
				+ SWrapBox::Slot()[ActionButton(TEXT("Verify selected"), 2)]
				+ SWrapBox::Slot()[ActionButton(TEXT("Cancel"), 3)]
				+ SWrapBox::Slot()[ActionButton(TEXT("Open vault folder"), 4)]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
			[
				SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6, 6))
				+ SWrapBox::Slot()
				[
					SAssignNew(MetadataText, SEditableTextBox).MinDesiredWidth(180)
					.HintText(FText::FromString(TEXT("Tag or collection name")))
				]
				+ SWrapBox::Slot()[ActionButton(TEXT("Add tag"), 5)]
				+ SWrapBox::Slot()[ActionButton(TEXT("Remove tag"), 6)]
				+ SWrapBox::Slot()[ActionButton(TEXT("Add to collection"), 7)]
				+ SWrapBox::Slot()[ActionButton(TEXT("Remove from collection"), 8)]
				+ SWrapBox::Slot()[ActionButton(TEXT("Wishlist"), 9)]
				+ SWrapBox::Slot()[ActionButton(TEXT("Unwishlist"), 10)]
			]
			+ SVerticalBox::Slot().FillHeight(1)
			[
				SNew(SSplitter)
				+ SSplitter::Slot().Value(0.22f)
				[
					SAssignNew(FilterList, SListView<TSharedPtr<FString>>).ListItemsSource(&Filters)
					.OnGenerateRow(this, &SLocalVaultBrowser::GenerateFilterRow)
					.OnSelectionChanged_Lambda([this](TSharedPtr<FString> Item, ESelectInfo::Type)
					{
						if (Item) { Filter = *Item; RefreshAssets(); }
					})
					.SelectionMode(ESelectionMode::Single)
				]
				+ SSplitter::Slot().Value(0.78f)
				[
					SAssignNew(AssetList, SListView<TSharedPtr<FLocalVaultAssetInfo>>).ListItemsSource(&Assets)
					.OnGenerateRow(this, &SLocalVaultBrowser::GenerateAssetRow)
					.SelectionMode(ESelectionMode::Multi).ClearSelectionOnClick(false)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
			[
				SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]
				{
					return Subsystem.IsValid() ? Subsystem->GetStatusText() : FText::FromString(TEXT("Editor subsystem unavailable."));
				})
			]
		]
	];
	if (Subsystem.IsValid()) { UpdatedHandle = Subsystem->OnVaultUpdated.AddSP(this, &SLocalVaultBrowser::Refresh); }
	Refresh();
}

SLocalVaultBrowser::~SLocalVaultBrowser()
{
	if (Subsystem.IsValid()) { Subsystem->OnVaultUpdated.Remove(UpdatedHandle); }
}

TSharedRef<SWidget> SLocalVaultBrowser::ActionButton(const FString& Label, int32 Action)
{
	return SNew(SButton).Text(FText::FromString(Label))
		.IsEnabled_Lambda([this, Action]
		{
			if (!Subsystem.IsValid()) { return false; }
			if (Action == 3) { return Subsystem->IsOperationInProgress(); }
			if (Action == 4) { return true; }
			return !Subsystem->IsOperationInProgress() && (Action == 0 || !SelectedIds().IsEmpty());
		})
		.OnClicked_Lambda([this, Action] { return RunAction(Action); });
}

TArray<FString> SLocalVaultBrowser::SelectedIds() const
{
	TArray<FString> Result;
	if (AssetList) { for (const auto& Item : AssetList->GetSelectedItems()) { if (Item) { Result.Add(Item->AssetId); } } }
	return Result;
}

FReply SLocalVaultBrowser::RunAction(int32 Action)
{
	if (!Subsystem.IsValid()) { return FReply::Handled(); }
	const TArray<FString> Ids = SelectedIds(); // broadcasts may rebuild the view during this batch
	const FString Value = MetadataText->GetText().ToString();
	switch (Action)
	{
	case 0: Subsystem->RefreshOwnedAssets(); break;
	case 1: Subsystem->BackupAssets(Ids); break;
	case 2: Subsystem->VerifyAssets(Ids); break;
	case 3: Subsystem->CancelOperation(); break;
	case 4:
		if (IFileManager::Get().DirectoryExists(*Subsystem->GetStorageRoot())) { FPlatformProcess::ExploreFolder(*Subsystem->GetStorageRoot()); }
		break;
	default:
		for (const auto& Id : Ids)
		{
			switch (Action)
			{
			case 5: Subsystem->AddCustomTagToAsset(Id, Value); break;
			case 6: Subsystem->RemoveCustomTagFromAsset(Id, Value); break;
			case 7: Subsystem->AddAssetToCollection(Id, Value); break;
			case 8: Subsystem->RemoveAssetFromCollection(Id, Value); break;
			case 9: Subsystem->SetAssetWishlistState(Id, true); break;
			case 10: Subsystem->SetAssetWishlistState(Id, false); break;
			}
		}
	}
	return FReply::Handled();
}

TSharedRef<ITableRow> SLocalVaultBrowser::GenerateAssetRow(TSharedPtr<FLocalVaultAssetInfo> Item, const TSharedRef<STableViewBase>& Owner)
{
	const FString State = Item->bBackupVerified ? TEXT("Verified this session") :
		(!Item->BackupPath.IsEmpty() ? TEXT("Backup needs verification") : (Item->bIsDownloaded ? TEXT("Local only") : TEXT("Source missing")));
	const auto FolderButton = [](const FString& Label, const FString& Path) -> TSharedRef<SWidget>
	{
		return SNew(SButton).Text(FText::FromString(Label)).IsEnabled(!Path.IsEmpty())
			.OnClicked_Lambda([Path]
			{
				const FString Folder = IFileManager::Get().DirectoryExists(*Path) ? Path : FPaths::GetPath(Path);
				if (!Folder.IsEmpty() && IFileManager::Get().DirectoryExists(*Folder)) { FPlatformProcess::ExploreFolder(*Folder); }
				return FReply::Handled();
			});
	};
	return SNew(STableRow<TSharedPtr<FLocalVaultAssetInfo>>, Owner).Padding(8)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Text(FText::FromString((Item->bIsWishlisted ? TEXT("[Wishlist] ") : TEXT("")) + Item->Title))
			.Font(FAppStyle::GetFontStyle("BoldFont"))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 3)
		[
			SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(State + TEXT("  |  ") + Item->Author))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(
				TEXT("Tags: ") + FString::Join(Item->CustomTags, TEXT(", ")) +
				TEXT("    Collections: ") + FString::Join(Item->Collections, TEXT(", "))))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[FolderButton(TEXT("Source folder"), Item->LocalPath)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0)[FolderButton(TEXT("Backup folder"), Item->BackupPath)]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).ColorAndOpacity(FLinearColor(1.f, 0.45f, 0.2f))
			.Text(FText::FromString(Item->LastOperationError))
		]
	];
}

TSharedRef<ITableRow> SLocalVaultBrowser::GenerateFilterRow(TSharedPtr<FString> Item, const TSharedRef<STableViewBase>& Owner)
{
	return SNew(STableRow<TSharedPtr<FString>>, Owner).Padding(6)[SNew(STextBlock).Text(FText::FromString(*Item))];
}

void SLocalVaultBrowser::Refresh()
{
	Filters.Reset();
	for (const TCHAR* Name : {TEXT("All assets"), TEXT("Local payload"), TEXT("Backed up"), TEXT("Needs verification"), TEXT("Wishlist")})
	{ Filters.Add(MakeShared<FString>(Name)); }
	if (Subsystem.IsValid())
	{
		for (const auto& AssetTag : Subsystem->GetAllUniqueTags()) { Filters.Add(MakeShared<FString>(TEXT("Tag: ") + AssetTag)); }
		for (const auto& Name : Subsystem->GetAllCollections()) { Filters.Add(MakeShared<FString>(TEXT("Collection: ") + Name)); }
	}
	if (!Filters.ContainsByPredicate([this](const auto& Item) { return *Item == Filter; })) { Filter = TEXT("All assets"); }
	FilterList->RequestListRefresh();
	for (const auto& Item : Filters) { if (*Item == Filter) { FilterList->SetSelection(Item); break; } }
	RefreshAssets();
}

void SLocalVaultBrowser::RefreshAssets()
{
	const TArray<FString> Selection = SelectedIds();
	Assets.Reset();
	if (Subsystem.IsValid())
	{
		for (const auto& Asset : Subsystem->GetAllTrackedAssets())
		{
			const FString Haystack = Asset.Title + TEXT(" ") + Asset.Author + TEXT(" ") + Asset.AssetId +
				TEXT(" ") + FString::Join(Asset.CustomTags, TEXT(" ")) + TEXT(" ") + FString::Join(Asset.Collections, TEXT(" "));
			if (!Search.IsEmpty() && !Haystack.Contains(Search)) { continue; }
			if (Filter == TEXT("Local payload") && !Asset.bIsDownloaded) { continue; }
			if (Filter == TEXT("Backed up") && Asset.BackupPath.IsEmpty()) { continue; }
			if (Filter == TEXT("Needs verification") && (Asset.BackupPath.IsEmpty() || Asset.bBackupVerified)) { continue; }
			if (Filter == TEXT("Wishlist") && !Asset.bIsWishlisted) { continue; }
			if (Filter.StartsWith(TEXT("Tag: ")) && !Asset.CustomTags.Contains(Filter.Mid(5))) { continue; }
			if (Filter.StartsWith(TEXT("Collection: ")) && !Asset.Collections.Contains(Filter.Mid(12))) { continue; }
			Assets.Add(MakeShared<FLocalVaultAssetInfo>(Asset));
		}
	}
	AssetList->ClearSelection();
	AssetList->RequestListRefresh();
	for (const auto& Item : Assets) { if (Selection.Contains(Item->AssetId)) { AssetList->SetItemSelection(Item, true); } }
}
