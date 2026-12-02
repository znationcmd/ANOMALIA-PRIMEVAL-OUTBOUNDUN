#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AnomaliaZPrigimaliaElevenWorldLibrary.generated.h"
UCLASS()
class ANOMALIAZPRIGIMALIA_API UAnomaliaZPrigimaliaElevenWorldLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable,Category="ANOMALIA|RequestedWorlds")
 static AActor* CreateNamedWorldLandscape(const FString& MapIdentifier);
 UFUNCTION(BlueprintPure,Category="ANOMALIA|RequestedWorlds")
 static double NamedWorldHeight(const FString& MapIdentifier,double EastMeters,double NorthMeters);
 UFUNCTION(BlueprintCallable,Category="ANOMALIA|RequestedWorlds")
 static AActor* CreateCatalogWorldLandscape(const FString& PackagePath, int32 Width, int32 Height, int32 Seed);
 UFUNCTION(BlueprintPure,Category="ANOMALIA|RequestedWorlds")
 static double CatalogWorldHeight(int32 Seed, double EastMeters, double NorthMeters);
};
