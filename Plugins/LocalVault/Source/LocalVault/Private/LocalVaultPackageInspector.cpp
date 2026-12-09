// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT

#include "LocalVaultPackageInspector.h"

#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Serialization/CustomVersion.h"
#include "Templates/UniquePtr.h"
#include "UObject/NameTypes.h"
#include "UObject/ObjectVersion.h"
#include "UObject/PackageFileSummary.h"

namespace LocalVaultPackageInspector
{
namespace
{
constexpr uint32 PackageTag = 0x9E2A83C1u;
constexpr uint32 PackageTagSwapped = 0xC1832A9Eu;
constexpr int32 MaxNameEntries = 2 * 1000 * 1000;

struct FRawHeader
{
	uint32 Tag = 0;
	int32 LegacyFileVersion = 0;
	int32 FileVersionUE4 = 0;
	int32 FileVersionUE5 = 0;
	int32 FileVersionLicensee = 0;
	bool bComplete = false;
};

FRawHeader ReadRawHeader(FArchive& Archive)
{
	FRawHeader Header;
	const int64 Size = Archive.TotalSize();
	auto ReadInt = [&Archive, Size](int32& Out) -> bool
	{
		if (Archive.Tell() + 4 > Size)
		{
			return false;
		}
		Archive << Out;
		return !Archive.IsError();
	};

	int32 Tag = 0;
	if (!ReadInt(Tag))
	{
		return Header;
	}
	Header.Tag = static_cast<uint32>(Tag);
	if (Header.Tag != PackageTag || !ReadInt(Header.LegacyFileVersion) || Header.LegacyFileVersion >= 0)
	{
		return Header;
	}

	int32 Ignored = 0;
	if (Header.LegacyFileVersion != -4 && !ReadInt(Ignored))
	{
		return Header;
	}
	if (!ReadInt(Header.FileVersionUE4))
	{
		return Header;
	}
	if (Header.LegacyFileVersion <= -8 && !ReadInt(Header.FileVersionUE5))
	{
		return Header;
	}
	Header.bComplete = ReadInt(Header.FileVersionLicensee);
	return Header;
}

void ReadNameTable(FArchive& Archive, const FPackageFileSummary& Summary, FLocalVaultPackageInfo& Info)
{
	if (Summary.NameCount <= 0 || Summary.NameCount > MaxNameEntries || Summary.NameOffset <= 0 || Summary.NameOffset >= Archive.TotalSize())
	{
		return;
	}

	Archive.SetUEVer(Summary.GetFileVersionUE());
	Archive.SetLicenseeUEVer(Summary.GetFileVersionLicenseeUE());
	Archive.Seek(Summary.NameOffset);

	FNameEntrySerialized Entry(ENAME_LinkerConstructor);
	for (int32 Index = 0; Index < Summary.NameCount; ++Index)
	{
		Archive << Entry;
		if (Archive.IsError())
		{
			Info.Error = TEXT("Name table could not be read in full.");
			return;
		}

		const FString Name = Entry.GetPlainNameString();
		if (Name.StartsWith(TEXT("/Script/")))
		{
			FString Module = Name.Mid(8);
			int32 Dot = INDEX_NONE;
			if (Module.FindChar(TEXT('.'), Dot))
			{
				Module.LeftInline(Dot);
			}
			if (!Module.IsEmpty())
			{
				Info.ScriptModules.AddUnique(Module);
			}
		}
	}
}

void CompareCustomVersions(const FPackageFileSummary& Summary, FLocalVaultPackageInfo& Info)
{
	for (const FCustomVersion& Version : Summary.GetCustomVersionContainer().GetAllVersions())
	{
		const TOptional<FCustomVersion> Current = FCurrentCustomVersions::Get(Version.Key);
		if (!Current.IsSet())
		{
			++Info.UnknownCustomVersionCount;
		}
		else if (Version.Version > Current->Version)
		{
			Info.bNewerCustomVersions = true;
		}
	}
}
} // namespace

bool IsPackageExtension(const FString& Path)
{
	const FString Extension = FPaths::GetExtension(Path);
	return Extension.Equals(TEXT("uasset"), ESearchCase::IgnoreCase) || Extension.Equals(TEXT("umap"), ESearchCase::IgnoreCase);
}

bool HasPackageMagic(const FString& Path)
{
	TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path));
	if (!Reader || Reader->TotalSize() < 4)
	{
		return false;
	}
	uint32 Tag = 0;
	*Reader << Tag;
	return Tag == PackageTag || Tag == PackageTagSwapped;
}

FLocalVaultPackageInfo Inspect(const FString& PackagePath)
{
	TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*PackagePath));
	if (!Reader)
	{
		FLocalVaultPackageInfo Info;
		Info.Error = TEXT("The file could not be opened.");
		return Info;
	}
	return InspectArchive(*Reader);
}

FLocalVaultPackageInfo InspectArchive(FArchive& Archive)
{
	FLocalVaultPackageInfo Info;
	Info.bReadable = true;

	const FRawHeader Raw = ReadRawHeader(Archive);
	if (Raw.Tag == PackageTagSwapped)
	{
		Info.bValidMagic = true;
		Info.Error = TEXT("Byte-swapped package (cooked for a big-endian platform).");
		return Info;
	}
	if (Raw.Tag != PackageTag)
	{
		Info.Error = TEXT("Not an Unreal package: missing package magic tag.");
		return Info;
	}

	Info.bValidMagic = true;
	Info.LegacyFileVersion = Raw.LegacyFileVersion;
	Info.FileVersionUE4 = Raw.FileVersionUE4;
	Info.FileVersionUE5 = Raw.FileVersionUE5;

	if (!Raw.bComplete)
	{
		Info.Error = Raw.LegacyFileVersion >= 0
			? TEXT("Pre-UE4 package format.")
			: TEXT("The package header is truncated.");
		return Info;
	}

	if (Raw.FileVersionUE4 == 0 && Raw.FileVersionUE5 == 0 && Raw.FileVersionLicensee == 0)
	{
		Info.bUnversioned = true;
		Info.Error = TEXT("Unversioned (cooked) package. The editor cannot load cooked content.");
		return Info;
	}

	Info.bTooNewForRunningEngine = Raw.FileVersionUE4 > GPackageFileUEVersion.FileVersionUE4
		|| Raw.FileVersionUE5 > GPackageFileUEVersion.FileVersionUE5;
	if (Info.bTooNewForRunningEngine)
	{
		return Info;
	}

	Archive.Seek(0);
	FPackageFileSummary Summary;
	Archive << Summary;
	if (Archive.IsError())
	{
		Info.Error = TEXT("The package summary could not be read.");
		return Info;
	}
	if (Summary.GetFileVersionUE().FileVersionUE4 == 0 && Raw.FileVersionUE4 != 0)
	{
		Info.bTooNewForRunningEngine = true;
		return Info;
	}

	Info.bSummaryComplete = true;
	Info.CompatibleMajor = Summary.CompatibleWithEngineVersion.GetMajor();
	Info.CompatibleMinor = Summary.CompatibleWithEngineVersion.GetMinor();
	Info.CompatiblePatch = Summary.CompatibleWithEngineVersion.GetPatch();
	Info.SavedMajor = Summary.SavedByEngineVersion.GetMajor();
	Info.SavedMinor = Summary.SavedByEngineVersion.GetMinor();
	Info.SavedPatch = Summary.SavedByEngineVersion.GetPatch();
	CompareCustomVersions(Summary, Info);
	ReadNameTable(Archive, Summary, Info);
	return Info;
}
} // namespace LocalVaultPackageInspector
