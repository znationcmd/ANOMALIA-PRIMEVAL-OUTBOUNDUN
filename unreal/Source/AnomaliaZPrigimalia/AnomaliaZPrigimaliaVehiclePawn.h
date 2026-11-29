#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "AnomaliaZPrigimaliaVehicleCatalog.h"
#include "AnomaliaZPrigimaliaVehiclePawn.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UStaticMesh;
class USpringArmComponent;
class UCameraComponent;
class UFloatingPawnMovement;
class UAnomaliaZPrigimaliaTransportMovement;
class AAnomaliaZPrigimaliaSurvivor;
class AController;
class AAnomaliaZPrigimaliaRailCarriage;
class AAnomaliaZPrigimaliaRailTrack;
class USceneComponent;

/** Replicated, possessable prototype. Final Chaos wheel/flight/naval physics remain separate work. */
UCLASS(Blueprintable)
class ANOMALIAZPRIGIMALIA_API AAnomaliaZPrigimaliaVehiclePawn : public APawn
{
    GENERATED_BODY()

public:
    AAnomaliaZPrigimaliaVehiclePawn();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="ANOMALIA|Vehicle")
    TObjectPtr<USphereComponent> Collision;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="ANOMALIA|Vehicle")
    TObjectPtr<UStaticMeshComponent> Body;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="ANOMALIA|Vehicle")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="ANOMALIA|Vehicle")
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="ANOMALIA|Vehicle")
    TObjectPtr<UFloatingPawnMovement> Movement;

    UPROPERTY(ReplicatedUsing=OnRep_VehicleId, EditAnywhere, BlueprintReadOnly, Category="ANOMALIA|Vehicle")
    FName VehicleId = FName(TEXT("car"));

    /** Authored map art override; uses the existing movement, fuel and interaction systems. */
    UPROPERTY(ReplicatedUsing=OnRep_VehicleId, EditInstanceOnly, BlueprintReadOnly, Category="ANOMALIA|Vehicle")
    TObjectPtr<UStaticMesh> PresentationMeshOverride;
    /** Mesh forward-axis correction, independent of the authoritative vehicle heading. */
    UPROPERTY(ReplicatedUsing=OnRep_VehicleId, EditInstanceOnly, BlueprintReadOnly, Category="ANOMALIA|Vehicle")
    float PresentationYawDegrees=0.f;

    /** Flight/naval/rail movement; deliberately separate from legacy ground movement. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="ANOMALIA|Vehicle")
    TObjectPtr<UAnomaliaZPrigimaliaTransportMovement> TransportMovement;

    /** Trusted map configuration. Assignment remains proximity-checked on the server. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="ANOMALIA|Rail")
    TObjectPtr<AAnomaliaZPrigimaliaRailTrack> InitialRailTrack;
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="ANOMALIA|Rail", meta=(ClampMin="0"))
    float InitialRailDistanceCm=0;

    /** Set its local transform to the real cockpit/helm once the vehicle mesh is integrated. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="ANOMALIA|Vehicle")
    TObjectPtr<UCameraComponent> InteriorCamera;

    /** Set only for a model whose physical door, seat and exit were authored and checked. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="ANOMALIA|Vehicle|Crew")
    bool bUseAuthoredDriverPoints=false;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="ANOMALIA|Vehicle|Crew")
    TObjectPtr<USceneComponent> DriverEntryPoint;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="ANOMALIA|Vehicle|Crew")
    TObjectPtr<USceneComponent> DriverSeatPoint;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="ANOMALIA|Vehicle|Crew")
    TObjectPtr<USceneComponent> DriverExitPoint;

    /** Server-side geometry checks used both before possession and on exit. */
    bool CanEnterFrom(const AAnomaliaZPrigimaliaSurvivor* Survivor) const;
    bool FindSafeDriverExit(const AAnomaliaZPrigimaliaSurvivor* Survivor, FVector& Location, FString* Diagnostics=nullptr) const;

    virtual UPawnMovementComponent* GetMovementComponent() const override;
    virtual void UnPossessed() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    /** Server-owned fuel percentage. Replicated to passengers/UI and never writable by clients. */
    UPROPERTY(ReplicatedUsing=OnRep_Fuel, VisibleAnywhere, BlueprintReadOnly, Category="ANOMALIA|Vehicle|Fuel")
    float FuelPercent = 100.f;

    /** Fuel use per second at full throttle. Tunable on each vehicle Blueprint. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="ANOMALIA|Vehicle|Fuel", meta=(ClampMin="0.0", ClampMax="10.0"))
    float FuelConsumptionPerSecond = 0.045f;

    /** Server-only per-instance tuning, never set by an untrusted client. */
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="ANOMALIA|Vehicle|Tuning")
    bool ConfigureRuntimeTuning(float InitialFuelPercent, float ConsumptionPerSecond, float NewSpeedMultiplier);

    UPROPERTY(ReplicatedUsing=OnRep_Tuning, VisibleAnywhere, BlueprintReadOnly, Category="ANOMALIA|Vehicle|Tuning")
    float SpeedMultiplier = 1.f;

    /** Authoritative refuel; must only be called by trusted server logic. */
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="ANOMALIA|Vehicle|Fuel")
    bool RefuelOnServer(float AmountPercent);

    UFUNCTION(BlueprintPure, Category="ANOMALIA|Vehicle|Fuel")
    bool HasFuel() const { return FuelPercent > KINDA_SMALL_NUMBER; }

    UFUNCTION(BlueprintImplementableEvent, Category="ANOMALIA|Vehicle|Fuel")
    void OnFuelChanged(float NewFuelPercent);

    /** Only the server may select a vehicle type. */
    UFUNCTION(BlueprintCallable, Category="ANOMALIA|Vehicle")
    virtual bool ConfigureVehicle(FName NewVehicleId);

    UFUNCTION(BlueprintPure, Category="ANOMALIA|Vehicle")
    FAnomaliaZPrigimaliaVehicleDefinition GetVehicleDefinition() const;

    /** Called only on server after range and occupancy checks. */
    bool EnterVehicle(AController* DriverController, AAnomaliaZPrigimaliaSurvivor* Survivor);

    UFUNCTION(BlueprintPure, Category="ANOMALIA|Vehicle")
    bool HasDriver() const;
    bool HasAvailableCrewSeat() const;
    bool IsPassenger(const AAnomaliaZPrigimaliaSurvivor* Survivor) const;
    bool ExitPassenger(AAnomaliaZPrigimaliaSurvivor* Survivor);

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="ANOMALIA|Vehicle|Crew")
    FVector PassengerSeatOffset = FVector(-70.f, 0.f, 65.f);

    /** Passenger offsets relative to the vehicle root, starting at seat zero. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="ANOMALIA|Vehicle|Crew")
    TArray<FVector> PassengerSeatOffsets;
    AAnomaliaZPrigimaliaSurvivor* GetStoredDriverSurvivor() const;
    void InputPause();

    /** Trusted server controls, also used by native physical driving validation. */
    bool SetDriverControlsOnServer(AController* Driver, float Throttle, float Steering, float Brake);
    bool ExitDriverOnServer(AController* Driver);

    UFUNCTION(BlueprintImplementableEvent, Category="ANOMALIA|Vehicle")
    void OnVehicleConfigured(const FAnomaliaZPrigimaliaVehicleDefinition& Definition);

    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
    virtual void BeginPlay() override;
    virtual bool UsesPhysicsRoadSimulation() const { return false; }
    virtual bool IsEngineProvidingPower() const { return true; }
    virtual bool IsDriveReady() const { return true; }
    virtual bool CanDriverExitNow() const { return true; }
    virtual FVector GetDriverExitVelocity() const { return FVector::ZeroVector; }
    virtual float GetExpectedSupportFloorZ() const;
    virtual void SimulateRoadDrive(float DeltaSeconds, float Throttle, float Steering, float Brake,
        bool bPowered, bool bDriverMissing);

    UFUNCTION()
    void OnRep_VehicleId();

    UFUNCTION()
    void OnRep_Fuel();

    UFUNCTION()
    void OnRep_Tuning();

    UFUNCTION(Server, Unreliable)
    void ServerSetControls(float Forward, float Steering);

    UFUNCTION(Server, Unreliable)
    void ServerSetTransportControls(float Forward, float Steering, float Pitch, float Roll, float Vertical, float Brake);

    void InputPitch(float Value);
    void InputRoll(float Value);
    void InputVertical(float Value);
    void InputBrake(float Value);
    void InputCamera();
    void InputTurn(float Value);
    void InputLookUp(float Value);
    void InputForward(float Value);
    void InputSteering(float Value);
    void InputExitVehicle();

    UFUNCTION(Server, Reliable)
    void ServerExitVehicle();

