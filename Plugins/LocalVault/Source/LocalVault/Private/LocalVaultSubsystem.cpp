// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT
#include "LocalVaultSubsystem.h"
#include "LocalVaultSettings.h"
#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/UnrealType.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace
{
constexpr int32 ChecksumBufferSize = 1024 * 1024;
constexpr int32 MaxCopyRetries = 3;
constexpr int64 RestoreSafetyMarginBytes = 256ll * 1024ll * 1024ll;
void SetInt64StringField(FJsonObject& Object, const TCHAR* Field, int64 Value)
{
	Object.SetStringField(Field, LexToString(Value));
}
int64 ComputePathSizeInternal(const FString& InPath)
{
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	const FFileStatData StatData = PlatformFile.GetStatData(*InPath);
	if (!StatData.bIsValid)
	{
		return 0;
	}

	if (!StatData.bIsDirectory)
	{
		return StatData.FileSize;
	}

	int64 TotalSize = 0;
	IFileManager::Get().IterateDirectoryStatRecursively(*InPath,
		[&TotalSize](const TCHAR* Path, const FFileStatData& FileStatData)
		{
			if (FileStatData.bIsValid && !FileStatData.bIsDirectory)
			{
				TotalSize += FileStatData.FileSize;
			}
			return true;
		});

	return TotalSize;
}

int64 ComputePathLatestModifiedTicksInternal(const FString& InPath)
{
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	const FFileStatData StatData = PlatformFile.GetStatData(*InPath);
	if (!StatData.bIsValid)
	{
		return 0;
	}

	int64 LatestTicks = StatData.ModificationTime.GetTicks();
	if (!StatData.bIsDirectory)
	{
		return LatestTicks;
	}

	IFileManager::Get().IterateDirectoryStatRecursively(*InPath,
		[&LatestTicks](const TCHAR* Path, const FFileStatData& FileStatData)
		{
			if (FileStatData.bIsValid)
			{
				LatestTicks = FMath::Max(LatestTicks, FileStatData.ModificationTime.GetTicks());
			}
			return true;
		});

	return LatestTicks;
}

FString ComputeFileChecksum(const FString& FilePath)
{
	TUniquePtr<FArchive> FileReader(IFileManager::Get().CreateFileReader(*FilePath));
	if (!FileReader.IsValid())
	{
		return FString();
	}

	FSHA1 Hasher;
	TArray<uint8> Buffer;
	Buffer.SetNumUninitialized(ChecksumBufferSize);

	while (!FileReader->AtEnd() && !FileReader->IsError())
	{
		const int64 RemainingBytes = FileReader->TotalSize() - FileReader->Tell();
		const int64 BytesToRead = FMath::Min<int64>(Buffer.Num(), RemainingBytes);
		FileReader->Serialize(Buffer.GetData(), BytesToRead);
		Hasher.Update(Buffer.GetData(), static_cast<uint32>(BytesToRead));
	}

	if (FileReader->IsError()) { return FString(); }
	Hasher.Final();
	uint8 Digest[FSHA1::DigestSize];
	Hasher.GetHash(Digest);
	return BytesToHex(Digest, UE_ARRAY_COUNT(Digest));
}

FString NormalizeAbsoluteFilename(const FString& InPath)
{
	FString NormalizedPath = FPaths::ConvertRelativePathToFull(InPath);
	FPaths::NormalizeFilename(NormalizedPath);
	return NormalizedPath;
}

FString NormalizeAbsoluteDirectory(const FString& InPath)
{
	FString NormalizedDirectory = NormalizeAbsoluteFilename(InPath);
	FPaths::NormalizeDirectoryName(NormalizedDirectory);
	if (!NormalizedDirectory.EndsWith(TEXT("/")))
	{
		NormalizedDirectory.AppendChar(TEXT('/'));
	}
	return NormalizedDirectory;
}

bool MakeDirectoryRelativePath(const FString& RootDirectory, const FString& InPath, FString& OutRelativePath)
{
	OutRelativePath = NormalizeAbsoluteFilename(InPath);
	return FPaths::MakePathRelativeTo(OutRelativePath, *NormalizeAbsoluteDirectory(RootDirectory));
}

FString ResolveBackupChecksumPath(const FString& LocalSourcePath, const FString& BackupPath)
{
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	const FFileStatData LocalStat = PlatformFile.GetStatData(*LocalSourcePath);
	const FFileStatData BackupStat = PlatformFile.GetStatData(*BackupPath);
	if (!LocalStat.bIsValid || !LocalStat.bIsDirectory || !BackupStat.bIsValid || !BackupStat.bIsDirectory)
	{
		return BackupPath;
	}

	const FString ExpectedWrappedDirectoryName = FPaths::GetCleanFilename(LocalSourcePath);
	if (ExpectedWrappedDirectoryName.IsEmpty())
	{
		return BackupPath;
	}

	FString WrappedDirectoryPath;
	bool bHasRootFiles = false;
	int32 RootDirectoryCount = 0;
	PlatformFile.IterateDirectory(*BackupPath,
		[&WrappedDirectoryPath, &bHasRootFiles, &RootDirectoryCount](const TCHAR* FilenameOrDirectory, bool bIsDirectory)
		{
			if (bIsDirectory)
			{
				++RootDirectoryCount;
				WrappedDirectoryPath = FilenameOrDirectory;
			}
			else
			{
				bHasRootFiles = true;
			}
			return true;
		});

	if (!bHasRootFiles
		&& RootDirectoryCount == 1
		&& FPaths::GetCleanFilename(WrappedDirectoryPath).Equals(ExpectedWrappedDirectoryName, ESearchCase::IgnoreCase))
	{
		return WrappedDirectoryPath;
	}

	return BackupPath;
}

FString ComputePathChecksumInternal(const FString& InPath)
{
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	const FFileStatData StatData = PlatformFile.GetStatData(*InPath);
	if (!StatData.bIsValid)
	{
		return FString();
	}

	if (!StatData.bIsDirectory)
	{
		return ComputeFileChecksum(InPath);
	}

	TArray<FString> Files;
	PlatformFile.IterateDirectoryRecursively(*InPath,
		[&Files](const TCHAR* FilenameOrDirectory, bool bIsDirectory)
		{
			if (!bIsDirectory)
			{
				Files.Add(FilenameOrDirectory);
			}
			return true;
		});

	Files.Sort();

	FSHA1 Hasher;
	for (const FString& FilePath : Files)
	{
		// Must be relative to InPath itself, not to its parent. FPaths::MakePathRelativeTo runs
		// FPaths::GetPath on its base, so passing a directory without a trailing separator drops the
		// leaf and leaves the root's own folder name in every entry - which made a source tree and
		// its copy hash differently purely because they sit in differently named folders.
		FString RelativePath;
		if (!MakeDirectoryRelativePath(InPath, FilePath, RelativePath) || RelativePath.IsEmpty())
		{
			return FString();
		}
		FPaths::MakeStandardFilename(RelativePath);

		const FTCHARToUTF8 RelativePathUtf8(*RelativePath);
		Hasher.Update(reinterpret_cast<const uint8*>(RelativePathUtf8.Get()), RelativePathUtf8.Length());

		const int64 FileSize = PlatformFile.FileSize(*FilePath);
		Hasher.Update(reinterpret_cast<const uint8*>(&FileSize), sizeof(FileSize));

		const FString FileChecksum = ComputeFileChecksum(FilePath);
		if (FileChecksum.IsEmpty())
		{
			return FString();
		}

		const FTCHARToUTF8 FileChecksumUtf8(*FileChecksum);
		Hasher.Update(reinterpret_cast<const uint8*>(FileChecksumUtf8.Get()), FileChecksumUtf8.Length());
	}

	Hasher.Final();
	uint8 Digest[FSHA1::DigestSize];
	Hasher.GetHash(Digest);
	return BytesToHex(Digest, UE_ARRAY_COUNT(Digest));
}

bool IsSamePathOrUnderDirectory(const FString& CandidatePath, const FString& ParentPath)
{
	FString Candidate = NormalizeAbsoluteFilename(CandidatePath);
	FString Parent = NormalizeAbsoluteFilename(ParentPath);
	FPaths::NormalizeDirectoryName(Candidate);
	FPaths::NormalizeDirectoryName(Parent);
	return Candidate.Equals(Parent, ESearchCase::IgnoreCase) || FPaths::IsUnderDirectory(Candidate, Parent);
}

bool ValidateNonOverlappingCopyPaths(const FString& SourcePath, const FString& DestinationPath, FString& OutError)
{
	if (SourcePath.IsEmpty() || DestinationPath.IsEmpty())
	{
		OutError = TEXT("Source or destination path was empty.");
		return false;
	}

	if (IsSamePathOrUnderDirectory(DestinationPath, SourcePath) || IsSamePathOrUnderDirectory(SourcePath, DestinationPath))
	{
		OutError = TEXT("Source and destination overlap. Choose a vault/restore directory outside the source tree.");
		return false;
	}

	return true;
}

bool FindExistingDiskProbePath(const FString& InPath, FString& OutExistingPath)
{
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	FString ProbePath = NormalizeAbsoluteFilename(InPath);
	while (!ProbePath.IsEmpty())
	{
		if (PlatformFile.DirectoryExists(*ProbePath))
		{
			OutExistingPath = ProbePath;
			return true;
		}
		if (PlatformFile.FileExists(*ProbePath))
		{
			OutExistingPath = FPaths::GetPath(ProbePath);
			return !OutExistingPath.IsEmpty();
		}

		FString ParentPath = FPaths::GetPath(ProbePath);
		FPaths::NormalizeDirectoryName(ParentPath);
		if (ParentPath.IsEmpty() || ParentPath.Equals(ProbePath, ESearchCase::IgnoreCase))
		{
			break;
		}
		ProbePath = MoveTemp(ParentPath);
	}

	return false;
}

bool HasEnoughFreeSpaceForBytes(int64 RequiredSourceBytes, const FString& DestinationRoot, FString& OutError)
{
	if (RequiredSourceBytes < 0)
	{
		OutError = TEXT("Could not determine source size for the free-space preflight.");
		return false;
	}

	FString ExistingProbePath;
	if (!FindExistingDiskProbePath(DestinationRoot, ExistingProbePath))
	{
		OutError = TEXT("Could not resolve an existing destination ancestor for the free-space preflight.");
		return false;
	}

	uint64 TotalBytes = 0;
	uint64 FreeBytes = 0;
	if (!FPlatformMisc::GetDiskTotalAndFreeSpace(ExistingProbePath, TotalBytes, FreeBytes))
	{
		OutError = FString::Printf(TEXT("Could not query free space for destination volume (%s)."), *ExistingProbePath);
		return false;
	}

	const uint64 RequiredBytes = static_cast<uint64>(RequiredSourceBytes) + static_cast<uint64>(RestoreSafetyMarginBytes);
	if (FreeBytes < RequiredBytes)
	{
		OutError = FString::Printf(TEXT("Insufficient free space. Required at least %s, available %s."),
			*FText::AsMemory(RequiredBytes, EMemoryUnitStandard::IEC).ToString(),
			*FText::AsMemory(FreeBytes, EMemoryUnitStandard::IEC).ToString());
		return false;
	}

	return true;
}

bool IsCancelled(const TSharedPtr<TAtomic<bool>, ESPMode::ThreadSafe>& CancelToken)
{
	return CancelToken.IsValid() && CancelToken->Load();
}

bool CopyFileWithRetries(const FString& SourceFile, const FString& DestinationFile)
{
	for (int32 Attempt = 0; Attempt < MaxCopyRetries; ++Attempt)
	{
		if (IFileManager::Get().Copy(*DestinationFile, *SourceFile, true, true) == COPY_OK)
		{
			return true;
		}

		FPlatformProcess::Sleep(0.05f * static_cast<float>(Attempt + 1));
	}

	return false;
}

bool SaveStringAtomically(const FString& Contents, const FString& DestinationPath, bool bKeepBackup)
{
	IFileManager& FileManager = IFileManager::Get();
	FileManager.MakeDirectory(*FPaths::GetPath(DestinationPath), true);
	const FString TemporaryPath = DestinationPath + TEXT(".tmp.") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	if (!FFileHelper::SaveStringToFile(Contents, *TemporaryPath))
	{
		return false;
	}

	if (bKeepBackup && FileManager.FileExists(*DestinationPath))
	{
		const FString BackupPath = DestinationPath + TEXT(".bak");
		if (FileManager.Copy(*BackupPath, *DestinationPath, true, true) != COPY_OK)
		{
			FileManager.Delete(*TemporaryPath, false, true, true);
			return false;
		}
	}

	if (!FileManager.Move(*DestinationPath, *TemporaryPath, true, true))
	{
		FileManager.Delete(*TemporaryPath, false, true, true);
		return false;
	}

	return true;
}

TSharedPtr<FJsonObject> BuildBackupManifestObject(
	const FLocalVaultAssetInfo& AssetInfo,
	const FString& VersionId,
	const FString& SourcePath,
	const FString& BackupPath,
	const FString& SourceChecksum,
	const FString& BackupChecksum)
{
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	const FString BackupChecksumPath = BackupPath;

	TSharedPtr<FJsonObject> ManifestObject = MakeShared<FJsonObject>();
	// v3: directory checksums are computed from paths relative to the payload root. v1/v2 manifests
	// remain readable, but their directory checksums used a different relative-path basis.
	ManifestObject->SetStringField(TEXT("schemaVersion"), TEXT("LocalVaultBackupManifest.v3"));
	ManifestObject->SetStringField(TEXT("assetId"), AssetInfo.AssetId);
	ManifestObject->SetStringField(TEXT("title"), AssetInfo.Title);
	ManifestObject->SetStringField(TEXT("author"), AssetInfo.Author);
	ManifestObject->SetStringField(TEXT("sourcePath"), SourcePath);
	ManifestObject->SetStringField(TEXT("backupPath"), BackupPath);
	ManifestObject->SetStringField(TEXT("versionId"), VersionId);
	ManifestObject->SetStringField(TEXT("remoteRevisionId"), FString());
	ManifestObject->SetStringField(TEXT("sourceChecksum"), SourceChecksum);
	ManifestObject->SetStringField(TEXT("backupChecksum"), BackupChecksum);
	SetInt64StringField(*ManifestObject, TEXT("sourceModifiedTicks"), ComputePathLatestModifiedTicksInternal(SourcePath));
	SetInt64StringField(*ManifestObject, TEXT("backupModifiedTicks"), ComputePathLatestModifiedTicksInternal(BackupChecksumPath));
	SetInt64StringField(*ManifestObject, TEXT("createdTicks"), FDateTime::UtcNow().GetTicks());
	ManifestObject->SetNumberField(TEXT("sizeBytes"), ComputePathSizeInternal(BackupPath));

	TArray<TSharedPtr<FJsonValue>> FileEntries;
	const FFileStatData BackupStat = PlatformFile.GetStatData(*BackupChecksumPath);
	if (BackupStat.bIsValid && BackupStat.bIsDirectory)
	{
		PlatformFile.IterateDirectoryRecursively(*BackupChecksumPath,
			[&FileEntries, &BackupChecksumPath, &PlatformFile](const TCHAR* FilenameOrDirectory, bool bIsDirectory)
			{
				if (bIsDirectory)
				{
					return true;
				}

				const FString FilePath(FilenameOrDirectory);
				FString RelativePath;
				if (!MakeDirectoryRelativePath(BackupChecksumPath, FilePath, RelativePath))
				{
					RelativePath = FPaths::GetCleanFilename(FilePath);
				}
				FPaths::MakeStandardFilename(RelativePath);

				const FFileStatData FileStat = PlatformFile.GetStatData(*FilePath);
				TSharedPtr<FJsonObject> FileObject = MakeShared<FJsonObject>();
				FileObject->SetStringField(TEXT("relativePath"), RelativePath);
				FileObject->SetNumberField(TEXT("sizeBytes"), FileStat.FileSize);
				SetInt64StringField(*FileObject, TEXT("modifiedTicks"), FileStat.ModificationTime.GetTicks());
				FileObject->SetStringField(TEXT("checksum"), ComputeFileChecksum(FilePath));
				FileEntries.Add(MakeShared<FJsonValueObject>(FileObject));
				return true;
			});
	}
	else if (BackupStat.bIsValid)
	{
		TSharedPtr<FJsonObject> FileObject = MakeShared<FJsonObject>();
		FileObject->SetStringField(TEXT("relativePath"), FPaths::GetCleanFilename(BackupChecksumPath));
		FileObject->SetNumberField(TEXT("sizeBytes"), BackupStat.FileSize);
		SetInt64StringField(*FileObject, TEXT("modifiedTicks"), BackupStat.ModificationTime.GetTicks());
		FileObject->SetStringField(TEXT("checksum"), ComputeFileChecksum(BackupChecksumPath));
		FileEntries.Add(MakeShared<FJsonValueObject>(FileObject));
	}

	ManifestObject->SetArrayField(TEXT("files"), FileEntries);
	return ManifestObject;
}

bool WriteBackupManifest(
	const FLocalVaultAssetInfo& AssetInfo,
	const FString& VersionId,
	const FString& SourcePath,
	const FString& BackupPath,
	const FString& SourceChecksum,
	const FString& BackupChecksum,
	const FString& ManifestPath)
{
	TSharedPtr<FJsonObject> ManifestObject = BuildBackupManifestObject(AssetInfo, VersionId, SourcePath, BackupPath, SourceChecksum, BackupChecksum);
	FString JsonString;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonString);
	if (!FJsonSerializer::Serialize(ManifestObject.ToSharedRef(), Writer))
	{
		return false;
	}

	return SaveStringAtomically(JsonString, ManifestPath, false);
}

