// Fill out your copyright notice in the Description page of Project Settings.


#include "ShootingTargetBase.h"

// Sets default values
AShootingTargetBase::AShootingTargetBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AShootingTargetBase::BeginPlay()
{
	Super::BeginPlay();
	InitialRotation = GetActorRotation();
	InitialLocation = GetActorLocation();

	//Random Offset
	MoveTimeOffset = FMath::FRandRange(0.0f, 1000.0f);

	// For test
	//OnHitTarget();

	DefaultHorizontalMoveSpeed = HorizontalMoveSpeed;
	DefaultRotationSpeed = rotationSpeed;
}

// Called every frame
void AShootingTargetBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	if (bIsStandingUp)
	{
		FRotator Current = GetActorRotation();
		// rotationSpeed
		FRotator NewRot = FMath::RInterpTo(Current, TargetRotation, DeltaTime, rotationSpeed);

		SetActorRotation(NewRot);

		// snapping
		if (NewRot.Equals(TargetRotation, 0.1f))
		{
			SetActorRotation(TargetRotation);
			bIsStandingUp = false;
			bIsDown = false;
		}
	}

	if (bEnableHorizontalMove)
	{
		// time
		float Time = GetWorld()->GetTimeSeconds() + MoveTimeOffset;

		// -1 ~ 1 sine value
		float SineValue = FMath::Sin(Time * HorizontalMoveSpeed);

	
		FVector RightDir = GetActorRightVector();

		FVector NewLocation = InitialLocation + RightDir * (SineValue * HorizontalMoveRange);
		SetActorLocation(NewLocation);
	}
}

void AShootingTargetBase::OnHitTarget()
{
	
	if (bIsDown || bIsStandingUp)
	{
		return;
	}
	
	bIsDown = true;
	
	FlipDown();

	OnTargetHit.Broadcast(this);

	// Stop Auto Stand up
	if (!bAutoStandUp) return;
	
	// 일정 시간 후 다시 세우기
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			StandUpTimerHandle,
			this,
			&AShootingTargetBase::HandleStandUp,
			timer,
			false
		);
	}
}


void AShootingTargetBase::HandleStandUp()
{
	FlipUp();
	//bIsDown = false;
}

void AShootingTargetBase::FlipDown_Implementation()
{
	// For Default Action for StaticMesh 
	FRotator NewRot = GetActorRotation();
	NewRot.Pitch -= 80.f;
	SetActorRotation(NewRot);
}

void AShootingTargetBase::FlipUp_Implementation()
{
	// Undo Flip
	/*FRotator NewRot = GetActorRotation();
	NewRot.Pitch += 85.f;
	SetActorRotation(NewRot);*/

	TargetRotation = InitialRotation;
	bIsStandingUp = true;
}

void AShootingTargetBase::SetHorizontalMoveEnabled(bool bEnable)
{
	bEnableHorizontalMove = bEnable;

	if (!bEnable)
	{
		// when off, reset location
		SetActorLocation(InitialLocation);
	}
}

void AShootingTargetBase::ForceDown()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StandUpTimerHandle);
	}

	bIsStandingUp = false;
	bIsDown = true;

	FlipDown();
}

void AShootingTargetBase::ForceUp()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StandUpTimerHandle);
	}

	
	TargetRotation = InitialRotation;
	bIsStandingUp = true;
	bIsDown = true;
	FlipUp();
}

void AShootingTargetBase::StopAll()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StandUpTimerHandle);
	}
	SetHorizontalMoveEnabled(false);
}

void AShootingTargetBase::ApplySpeedMultiplier(float Mult)
{
	HorizontalMoveSpeed = DefaultHorizontalMoveSpeed * Mult;
	rotationSpeed = DefaultRotationSpeed * Mult;
}

void AShootingTargetBase::ResetSpeed()
{
	HorizontalMoveSpeed = DefaultHorizontalMoveSpeed;
	rotationSpeed = DefaultRotationSpeed;
}