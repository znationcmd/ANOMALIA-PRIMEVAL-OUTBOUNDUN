"""Install the catalog landscape API over only the known legacy addon."""
import hashlib
import os
from pathlib import Path

LEGACY = {
    "Heights.h": "efb38d90179baf729df19a13e3a2a6473718630c42ed46bb7b04e0be4a8139fc",
    "Library.cpp": "5c2ef3af0a7402dbd0a5c8af6fc7ae6df28eb9920fdb64b3ed7cfe3b84cb9a4e",
}
LEGACY_HEADER = """#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AnomaliaPrimevalElevenWorldLibrary.generated.h"
UCLASS()
class ANOMALIAPRIMEVAL_API UAnomaliaPrimevalElevenWorldLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable,Category="ANOMALIA|RequestedWorlds")
 static AActor* CreateNamedWorldLandscape(const FString& MapIdentifier);
 UFUNCTION(BlueprintPure,Category="ANOMALIA|RequestedWorlds")
 static double NamedWorldHeight(const FString& MapIdentifier,double EastMeters,double NorthMeters);
};
"""
LEGACY["Library.h"] = hashlib.sha256(LEGACY_HEADER.encode()).hexdigest()


def main():
    repo = Path(__file__).resolve().parents[2]
    source = repo / "unreal/Source/AnomaliaZPrigimalia/World"
    project = Path(os.environ["ANOMALIA_CATALOG_PROJECT_ROOT"]).resolve()
    destination = (project / "Source/AnomaliaPrimeval/World").resolve()
    if project.drive.upper() != "E:" or not destination.is_relative_to(project):
        raise RuntimeError("The catalog addon must be staged inside the project on E:")
    if not destination.is_dir():
        raise RuntimeError("Original Unreal module source unavailable")
    backup = Path(os.environ["ANOMALIA_CATALOG_RUN_DIR"]) / "source-before"
    backup.mkdir()
    changes = []
    for suffix, old_hash in LEGACY.items():
        local = source / ("AnomaliaZPrigimaliaElevenWorld" + suffix)
        live = destination / ("AnomaliaPrimevalElevenWorld" + suffix)
        data = local.read_text(encoding="utf-8").replace("AnomaliaZPrigimalia", "AnomaliaPrimeval")
        data = data.replace("ANOMALIAZPRIGIMALIA", "ANOMALIAPRIMEVAL")
        old = live.read_bytes() if live.exists() else None
        if old is not None:
            normalized = old.decode("utf-8-sig").replace("\r\n", "\n")
            if normalized == data:
                continue
            accepted = {old_hash}
            if suffix == "Library.cpp":
                accepted.add("dc64eba8c36123b247e45e9ae299443afc179bdef8bba3e296549d8ab3fa25ad")
            if hashlib.sha256(normalized.encode()).hexdigest() not in accepted:
                raise RuntimeError(f"Local addon has unrecognized edits: {live.name}")
            (backup / live.name).write_bytes(old)
        changes.append((live, data))
    for live, data in changes:
        temporary = live.with_suffix(".catalog-staged")
        temporary.write_bytes(data.encode("utf-8"))
        temporary.replace(live)


if __name__ == "__main__":
    main()