bool ReadBackupManifestChecksums(const FString& ManifestPath, FString& OutSourceChecksum, FString& OutBackupChecksum)
{
	FString JsonString;
	if (!FFileHelper::LoadFileToString(JsonString, *ManifestPath))
	{
		return false;
	}

	TSharedPtr<FJsonObject> ManifestObject;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonString);
	if (!FJsonSerializer::Deserialize(Reader, ManifestObject) || !ManifestObject.IsValid())
	{
		return false;
	}

	FString SchemaVersion;
	if (!ManifestObject->TryGetStringField(TEXT("schemaVersion"), SchemaVersion)
		|| SchemaVersion != TEXT("LocalVaultBackupManifest.v3"))
	{
		return false;
	}

	ManifestObject->TryGetStringField(TEXT("sourceChecksum"), OutSourceChecksum);
	ManifestObject->TryGetStringField(TEXT("backupChecksum"), OutBackupChecksum);
	return !OutBackupChecksum.IsEmpty();
}

bool CopySinglePath(
	const FString& SourcePath,
	const FString& DestinationRoot,
	const TSharedPtr<TAtomic<bool>, ESPMode::ThreadSafe>& CancelToken,
	FString& OutDestinationPath)
{
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	FString PathValidationError;
	if (!ValidateNonOverlappingCopyPaths(SourcePath, DestinationRoot, PathValidationError))
	{
		return false;
	}
	const FFileStatData SourceStat = PlatformFile.GetStatData(*SourcePath);
	if (!SourceStat.bIsValid)
	{
		return false;
	}

	if (SourceStat.bIsDirectory)
	{
		PlatformFile.CreateDirectoryTree(*DestinationRoot);

		TArray<TPair<FString, FString>> FilesToCopy;
		TArray<FString> PendingDirectories;
		PendingDirectories.Add(SourcePath);
		bool bFailedToResolveRelativePath = false;

		while (!PendingDirectories.IsEmpty())
		{
			const FString CurrentDirectory = PendingDirectories.Pop(EAllowShrinking::No);
			PlatformFile.IterateDirectory(*CurrentDirectory,
				[&FilesToCopy, &PendingDirectories, &PlatformFile, &SourcePath, &DestinationRoot, &bFailedToResolveRelativePath](const TCHAR* FilenameOrDirectory, bool bIsDirectory)
				{
					const FString CurrentPath(FilenameOrDirectory);
					FString RelativePath;
					if (!MakeDirectoryRelativePath(SourcePath, CurrentPath, RelativePath) || RelativePath.IsEmpty())
					{
						bFailedToResolveRelativePath = true;
						return false;
					}
					const FString DestinationPath = DestinationRoot / RelativePath;

					if (bIsDirectory)
					{
						PlatformFile.CreateDirectoryTree(*DestinationPath);
						PendingDirectories.Add(CurrentPath);
					}
					else
					{
						PlatformFile.CreateDirectoryTree(*FPaths::GetPath(DestinationPath));
						FilesToCopy.Emplace(CurrentPath, DestinationPath);
					}

					return true;
				});

			if (bFailedToResolveRelativePath)
			{
				return false;
			}
		}

		for (const TPair<FString, FString>& CopyPair : FilesToCopy)
		{
			// Checked per file so shutdown does not have to wait out an entire large payload.
			if (IsCancelled(CancelToken) || !CopyFileWithRetries(CopyPair.Key, CopyPair.Value))
			{
				return false;
			}
		}

		OutDestinationPath = DestinationRoot;
	}
	else
	{
		PlatformFile.CreateDirectoryTree(*DestinationRoot);
		const FString DestinationFile = DestinationRoot / FPaths::GetCleanFilename(SourcePath);
		if (!CopyFileWithRetries(SourcePath, DestinationFile))
		{
			return false;
		}

		OutDestinationPath = DestinationFile;
	}

	return true;
}

