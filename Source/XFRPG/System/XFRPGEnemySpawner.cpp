#include "XFRPGEnemySpawner.h"

#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AXFRPGEnemySpawner::AXFRPGEnemySpawner(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
}

void AXFRPGEnemySpawner::BeginPlay()
{
	Super::BeginPlay();

	if (!HasAuthority())
	{
		return;
	}

	if (SpawnInterval <= 0.0f)
	{
		return;
	}

	GetWorldTimerManager().SetTimer(SpawnTimerHandle, this, &ThisClass::SpawnTick, SpawnInterval, true);
}

void AXFRPGEnemySpawner::SpawnTick()
{
	if (!HasAuthority())
	{
		return;
	}

	if (EnemyClasses.Num() == 0 || MaxAliveEnemies <= 0 || SpawnCountPerTick <= 0)
	{
		return;
	}

	CleanupDeadEntries();

	const int32 AliveCount = AliveEnemies.Num();
	if (AliveCount >= MaxAliveEnemies)
	{
		return;
	}

	FVector Center = FVector::ZeroVector;
	if (!GetSpawnCenter(Center))
	{
		return;
	}

	const int32 ToSpawn = FMath::Min(SpawnCountPerTick, MaxAliveEnemies - AliveCount);
	for (int32 i = 0; i < ToSpawn; ++i)
	{
		const TSubclassOf<ACharacter> EnemyClass = PickEnemyClass();
		if (!EnemyClass)
		{
			continue;
		}

		FVector SpawnLocation = FVector::ZeroVector;
		if (!FindSpawnLocation(Center, SpawnLocation))
		{
			continue;
		}

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = CollisionHandlingOverride;

		ACharacter* Spawned = GetWorld()->SpawnActor<ACharacter>(EnemyClass, SpawnLocation, FRotator::ZeroRotator, Params);
		if (!Spawned)
		{
			continue;
		}

		AliveEnemies.Add(Spawned);
		Spawned->OnDestroyed.AddDynamic(this, &ThisClass::HandleSpawnedEnemyDestroyed);
	}
}

void AXFRPGEnemySpawner::CleanupDeadEntries()
{
	for (auto It = AliveEnemies.CreateIterator(); It; ++It)
	{
		if (!It->IsValid())
		{
			It.RemoveCurrent();
		}
	}
}

bool AXFRPGEnemySpawner::GetSpawnCenter(FVector& OutCenter) const
{
	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn)
	{
		return false;
	}

	OutCenter = Pawn->GetActorLocation();
	return true;
}

bool AXFRPGEnemySpawner::FindSpawnLocation(const FVector& Center, FVector& OutLocation) const
{
	const float MinR = FMath::Max(0.0f, SpawnMinRadius);
	const float MaxR = FMath::Max(MinR, SpawnMaxRadius);

	const float Radius = FMath::FRandRange(MinR, MaxR);
	const float AngleDeg = FMath::FRandRange(0.0f, 360.0f);
	const FVector Dir = FVector(FMath::Cos(FMath::DegreesToRadians(AngleDeg)), FMath::Sin(FMath::DegreesToRadians(AngleDeg)), 0.0f);

	FVector Candidate = Center + Dir * Radius;
	Candidate.Z += SpawnZOffset;

	if (!bProjectToGround)
	{
		OutLocation = Candidate;
		return true;
	}

	const FVector TraceStart = Candidate + FVector(0.0f, 0.0f, GroundTraceHeight);
	const FVector TraceEnd = Candidate - FVector(0.0f, 0.0f, GroundTraceDepth);

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(XFRPGEnemySpawner_GroundTrace), false, this);

	if (GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, GroundTraceChannel, Params))
	{
		OutLocation = Hit.ImpactPoint;
		return true;
	}

	OutLocation = Candidate;
	return true;
}

TSubclassOf<ACharacter> AXFRPGEnemySpawner::PickEnemyClass() const
{
	if (EnemyClasses.Num() == 0)
	{
		return nullptr;
	}

	const int32 Index = FMath::RandRange(0, EnemyClasses.Num() - 1);
	return EnemyClasses[Index];
}

void AXFRPGEnemySpawner::HandleSpawnedEnemyDestroyed(AActor* DestroyedActor)
{
	AliveEnemies.Remove(DestroyedActor);
}

