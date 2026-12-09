// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Async/Future.h"
#include "Containers/Ticker.h"
#include "EditorSubsystem.h"
#include "LocalVaultSubsystem.generated.h"

UENUM(BlueprintType)
enum class ELocalVaultCompatStatus : uint8
{
	Unknown,
	Compatible,
	Warnings,
	Incompatible
};

USTRUCT(BlueprintType)
struct LOCALVAULT_API FLocalVaultAssetInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	FString AssetId;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	FString Title;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	FString Author;

	/** Origin label, e.g. "Fab Cache" or "Local Folder". */
	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	FString Source;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	FString LocalPath;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	TArray<FString> CustomTags;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	FString EngineVersionCompatibility;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	bool bIsDownloaded = false;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	TArray<FString> Collections;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	bool bIsWishlisted = false;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	FString BackupPath;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	FString BackupManifestPath;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	bool bBackupVerified = false;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	int64 LocalSizeBytes = 0;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	int64 BackupSizeBytes = 0;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	int64 LastBackupTicks = 0;

	/** Header-only compatibility verdict against the running Unreal Engine. */
	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	ELocalVaultCompatStatus CompatStatus = ELocalVaultCompatStatus::Unknown;

	/** Lowest supported engine (UE 5.5-5.9) that can open every inspected package header. */
	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	FString MinimumEngine;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	int32 PackageCount = 0;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	int32 CookedPackageCount = 0;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	int32 TooNewPackageCount = 0;

	/** Unique /Script/<Module> references read from package name tables. */
	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	TArray<FString> ScriptModules;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	FString CompatSummary;

	UPROPERTY(BlueprintReadOnly, Category="LocalVault")
	FString LastOperationError;
};

/** Offline catalog, checksum-verified backups, and header-only compatibility checks. No network requests or account tokens. */
UCLASS()
class LOCALVAULT_API ULocalVaultSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	FSimpleMulticastDelegate OnVaultUpdated;

	/** Scans the local Fab cache only; never contacts Epic or reads account tokens. */
	UFUNCTION(BlueprintCallable, Category="LocalVault")
	void RefreshOwnedAssets();

	/** Registers an existing local asset folder (e.g. Gumroad, itch.io, or studio pack) in the offline catalog. */
	UFUNCTION(BlueprintCallable, Category="LocalVault")
	bool ImportLocalFolder(const FString& FolderPath, const FString& OptionalTitle = TEXT(""));

	/** Removes an entry from the catalog index only; never deletes source or backup files on disk. */
	UFUNCTION(BlueprintCallable, Category="LocalVault")
	bool RemoveTrackedAsset(const FString& InAssetId);

	UFUNCTION(BlueprintCallable, Category="LocalVault")
	void AddCustomTagToAsset(const FString& InAssetId, const FString& InTag);

	UFUNCTION(BlueprintCallable, Category="LocalVault")
	void RemoveCustomTagFromAsset(const FString& InAssetId, const FString& InTag);

	UFUNCTION(BlueprintCallable, Category="LocalVault")
	void AddAssetToCollection(const FString& InAssetId, const FString& InCollection);

	UFUNCTION(BlueprintCallable, Category="LocalVault")
	void RemoveAssetFromCollection(const FString& InAssetId, const FString& InCollection);

	UFUNCTION(BlueprintCallable, Category="LocalVault")
	void SetAssetWishlistState(const FString& InAssetId, bool bWishlisted);

	UFUNCTION(BlueprintCallable, Category="LocalVault")
	TArray<FLocalVaultAssetInfo> GetAllTrackedAssets() const;

	UFUNCTION(BlueprintCallable, Category="LocalVault")
	TArray<FString> GetAllUniqueTags() const;

	UFUNCTION(BlueprintCallable, Category="LocalVault")
	TArray<FString> GetAllCollections() const;

	UFUNCTION(BlueprintCallable, Category="LocalVault")
	void BackupAssets(const TArray<FString>& AssetIds);

	UFUNCTION(BlueprintCallable, Category="LocalVault")
	void VerifyAssets(const TArray<FString>& AssetIds);

	/** Inspects .uasset/.umap headers on disk without loading UObjects to report UE 5.5-5.9 compatibility. */
	UFUNCTION(BlueprintCallable, Category="LocalVault")
	void CheckCompatibility(const TArray<FString>& AssetIds);

	UFUNCTION(BlueprintPure, Category="LocalVault")
	bool IsOperationInProgress() const { return Work.IsValid(); }

	UFUNCTION(BlueprintCallable, Category="LocalVault")
	void CancelOperation();

	FText GetStatusText() const { return StatusText; }
	FString GetStorageRoot() const;
	FString GetVaultFreeSpaceText() const;
	bool IsDatabaseWritable() const { return bDatabaseWritable; }

private:
	enum class EOperationKind : uint8
	{
		Backup,
		Verify,
		Compat
	};

	void LoadLocalDatabase();
	bool SaveLocalDatabase();
	void MetadataChanged();
	void StartOperation(const TArray<FString>& AssetIds, EOperationKind Kind);
	bool TickOperation(float DeltaTime);

	TMap<FString, FLocalVaultAssetInfo> LocalAssetDatabase;
	TFuture<TArray<FLocalVaultAssetInfo>> Work;
	TSharedPtr<TAtomic<bool>, ESPMode::ThreadSafe> CancelToken;
	FTSTicker::FDelegateHandle WorkTicker;
	FText StatusText;
	FString LoadedStorageRoot;
	bool bDatabaseWritable = true;
};