bool DirectoryHasCompletedFabPayload(const FString& DirectoryPath)
{
	bool bHasCompletedPayload = false;
	FPlatformFileManager::Get().GetPlatformFile().IterateDirectoryRecursively(*DirectoryPath,
		[&bHasCompletedPayload](const TCHAR* ChildPath, bool bChildIsDirectory)
		{
			if (!bChildIsDirectory)
			{
				const FString Filename(ChildPath);
				bHasCompletedPayload = !Filename.EndsWith(TEXT(".partial"), ESearchCase::IgnoreCase)
					&& !Filename.EndsWith(TEXT(".tmp"), ESearchCase::IgnoreCase);
			}
			return !bHasCompletedPayload;
		});
	return bHasCompletedPayload;
}

/**
 * True for a BuildPatchServices staging area rather than a downloaded payload.
 *
 * Asset packs ("unreal-engine" listings) are not downloaded into the Fab cache at all - Fab installs
 * them straight into the project and points BuildPatch's *staging* directory at
 * <FabCache>/<AssetId>. That directory holds PatchData/, Install/ and Meta/ (see
 * FBuildPatchInstaller), is deleted only when the install succeeds, and is left behind by every
 * cancelled, failed or interrupted one. Counting it as a download invents an asset that Fab never
 * cached, named after the only thing available - the raw id.
 */
