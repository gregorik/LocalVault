// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"

class FArchive;

/** Header-level facts read from a single .uasset/.umap without loading UObjects. */
struct FLocalVaultPackageInfo
{
	bool bReadable = false;
	bool bValidMagic = false;
	bool bTooNewForRunningEngine = false;
	bool bSummaryComplete = false;
	bool bUnversioned = false;
	bool bNewerCustomVersions = false;
	int32 UnknownCustomVersionCount = 0;

	int32 LegacyFileVersion = 0;
	int32 FileVersionUE4 = 0;
	int32 FileVersionUE5 = 0;

	int32 CompatibleMajor = 0;
	int32 CompatibleMinor = 0;
	int32 CompatiblePatch = 0;
	int32 SavedMajor = 0;
	int32 SavedMinor = 0;
	int32 SavedPatch = 0;

	/** Module names discovered from "/Script/<Module>" entries in the package name table. */
	TArray<FString> ScriptModules;
	FString Error;
};

namespace LocalVaultPackageInspector
{
	bool IsPackageExtension(const FString& Path);
	bool HasPackageMagic(const FString& Path);
	FLocalVaultPackageInfo Inspect(const FString& PackagePath);
	FLocalVaultPackageInfo InspectArchive(FArchive& Archive);
}
