// Fill out your copyright notice in the Description page of Project Settings.


#include "ShootingRangeManager.h"

#include "ShootingTargetBase.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
AShootingRangeManager::AShootingRangeManager()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// Create Box Trigger 
	RangeTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("RangeTrigger"));
	RootComponent = RangeTrigger;

	//  Collision setting
	RangeTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	RangeTrigger->SetCollisionObjectType(ECC_WorldDynamic);
	RangeTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	RangeTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	RangeTrigger->SetGenerateOverlapEvents(true);

}

// Called when the game starts or when spawned
void AShootingRangeManager::BeginPlay()
{
	Super::BeginPlay();

	// Overlap Binding
	RangeTrigger->OnComponentBeginOverlap.AddDynamic(
		this,
		&AShootingRangeManager::OnRangeBeginOverlap
	);

	RangeTrigger->OnComponentEndOverlap.AddDynamic(
		this,
		&AShootingRangeManager::OnRangeEndOverlap
	);
	
}

// Called every frame
void AShootingRangeManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AShootingRangeManager::OnRangeBeginOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	// ignore if shooting range already active
	if (bRangeActive) return;

	// Check is Player overlap
	APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn) return;

	bRangeActive = true;
	bRangeFinished = false;
	bIsReadyPhase = true;

	StartReady();

	UE_LOG(LogTemp, Log, TEXT("Entered Shooting Range (Ready)"));
	//UE_LOG(LogTemp, Log, TEXT("Entered Shooting Range"));
}

void AShootingRangeManager::OnRangeEndOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex)
{
	APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn)
		return;

	bRangeActive = false;

	EndRange();

	UE_LOG(LogTemp, Log, TEXT("Left Shooting Range"));
}

void AShootingRangeManager::StartReady()
{
	// Clear Timer
	GetWorld()->GetTimerManager().ClearTimer(ReadyTimerHandle);
	GetWorld()->GetTimerManager().ClearTimer(TimeLimitHandle);

	bIsReadyPhase = true;

	// Call HandleReadyFinished after readyTime 
	GetWorld()->GetTimerManager().SetTimer(
		ReadyTimerHandle,
		this,
		&AShootingRangeManager::HandleReadyFinished,
		ReadyTime,
		false
	);

	UE_LOG(LogTemp, Log, TEXT("Ready started: %.1f sec"), ReadyTime);
}

void AShootingRangeManager::HandleReadyFinished()
{
	// Player go out when ready or end state -> do not start
	if (!bRangeActive || bRangeFinished)
		return;

	bIsReadyPhase = false;

	// shoot start
	StartRange();

	UE_LOG(LogTemp, Log, TEXT("Ready finished -> Start shooting!"));
}

void AShootingRangeManager::StartRange()
{
	if (!bRangeActive || bRangeFinished) return;
	if (bIsReadyPhase) return;
	
	bRangeFinished = false;
	Score = 0;
	RegisteredTargets.Empty();

	// 레벨 안의 모든 ShootingTargetBase 찾기
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AShootingTargetBase::StaticClass(), FoundActors);

	for (AActor* Actor : FoundActors)
	{
		AShootingTargetBase* Target = Cast<AShootingTargetBase>(Actor);
		if (Target)
		{
			RegisteredTargets.Add(Target);

			// OnTargetHit binding
			Target->OnTargetHit.RemoveDynamic(this, &AShootingRangeManager::HandleTargetHit);
			Target->OnTargetHit.AddDynamic(this, &AShootingRangeManager::HandleTargetHit);
		}
	}

	// Time Attack mode
	if (bUseTimeLimit && TimeLimit > 0.f)
	{
		GetWorld()->GetTimerManager().ClearTimer(TimeLimitHandle);
		GetWorld()->GetTimerManager().SetTimer(
			TimeLimitHandle,
			this,
			&AShootingRangeManager::HandleTimeUp,
			TimeLimit,
			false
		);
	}

	UE_LOG(LogTemp, Log, TEXT("Shooting Range Started. Targets: %d"), RegisteredTargets.Num());
}
void AShootingRangeManager::HandleTargetHit(AShootingTargetBase* HitTarget)
{
	if (!bRangeActive || bRangeFinished || bIsReadyPhase)
	{
		return;
	}
	Score++;

	UE_LOG(LogTemp, Log, TEXT("Target Hit! Score: %d"), Score);

	// TODO: UMG UI Update, etc
}

void AShootingRangeManager::HandleTimeUp()
{
	if (bRangeFinished) return;
	
	bRangeFinished = true;
	bRangeActive = false;
	bIsReadyPhase = false;

	GetWorld()->GetTimerManager().ClearTimer(ReadyTimerHandle);
	GetWorld()->GetTimerManager().ClearTimer(TimeLimitHandle);

	for (AShootingTargetBase* Target : RegisteredTargets)
	{
		if (Target)
		{
			Target->OnTargetHit.RemoveDynamic(this, &AShootingRangeManager::HandleTargetHit);
		}
	}
	
	UE_LOG(LogTemp, Log, TEXT("Time up! Final Score: %d"), Score);

}

void AShootingRangeManager::EndRange()
{
	// Clear all timer
	GetWorld()->GetTimerManager().ClearTimer(ReadyTimerHandle);
	GetWorld()->GetTimerManager().ClearTimer(TimeLimitHandle);

	bIsReadyPhase = false;

	UE_LOG(LogTemp, Log, TEXT("Range Ended. Final Score: %d"), Score);
}
