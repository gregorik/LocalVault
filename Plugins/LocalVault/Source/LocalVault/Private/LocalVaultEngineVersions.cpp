// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT

#include "LocalVaultEngineVersions.h"

#include "LocalVaultPackageInspector.h"
#include "Misc/EngineVersion.h"

namespace LocalVaultEngineVersions
{
namespace
{
/**
 * Highest EUnrealEngineObjectUE5Version written by each supported release:
 *   5.5: 1013 (ASSETREGISTRY_PACKAGEBUILDDEPENDENCIES)
 *   5.6: 1017 (OS_SUB_OBJECT_SHADOW_SERIALIZATION)
 *   5.7, 5.8, 5.9: 1018 (IMPORT_TYPE_HIERARCHIES)
 */
const FLocalVaultEngineRelease Releases[] =
{
	{ 5, 5, 1013 },
	{ 5, 6, 1017 },
	{ 5, 7, 1018 },
	{ 5, 8, 1018 },
	{ 5, 9, 1018 },
};

void ParseLabel(const FString& Label, int32& OutMajor, int32& OutMinor)
{
	FString Left;
	FString Right;
	OutMajor = 0;
	OutMinor = 0;
	if (Label.Split(TEXT("."), &Left, &Right))
	{
		LexFromString(OutMajor, *Left);
		LexFromString(OutMinor, *Right);
	}
	else
	{
		LexFromString(OutMajor, *Label);
	}
}

FString NewerThanLast()
{
	return FString::Printf(TEXT("newer than %s"), *Releases[UE_ARRAY_COUNT(Releases) - 1].Label());
}
} // namespace

TConstArrayView<FLocalVaultEngineRelease> SupportedReleases()
{
	return MakeArrayView(Releases);
}

FString RunningEngine()
{
	return FString::Printf(TEXT("%d.%d"), FEngineVersion::Current().GetMajor(), FEngineVersion::Current().GetMinor());
}

const FLocalVaultEngineRelease* FindRelease(const FString& Label)
{
	for (const FLocalVaultEngineRelease& Release : Releases)
	{
		if (Release.Label() == Label)
		{
			return &Release;
		}
	}
	return nullptr;
}

FString EarliestReleaseForObjectVersion(int32 UE5Version)
{
	for (const FLocalVaultEngineRelease& Release : Releases)
	{
		if (UE5Version <= Release.MaxUE5ObjectVersion)
		{
			return Release.Label();
		}
	}
	return NewerThanLast();
}

int32 Compare(const FString& A, const FString& B)
{
	if (A.IsEmpty() || B.IsEmpty())
	{
		return A.IsEmpty() == B.IsEmpty() ? 0 : (A.IsEmpty() ? -1 : 1);
	}
	const bool bANewer = A.StartsWith(TEXT("newer"));
	const bool bBNewer = B.StartsWith(TEXT("newer"));
	if (bANewer || bBNewer)
	{
		return bANewer == bBNewer ? 0 : (bANewer ? 1 : -1);
	}
	int32 AMajor = 0, AMinor = 0, BMajor = 0, BMinor = 0;
	ParseLabel(A, AMajor, AMinor);
	ParseLabel(B, BMajor, BMinor);
	if (AMajor != BMajor)
	{
		return AMajor < BMajor ? -1 : 1;
	}
	return AMinor == BMinor ? 0 : (AMinor < BMinor ? -1 : 1);
}

bool CanLoad(const FLocalVaultPackageInfo& Info, const FLocalVaultEngineRelease& Release)
{
	if (!Info.bValidMagic || Info.bUnversioned)
	{
		return false;
	}
	if (Info.FileVersionUE5 > Release.MaxUE5ObjectVersion)
	{
		return false;
	}
	if (Info.bSummaryComplete)
	{
		if (Info.CompatibleMajor != Release.Major)
		{
			return Info.CompatibleMajor < Release.Major;
		}
		if (Info.CompatibleMinor > Release.Minor)
		{
			return false;
		}
		if (Info.bNewerCustomVersions && Release.Label() == RunningEngine())
		{
			return false;
		}
		return true;
	}
	return Info.bTooNewForRunningEngine;
}

FString MinimumEngineFor(const FLocalVaultPackageInfo& Info)
{
	if (!Info.bValidMagic || Info.bUnversioned || (!Info.bSummaryComplete && !Info.bTooNewForRunningEngine))
	{
		return FString();
	}
	for (const FLocalVaultEngineRelease& Release : Releases)
	{
		if (CanLoad(Info, Release))
		{
			return Release.Label();
		}
	}
	return NewerThanLast();
}
} // namespace LocalVaultEngineVersions
