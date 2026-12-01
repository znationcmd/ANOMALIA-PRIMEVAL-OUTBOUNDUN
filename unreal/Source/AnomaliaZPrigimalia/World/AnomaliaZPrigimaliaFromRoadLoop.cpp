#include "AnomaliaZPrigimaliaFromRoadLoop.h"

#include "GameFramework/Controller.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "GameFramework/MovementComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

AAnomaliaZPrigimaliaFromRoadLoop::AAnomaliaZPrigimaliaFromRoadLoop()
{
    RoadBoundary = CreateDefaultSubobject<UBoxComponent>(TEXT("RoadBoundary"));
    SetRootComponent(RoadBoundary);
    RoadBoundary->InitBoxExtent(FVector(260.f, 650.f, 350.f));
    RoadBoundary->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RoadBoundary->SetCollisionResponseToAllChannels(ECR_Ignore);
    RoadBoundary->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    RoadBoundary->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Overlap);
    RoadBoundary->SetGenerateOverlapEvents(true);
}

void AAnomaliaZPrigimaliaFromRoadLoop::BeginPlay()
{
    Super::BeginPlay();
    if (!HasAuthority() || !IsValid(ReturnPoint) ||
        UGameplayStatics::GetCurrentLevelName(this, true) != TEXT("PRIGIMALIA_FROM")) return;

    RoadBoundary->OnComponentBeginOverlap.AddDynamic(
        this, &AAnomaliaZPrigimaliaFromRoadLoop::OnRoadBoundaryEntered);
    RoadBoundary->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void AAnomaliaZPrigimaliaFromRoadLoop::OnRoadBoundaryEntered(UPrimitiveComponent*,
    AActor* OtherActor, UPrimitiveComponent* OtherComponent, int32, bool, const FHitResult&)
{
    auto* Pawn = Cast<APawn>(OtherActor);
    if (!HasAuthority() || !IsValid(Pawn) || !Pawn->IsPlayerControlled() ||
        OtherComponent != Pawn->GetRootComponent() || !IsValid(ReturnPoint)) return;

    const FVector Destination = ReturnPoint->GetActorLocation();
    const float Clearance = Pawn->GetRootComponent()->Bounds.SphereRadius + 100.f;
    for (TActorIterator<AAnomaliaZPrigimaliaFromRoadLoop> It(GetWorld()); It; ++It)
    {
        const UBoxComponent* Boundary = It->RoadBoundary;
        if (!IsValid(Boundary)) continue;
        const FVector LocalOffset = Boundary->GetComponentQuat().UnrotateVector(
            Destination - Boundary->GetComponentLocation());
        const FVector Extent = Boundary->GetScaledBoxExtent() + FVector(Clearance);
        if (FMath::Abs(LocalOffset.X) <= Extent.X && FMath::Abs(LocalOffset.Y) <= Extent.Y &&
            FMath::Abs(LocalOffset.Z) <= Extent.Z) return;
    }

    const FRotator Heading(0.f, ReturnPoint->GetActorRotation().Yaw, 0.f);
    if (!Pawn->TeleportTo(Destination, Heading, false, false)) return;
    if (UMovementComponent* Movement = Pawn->GetMovementComponent())
        Movement->StopMovementImmediately();
    if (AController* Controller = Pawn->GetController())
        Controller->SetControlRotation(Heading);
    Pawn->ForceNetUpdate();
}