bool IsBuildPatchStagingDirectory(const FString& DirectoryPath)
{
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	return PlatformFile.DirectoryExists(*(DirectoryPath / TEXT("PatchData")))
		|| PlatformFile.DirectoryExists(*(DirectoryPath / TEXT("Install")))
		|| PlatformFile.DirectoryExists(*(DirectoryPath / TEXT("Meta")))
		|| PlatformFile.FileExists(*(DirectoryPath / TEXT("$resumeData")));
}


bool HasLinkedAncestor(const FString& Path)
{
#if PLATFORM_WINDOWS
	FString Probe = NormalizeAbsoluteFilename(Path);
	while (!Probe.IsEmpty())
	{
		const DWORD Attributes = GetFileAttributesW(*Probe);
		if (Attributes != INVALID_FILE_ATTRIBUTES && (Attributes & FILE_ATTRIBUTE_REPARSE_POINT)) { return true; }
		const FString Parent = FPaths::GetPath(Probe);
		if (Parent == Probe) { break; }
		Probe = Parent;
	}
#endif
	return false;
}

// Reject junctions/symlinks before recursive file APIs, as lexical containment is insufficient.
bool IsSafePayloadTree(const FString& Path)
{
	TArray<FString> Pending{Path};
	while (!Pending.IsEmpty())
	{
		const FString Current = Pending.Pop(EAllowShrinking::No);
		if (HasLinkedAncestor(Current)) { return false; }
		if (IFileManager::Get().DirectoryExists(*Current))
		{
			IFileManager::Get().IterateDirectory(*Current, [&Pending](const TCHAR* Child, bool)
			{
				Pending.Add(Child);
				return true;
			});
		}
		else if (Current.EndsWith(TEXT(".partial")) || Current.EndsWith(TEXT(".tmp"))) { return false; }
	}
	return true;
}