private:
    int32 FindAvailablePassengerSeat() const;
    FVector GetPassengerSeatOffset(int32 Seat) const;
    void ReleasePassenger(AAnomaliaZPrigimaliaSurvivor* Survivor, const FVector* ExitLocation = nullptr);
    TMap<int32, TWeakObjectPtr<AAnomaliaZPrigimaliaSurvivor>> Passengers;
    TWeakObjectPtr<AAnomaliaZPrigimaliaSurvivor> ParkedSurvivor;
    float ForwardAxis = 0.f;
    float SteeringAxis = 0.f;
    float PitchAxis = 0.f;
    float RollAxis = 0.f;
    float VerticalAxis = 0.f;
    float BrakeAxis = 0.f;
    float ControlSendElapsed = 0.f;
    double LastControlReceived = -1;
    TWeakObjectPtr<UStaticMesh> AutomaticModel;
    FTransform OriginalBodyTransform;
    float OriginalCameraDistance=650.f;
    bool bPresentationCaptured=false;
    UPROPERTY(Transient)
    TArray<TObjectPtr<AAnomaliaZPrigimaliaRailCarriage>> MetroCoaches;
    void UpdateMetroCoaches();
    void RefreshVehicleVisual();
    void ClearControls();
    void ApplyDefinition();
};
