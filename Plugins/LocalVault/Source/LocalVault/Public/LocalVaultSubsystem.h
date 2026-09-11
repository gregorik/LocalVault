// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT
#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "Containers/Ticker.h"
#include "EditorSubsystem.h"
#include "LocalVaultSubsystem.generated.h"

USTRUCT(BlueprintType)
struct LOCALVAULT_API FLocalVaultAssetInfo
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly, Category="LocalVault") FString AssetId;
	UPROPERTY(BlueprintReadOnly, Category="LocalVault") FString Title;
	UPROPERTY(BlueprintReadOnly, Category="LocalVault") FString Author;
	UPROPERTY(BlueprintReadOnly, Category="LocalVault") FString LocalPath;
	UPROPERTY(BlueprintReadOnly, Category="LocalVault") TArray<FString> CustomTags;
	UPROPERTY(BlueprintReadOnly, Category="LocalVault") FString EngineVersionCompatibility;
	UPROPERTY(BlueprintReadOnly, Category="LocalVault") bool bIsDownloaded = false;
	UPROPERTY(BlueprintReadOnly, Category="LocalVault") TArray<FString> Collections;
	UPROPERTY(BlueprintReadOnly, Category="LocalVault") bool bIsWishlisted = false;
	UPROPERTY(BlueprintReadOnly, Category="LocalVault") FString BackupPath;
	UPROPERTY(BlueprintReadOnly, Category="LocalVault") FString BackupManifestPath;
	UPROPERTY(BlueprintReadOnly, Category="LocalVault") bool bBackupVerified = false;
	UPROPERTY(BlueprintReadOnly, Category="LocalVault") FString LastOperationError;
};

/** Offline catalog. No account tokens, remote requests, or Fab private headers. */
UCLASS()
class LOCALVAULT_API ULocalVaultSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	FSimpleMulticastDelegate OnVaultUpdated;
	/** Compatibility name: scans local files only; does not query owned assets. */
	UFUNCTION(BlueprintCallable, Category="LocalVault") void RefreshOwnedAssets();
	UFUNCTION(BlueprintCallable, Category="LocalVault") void AddCustomTagToAsset(const FString& InAssetId, const FString& InTag);
	UFUNCTION(BlueprintCallable, Category="LocalVault") void RemoveCustomTagFromAsset(const FString& InAssetId, const FString& InTag);
	UFUNCTION(BlueprintCallable, Category="LocalVault") void AddAssetToCollection(const FString& InAssetId, const FString& InCollection);
	UFUNCTION(BlueprintCallable, Category="LocalVault") void RemoveAssetFromCollection(const FString& InAssetId, const FString& InCollection);
	UFUNCTION(BlueprintCallable, Category="LocalVault") void SetAssetWishlistState(const FString& InAssetId, bool bWishlisted);
	UFUNCTION(BlueprintCallable, Category="LocalVault") TArray<FLocalVaultAssetInfo> GetAllTrackedAssets() const;
	UFUNCTION(BlueprintCallable, Category="LocalVault") TArray<FString> GetAllUniqueTags() const;
	UFUNCTION(BlueprintCallable, Category="LocalVault") TArray<FString> GetAllCollections() const;
	UFUNCTION(BlueprintCallable, Category="LocalVault") void BackupAssets(const TArray<FString>& AssetIds);
	UFUNCTION(BlueprintCallable, Category="LocalVault") void VerifyAssets(const TArray<FString>& AssetIds);
	UFUNCTION(BlueprintPure, Category="LocalVault") bool IsOperationInProgress() const { return Work.IsValid(); }
	UFUNCTION(BlueprintCallable, Category="LocalVault") void CancelOperation();
	FText GetStatusText() const { return StatusText; }
	FString GetStorageRoot() const;
private:
	void LoadLocalDatabase();
	bool SaveLocalDatabase();
	void MetadataChanged();
	void StartOperation(const TArray<FString>& AssetIds, bool bVerify);
	bool TickOperation(float DeltaTime);
	TMap<FString, FLocalVaultAssetInfo> LocalAssetDatabase;
	TFuture<TArray<FLocalVaultAssetInfo>> Work;
	TSharedPtr<TAtomic<bool>, ESPMode::ThreadSafe> CancelToken;
	FTSTicker::FDelegateHandle WorkTicker;
	FText StatusText;
	FString LoadedStorageRoot;
	bool bDatabaseWritable = true;
};