FString GetCacheRoot()
{
	FString Path = GetDefault<ULocalVaultSettings>()->FabCachePath.Path;
	if (Path.IsEmpty())
	{
		// Only read the cache directory; no auth/session reflection.
		if (UClass* SettingsClass = FindObject<UClass>(nullptr, TEXT("/Script/Fab.FabSettings")))
		{
			if (const FStructProperty* Property = FindFProperty<FStructProperty>(SettingsClass, TEXT("CacheDirectoryPath")))
			{
				if (Property->Struct && Property->Struct->GetFName() == TEXT("DirectoryPath"))
				{
					Path = Property->ContainerPtrToValuePtr<FDirectoryPath>(SettingsClass->GetDefaultObject())->Path;
				}
			}
		}
	}
	if (Path.IsEmpty()) { Path = FString(FPlatformProcess::UserTempDir()) / TEXT("FabLibrary"); }
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), Path);
}

bool DecodeDatabase(const FString& Json, TMap<FString, FLocalVaultAssetInfo>& Out)
{
	TSharedPtr<FJsonObject> Root;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root) { return false; }
	FString Schema;
	if (Root->HasField(TEXT("schemaVersion")) &&
		(!Root->TryGetStringField(TEXT("schemaVersion"), Schema) || Schema != TEXT("LocalVaultCore.v1"))) { return false; }
	const TArray<TSharedPtr<FJsonValue>>* Assets = nullptr;
	if (!Root->TryGetArrayField(TEXT("assets"), Assets)) { return false; }
	TMap<FString, FLocalVaultAssetInfo> Parsed;
	for (const auto& Value : *Assets)
	{
		FLocalVaultAssetInfo Asset;
		if (!Value || Value->Type != EJson::Object ||
			!FJsonObjectConverter::JsonObjectToUStruct(Value->AsObject().ToSharedRef(), &Asset, 0, 0) ||
			Asset.AssetId.IsEmpty() || Parsed.Contains(Asset.AssetId)) { return false; }
		Asset.bIsDownloaded = !Asset.LocalPath.IsEmpty() &&
			(IFileManager::Get().FileExists(*Asset.LocalPath) || IFileManager::Get().DirectoryExists(*Asset.LocalPath));
		// Never present a prior-session verification as a current check.
		Asset.bBackupVerified = false;
		Parsed.Add(Asset.AssetId, Asset);
	}
	Out = MoveTemp(Parsed);
	return true;
}

bool VerifyBackup(FLocalVaultAssetInfo& Asset)
{
	Asset.bBackupVerified = false;
	FString ManifestJson, ManifestAssetId;
	TSharedPtr<FJsonObject> Manifest;
	if (!FFileHelper::LoadFileToString(ManifestJson, *Asset.BackupManifestPath) ||
		!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(ManifestJson), Manifest) || !Manifest ||
		!Manifest->TryGetStringField(TEXT("assetId"), ManifestAssetId) || ManifestAssetId != Asset.AssetId)
	{
		Asset.LastOperationError = TEXT("Manifest is missing, invalid, or belongs to another asset.");
		return false;
	}
	FString SourceHash, BackupHash;
	if (Asset.BackupPath.IsEmpty() || !IsSafePayloadTree(Asset.BackupPath) ||
		!ReadBackupManifestChecksums(Asset.BackupManifestPath, SourceHash, BackupHash))
	{
		Asset.LastOperationError = TEXT("Backup or manifest missing, unreadable, or contains linked/incomplete files.");
		return false;
	}
	Asset.bBackupVerified = !SourceHash.IsEmpty() && SourceHash == BackupHash &&
		ComputePathChecksumInternal(Asset.BackupPath) == BackupHash;
	Asset.LastOperationError = Asset.bBackupVerified ? FString() : TEXT("Backup verification failed: files changed or are missing.");
	return Asset.bBackupVerified;
}

bool BackupAsset(FLocalVaultAssetInfo& Asset, const FString& StorageRoot,
	const TSharedPtr<TAtomic<bool>, ESPMode::ThreadSafe>& Token)
{
	Asset.LastOperationError.Empty();
	if (Asset.LocalPath.IsEmpty() || !IsSafePayloadTree(Asset.LocalPath) || HasLinkedAncestor(StorageRoot / TEXT("Backups")) ||
		!ValidateNonOverlappingCopyPaths(Asset.LocalPath, StorageRoot, Asset.LastOperationError))
	{
		if (Asset.LastOperationError.IsEmpty()) { Asset.LastOperationError = TEXT("Source missing, incomplete, or uses linked folders."); }
		return false;
	}
	if (IsCancelled(Token)) { Asset.LastOperationError = TEXT("Cancelled."); return false; }
	const FString SourceHash = ComputePathChecksumInternal(Asset.LocalPath);
	if (SourceHash.IsEmpty() || !HasEnoughFreeSpaceForBytes(ComputePathSizeInternal(Asset.LocalPath), StorageRoot, Asset.LastOperationError))
	{
		if (Asset.LastOperationError.IsEmpty()) { Asset.LastOperationError = TEXT("Could not read the source."); }
		return false;
	}
	// An immutable, GUID-named snapshot never overwrites or deletes a previous backup.
	const FString SnapshotId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString SnapshotRoot = StorageRoot / TEXT("Backups") / SnapshotId;
	const FString PayloadRoot = SnapshotRoot / TEXT("Payload");
	const FString ManifestPath = SnapshotRoot / TEXT("LocalVaultManifest.json");
	FString CopiedPath;
	if (IFileManager::Get().DirectoryExists(*SnapshotRoot) ||
		!CopySinglePath(Asset.LocalPath, PayloadRoot, Token, CopiedPath))
	{
		Asset.LastOperationError = TEXT("Copy failed or was cancelled; incomplete snapshot retained for inspection.");
		return false;
	}
	const FString CopiedHash = ComputePathChecksumInternal(CopiedPath);
	if (IsCancelled(Token) || CopiedHash != SourceHash || ComputePathChecksumInternal(Asset.LocalPath) != SourceHash ||
		!WriteBackupManifest(Asset, SnapshotId, Asset.LocalPath, CopiedPath, SourceHash, CopiedHash, ManifestPath))
	{
		Asset.LastOperationError = TEXT("Source changed, checksum mismatch, cancellation, or manifest write failure; previous backup retained.");
		return false;
	}
	Asset.BackupPath = CopiedPath;
	Asset.BackupManifestPath = ManifestPath;
	Asset.bBackupVerified = true;
	return true;
}
} // namespace

void ULocalVaultSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadedStorageRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), GetDefault<ULocalVaultSettings>()->LocalVaultStoragePath.Path);
	StatusText = FText::FromString(TEXT("Scan the local Fab cache to begin. Configure storage in Project Settings > Plugins > LocalVault Core."));
	LoadLocalDatabase();
	if (bDatabaseWritable && GetDefault<ULocalVaultSettings>()->bScanCacheOnStartup) { RefreshOwnedAssets(); }
}

void ULocalVaultSubsystem::Deinitialize()
{
	CancelOperation();
	FTSTicker::GetCoreTicker().RemoveTicker(WorkTicker);
	if (Work.IsValid())
	{
		// Worker captures only plain value copies; it never waits for the game thread.
		Work.Wait();
		TickOperation(0.f);
	}
	SaveLocalDatabase();
	Super::Deinitialize();
}

FString ULocalVaultSubsystem::GetStorageRoot() const { return LoadedStorageRoot; }

void ULocalVaultSubsystem::LoadLocalDatabase()
{
	FString Path = LoadedStorageRoot / TEXT(".LocalVaultCore/Database.json");
	const bool bHasCoreIndex = IFileManager::Get().FileExists(*Path);
	if (!bHasCoreIndex) { Path = FPaths::ProjectSavedDir() / TEXT("LocalVault/Database.json"); }
	if (!IFileManager::Get().FileExists(*Path)) { return; }
	FString Json;
	if (!FFileHelper::LoadFileToString(Json, *Path) || !DecodeDatabase(Json, LocalAssetDatabase))
	{
		bDatabaseWritable = false;
		StatusText = FText::FromString(TEXT("Index unreadable or unsupported. Existing files preserved; recover the index before making changes."));
	}
}

bool ULocalVaultSubsystem::SaveLocalDatabase()
{
	if (!bDatabaseWritable) { return false; }
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(TEXT("schemaVersion"), TEXT("LocalVaultCore.v1"));
	TArray<TSharedPtr<FJsonValue>> Assets;
	for (const auto& Pair : LocalAssetDatabase)
	{
		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		if (!FJsonObjectConverter::UStructToJsonObject(FLocalVaultAssetInfo::StaticStruct(), &Pair.Value, Object, 0, 0)) { return false; }
		Assets.Add(MakeShared<FJsonValueObject>(Object));
	}
	Root->SetArrayField(TEXT("assets"), Assets);
	FString Json;
	if (!FJsonSerializer::Serialize(Root, TJsonWriterFactory<>::Create(&Json)) ||
		HasLinkedAncestor(LoadedStorageRoot / TEXT(".LocalVaultCore/Database.json")) ||
		!SaveStringAtomically(Json, LoadedStorageRoot / TEXT(".LocalVaultCore/Database.json"), true))
	{
		StatusText = FText::FromString(TEXT("Could not save the index. Check storage permissions and free space; changes remain in memory."));
		return false;
	}
	return true;
}

void ULocalVaultSubsystem::MetadataChanged()
{
	SaveLocalDatabase();
	OnVaultUpdated.Broadcast();
}

void ULocalVaultSubsystem::RefreshOwnedAssets()
{
	if (IsOperationInProgress() || !bDatabaseWritable) { return; }
	const FString CacheRoot = GetCacheRoot();
	if (HasLinkedAncestor(CacheRoot)) { StatusText = FText::FromString(TEXT("Linked cache roots are unsupported.")); return; }
	for (auto& Pair : LocalAssetDatabase)
	{
		Pair.Value.bIsDownloaded = false;
		Pair.Value.LocalPath.Empty();
	}
	int32 Found = 0;
	IFileManager::Get().IterateDirectory(*CacheRoot, [this, &Found](const TCHAR* Path, bool bDirectory)
	{
		const FString Name = FPaths::GetCleanFilename(Path);
		if (Name.StartsWith(TEXT(".")) || Name.EndsWith(TEXT("_extracted")) || !IsSafePayloadTree(Path)) { return true; }
		if (bDirectory ? (IsBuildPatchStagingDirectory(Path) || !DirectoryHasCompletedFabPayload(Path)) :
			!FPaths::GetExtension(Path).Equals(TEXT("zip"), ESearchCase::IgnoreCase)) { return true; }
		const FString Id = bDirectory ? Name : FPaths::GetBaseFilename(Name);
		auto& Asset = LocalAssetDatabase.FindOrAdd(Id);
		Asset.AssetId = Id;
		if (Asset.Title.IsEmpty()) { Asset.Title = Id; }
		if (Asset.Author.IsEmpty()) { Asset.Author = TEXT("Fab cache (publisher unknown)"); }
		Asset.LocalPath = Path;
		Asset.bIsDownloaded = true;
		++Found;
		return true;
	});
	StatusText = FText::FromString(FString::Printf(TEXT("Found %d local cache entries. Cache: %s"), Found, *CacheRoot));
	MetadataChanged();
}

void ULocalVaultSubsystem::AddCustomTagToAsset(const FString& Id, const FString& Value)
{
	const FString Clean = Value.TrimStartAndEnd();
	if (IsOperationInProgress() || !bDatabaseWritable || Clean.IsEmpty()) { return; }
	if (auto* Asset = LocalAssetDatabase.Find(Id)) { Asset->CustomTags.AddUnique(Clean); MetadataChanged(); }
}
void ULocalVaultSubsystem::RemoveCustomTagFromAsset(const FString& Id, const FString& Value)
{
	if (IsOperationInProgress() || !bDatabaseWritable) { return; }
	if (auto* Asset = LocalAssetDatabase.Find(Id)) { Asset->CustomTags.Remove(Value); MetadataChanged(); }
}
void ULocalVaultSubsystem::AddAssetToCollection(const FString& Id, const FString& Value)
{
	const FString Clean = Value.TrimStartAndEnd();
	if (IsOperationInProgress() || !bDatabaseWritable || Clean.IsEmpty()) { return; }
	if (auto* Asset = LocalAssetDatabase.Find(Id)) { Asset->Collections.AddUnique(Clean); MetadataChanged(); }
}
void ULocalVaultSubsystem::RemoveAssetFromCollection(const FString& Id, const FString& Value)
{
	if (IsOperationInProgress() || !bDatabaseWritable) { return; }
	if (auto* Asset = LocalAssetDatabase.Find(Id)) { Asset->Collections.Remove(Value); MetadataChanged(); }
}
void ULocalVaultSubsystem::SetAssetWishlistState(const FString& Id, bool Value)
{
	if (IsOperationInProgress() || !bDatabaseWritable) { return; }
	if (auto* Asset = LocalAssetDatabase.Find(Id)) { Asset->bIsWishlisted = Value; MetadataChanged(); }
}
TArray<FLocalVaultAssetInfo> ULocalVaultSubsystem::GetAllTrackedAssets() const
{
	TArray<FLocalVaultAssetInfo> Assets;
	LocalAssetDatabase.GenerateValueArray(Assets);
	Assets.Sort([](const auto& A, const auto& B) { return A.Title < B.Title; });
	return Assets;
}
TArray<FString> ULocalVaultSubsystem::GetAllUniqueTags() const
{
	TSet<FString> Values;
	for (const auto& Pair : LocalAssetDatabase) { Values.Append(Pair.Value.CustomTags); }
	TArray<FString> Result = Values.Array(); Result.Sort(); return Result;
}
TArray<FString> ULocalVaultSubsystem::GetAllCollections() const
{
	TSet<FString> Values;
	for (const auto& Pair : LocalAssetDatabase) { Values.Append(Pair.Value.Collections); }
	TArray<FString> Result = Values.Array(); Result.Sort(); return Result;
}
void ULocalVaultSubsystem::BackupAssets(const TArray<FString>& Ids) { StartOperation(Ids, false); }
void ULocalVaultSubsystem::VerifyAssets(const TArray<FString>& Ids) { StartOperation(Ids, true); }
void ULocalVaultSubsystem::CancelOperation() { if (CancelToken) { CancelToken->Store(true); } }

void ULocalVaultSubsystem::StartOperation(const TArray<FString>& Ids, bool bVerify)
{
	if (IsOperationInProgress() || !bDatabaseWritable) { return; }
	TArray<FLocalVaultAssetInfo> Assets;
	TSet<FString> Seen;
	for (const FString& Id : Ids)
	{
		if (const auto* Asset = LocalAssetDatabase.Find(Id); Asset && !Seen.Contains(Id)) { Assets.Add(*Asset); Seen.Add(Id); }
	}
	if (Assets.IsEmpty()) { return; }
	CancelToken = MakeShared<TAtomic<bool>, ESPMode::ThreadSafe>(false);
	const auto Token = CancelToken;
	const FString Root = LoadedStorageRoot;
	StatusText = FText::FromString(bVerify ? TEXT("Verifying selected backups...") : TEXT("Copying and verifying selected local assets..."));
	Work = Async(EAsyncExecution::Thread, [Assets = MoveTemp(Assets), Token, Root, bVerify]() mutable
	{
		for (auto& Asset : Assets)
		{
			if (IsCancelled(Token)) { Asset.LastOperationError = TEXT("Cancelled."); continue; }
			if (bVerify) { VerifyBackup(Asset); } else { BackupAsset(Asset, Root, Token); }
		}
		return Assets;
	});
	WorkTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ULocalVaultSubsystem::TickOperation), 0.1f);
	OnVaultUpdated.Broadcast();
}

bool ULocalVaultSubsystem::TickOperation(float)
{
	if (!Work.IsValid() || !Work.IsReady()) { return true; }
	int32 Failed = 0;
	const auto Results = Work.Get();
	Work.Reset();
	for (const auto& Asset : Results)
	{
		if (!Asset.LastOperationError.IsEmpty()) { ++Failed; }
		LocalAssetDatabase.Add(Asset.AssetId, Asset);
	}
	StatusText = FText::FromString(FString::Printf(TEXT("Finished: %d succeeded, %d failed/cancelled. See asset rows for details."), Results.Num() - Failed, Failed));
	MetadataChanged();
	return false;
}

#if WITH_DEV_AUTOMATION_TESTS
namespace
{
struct FCoreTestFiles
{
	FString Root = FPaths::ProjectSavedDir() / TEXT("LocalVaultCoreTests") / FGuid::NewGuid().ToString(EGuidFormats::Digits);
	FCoreTestFiles() { IFileManager::Get().MakeDirectory(*Root, true); }
	~FCoreTestFiles() { IFileManager::Get().DeleteDirectory(*Root, false, true); }
	void Write(const FString& Relative, const FString& Text) const
	{
		const FString Path = Root / Relative;
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
		FFileHelper::SaveStringToFile(Text, *Path);
	}
	FLocalVaultAssetInfo Asset(const FString& Relative) const
	{
		FLocalVaultAssetInfo Info;
		Info.AssetId = TEXT("test-asset");
		Info.Title = TEXT("Test asset");
		Info.LocalPath = Root / Relative;
		return Info;
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCoreBackupTest, "LocalVault.Core.BackupAndManifestRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCoreBackupTest::RunTest(const FString&)
{
	FCoreTestFiles Files;
	Files.Write(TEXT("Source/Nested/payload.txt"), TEXT("original bytes"));
	auto Asset = Files.Asset(TEXT("Source"));
	const auto Token = MakeShared<TAtomic<bool>, ESPMode::ThreadSafe>(false);
	TestTrue(TEXT("Copy and verify directory"), BackupAsset(Asset, Files.Root / TEXT("Vault"), Token));
	TestTrue(TEXT("Manifest exists"), IFileManager::Get().FileExists(*Asset.BackupManifestPath));
	TestEqual(TEXT("Root-relative checksum is stable"), ComputePathChecksumInternal(Asset.LocalPath), ComputePathChecksumInternal(Asset.BackupPath));
	TestTrue(TEXT("Verify stored bytes"), VerifyBackup(Asset));
	IFileManager::Get().DeleteDirectory(*Asset.LocalPath, false, true);
	TestTrue(TEXT("Verify still works after source removal"), VerifyBackup(Asset));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCoreTamperTest, "LocalVault.Core.DetectsTamperingAndWrongManifest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCoreTamperTest::RunTest(const FString&)
{
	FCoreTestFiles Files;
	Files.Write(TEXT("download.zip"), TEXT("opaque archive bytes"));
	auto Asset = Files.Asset(TEXT("download.zip"));
	TestTrue(TEXT("Single file backup"), BackupAsset(Asset, Files.Root / TEXT("Vault"), MakeShared<TAtomic<bool>, ESPMode::ThreadSafe>(false)));
	auto WrongAsset = Asset;
	WrongAsset.AssetId = TEXT("other-asset");
	TestFalse(TEXT("Reject another asset's manifest"), VerifyBackup(WrongAsset));
	FFileHelper::SaveStringToFile(TEXT("tampered archive"), *Asset.BackupPath);
	TestFalse(TEXT("Tampering fails"), VerifyBackup(Asset));
	TestFalse(TEXT("Verified flag cleared"), Asset.bBackupVerified);
	IFileManager::Get().Delete(*Asset.BackupPath);
	TestFalse(TEXT("Missing payload fails"), VerifyBackup(Asset));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCorePreserveTest, "LocalVault.Core.RepeatedBackupPreservesPreviousBytes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCorePreserveTest::RunTest(const FString&)
{
	FCoreTestFiles Files;
	Files.Write(TEXT("Source/payload.txt"), TEXT("first version"));
	auto Asset = Files.Asset(TEXT("Source"));
	const auto Token = MakeShared<TAtomic<bool>, ESPMode::ThreadSafe>(false);
	TestTrue(TEXT("Initial backup"), BackupAsset(Asset, Files.Root / TEXT("Vault"), Token));
	const FString FirstPath = Asset.BackupPath;
	const FString FirstHash = ComputePathChecksumInternal(FirstPath);
	Files.Write(TEXT("Source/payload.txt"), TEXT("second version"));
	TestTrue(TEXT("Second backup"), BackupAsset(Asset, Files.Root / TEXT("Vault"), Token));
	TestNotEqual(TEXT("New snapshot path"), Asset.BackupPath, FirstPath);
	TestEqual(TEXT("Old bytes preserved"), ComputePathChecksumInternal(FirstPath), FirstHash);
	const FString SecondPath = Asset.BackupPath;
	Token->Store(true);
	TestFalse(TEXT("Cancellation fails safely"), BackupAsset(Asset, Files.Root / TEXT("Vault"), Token));
	TestEqual(TEXT("Cancellation retains active backup"), Asset.BackupPath, SecondPath);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCoreOverlapTest, "LocalVault.Core.RejectsOverlappingAndMissingSources",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCoreOverlapTest::RunTest(const FString&)
{
	FCoreTestFiles Files;
	Files.Write(TEXT("Source/payload.txt"), TEXT("untouched"));
	const FString OriginalHash = ComputeFileChecksum(Files.Root / TEXT("Source/payload.txt"));
	auto Asset = Files.Asset(TEXT("Source"));
	const auto Token = MakeShared<TAtomic<bool>, ESPMode::ThreadSafe>(false);
	TestFalse(TEXT("Reject child destination"), BackupAsset(Asset, Asset.LocalPath / TEXT("Vault"), Token));
	TestFalse(TEXT("Reject parent destination"), BackupAsset(Asset, Files.Root, Token));
	TestFalse(TEXT("Reject same path"), BackupAsset(Asset, Asset.LocalPath, Token));
	TestFalse(TEXT("Reject normalized overlap"), BackupAsset(Asset, Asset.LocalPath / TEXT("Nested/../Vault"), Token));
	Asset.LocalPath = Files.Root / TEXT("Missing");
	TestFalse(TEXT("Missing source"), BackupAsset(Asset, Files.Root / TEXT("Vault"), Token));
	TestEqual(TEXT("Original source unchanged"), ComputeFileChecksum(Files.Root / TEXT("Source/payload.txt")), OriginalHash);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCoreDatabaseTest, "LocalVault.Core.DatabaseMigrationAndCorruption",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCoreDatabaseTest::RunTest(const FString&)
{
	TMap<FString, FLocalVaultAssetInfo> Assets;
	TestTrue(TEXT("Read legacy index"), DecodeDatabase(TEXT(R"({"assets":[{"assetId":"legacy","title":"Old asset","customTags":["Keep"]}]})"), Assets));
	TestTrue(TEXT("Legacy tag retained"), Assets.FindChecked(TEXT("legacy")).CustomTags.Contains(TEXT("Keep")));
	TestFalse(TEXT("Reject broken JSON"), DecodeDatabase(TEXT("{"), Assets));
	TestEqual(TEXT("Failure preserves in-memory catalog"), Assets.Num(), 1);
	TestFalse(TEXT("Reject commercial numeric schema"), DecodeDatabase(TEXT(R"({"schemaVersion":2,"assets":[]})"), Assets));
	TestFalse(TEXT("Reject future schema"), DecodeDatabase(TEXT(R"({"schemaVersion":"LocalVaultCore.v99","assets":[]})"), Assets));
	TestFalse(TEXT("Reject duplicate identity"), DecodeDatabase(TEXT(R"({"assets":[{"assetId":"x"},{"assetId":"x"}]})"), Assets));
	TestTrue(TEXT("Organization round trip"), DecodeDatabase(TEXT(R"({"schemaVersion":"LocalVaultCore.v1","assets":[{"assetId":"x","customTags":["Keep"],"collections":["Project A"],"bIsWishlisted":true,"bBackupVerified":true}]})"), Assets));
	TestTrue(TEXT("Wishlist persisted"), Assets.FindChecked(TEXT("x")).bIsWishlisted);
	TestTrue(TEXT("Collection persisted"), Assets.FindChecked(TEXT("x")).Collections.Contains(TEXT("Project A")));
	TestFalse(TEXT("Reverify on restart"), Assets.FindChecked(TEXT("x")).bBackupVerified);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCoreCacheTest, "LocalVault.Core.ExcludesIncompleteFabCache",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCoreCacheTest::RunTest(const FString&)
{
	FCoreTestFiles Files;
	Files.Write(TEXT("Staging/PatchData/chunk"), TEXT("not a completed asset"));
	Files.Write(TEXT("Partial/file.partial"), TEXT("incomplete"));
	Files.Write(TEXT("Complete/file.bin"), TEXT("complete"));
	TestTrue(TEXT("Recognize BuildPatch staging"), IsBuildPatchStagingDirectory(Files.Root / TEXT("Staging")));
	TestFalse(TEXT("Partial payload excluded"), IsSafePayloadTree(Files.Root / TEXT("Partial")));
	TestTrue(TEXT("Completed payload included"), DirectoryHasCompletedFabPayload(Files.Root / TEXT("Complete")));
	TestTrue(TEXT("Completed payload safe"), IsSafePayloadTree(Files.Root / TEXT("Complete")));
	return true;
}
#endif
