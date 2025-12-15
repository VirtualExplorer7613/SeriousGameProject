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

	ReadyTime = 3.0f;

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
	if (!GetWorld()) return;


	if (GetNetMode() == NM_DedicatedServer)
	{
		UE_LOG(LogTemp, Warning, TEXT("DedicatedServer: skip UI"));
		return;
	}

	if (ReadyCountdownWidget)
	{
		ReadyCountdownWidget->RemoveFromParent();
		ReadyCountdownWidget = nullptr;
	}
	
	// Clear Timer
	GetWorld()->GetTimerManager().ClearTimer(ReadyTimerHandle);
	GetWorld()->GetTimerManager().ClearTimer(TimeLimitHandle);

	bIsReadyPhase = true;

	/*if (ReadyCountdownWidgetClass)
	{
		ReadyCountdownWidget = CreateWidget<UUserWidget>(
			GetWorld(), ReadyCountdownWidgetClass);

		UE_LOG(LogTemp, Warning, TEXT("CreateWidget result: %s"),
	 ReadyCountdownWidget ? TEXT("SUCCESS") : TEXT("FAILED"));

		if (ReadyCountdownWidget)
		{
			ReadyCountdownWidget->AddToViewport(999);
			UE_LOG(LogTemp, Warning, TEXT("Added to viewport"));
			ReadyCountdownWidget->SetVisibility(ESlateVisibility::Visible);
			ReadyCountdownWidget->SetIsEnabled(true);
			ReadyCountdownWidget->SetRenderOpacity(1.0f);

			// "READY"
			UFunction* Func = ReadyCountdownWidget->FindFunction(TEXT("SetCountdownText"));
			if (Func)
			{
				struct { FText Text; } Param;
				Param.Text = FText::FromString(TEXT("READY"));
				ReadyCountdownWidget->ProcessEvent(Func, &Param);
			}
		}
	}
	*/

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->IsLocalController())
	{
		UE_LOG(LogTemp, Warning, TEXT("No Local PlayerController -> skip UI"));
	}
	else if (ReadyCountdownWidgetClass)
	{
		ReadyCountdownWidget = CreateWidget<UUserWidget>(PC, ReadyCountdownWidgetClass);

		UE_LOG(LogTemp, Warning, TEXT("CreateWidget result: %s"),
			ReadyCountdownWidget ? TEXT("SUCCESS") : TEXT("FAILED"));

		if (ReadyCountdownWidget)
		{
			ReadyCountdownWidget->AddToViewport(999);
			UE_LOG(LogTemp, Warning, TEXT("Added to viewport"));

			ReadyCountdownWidget->SetVisibility(ESlateVisibility::Visible);
			ReadyCountdownWidget->SetIsEnabled(true);
			ReadyCountdownWidget->SetRenderOpacity(1.0f);

			// "READY"
			UFunction* Func = ReadyCountdownWidget->FindFunction(TEXT("SetCountdownText"));
			if (Func)
			{
				struct { FText Text; } Param;
				Param.Text = FText::FromString(TEXT("READY"));
				ReadyCountdownWidget->ProcessEvent(Func, &Param);
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("SetCountdownText not found in widget BP"));
			}
		}
	}
		
	// Call HandleReadyFinished every Second
	GetWorld()->GetTimerManager().SetTimer(
		ReadyTimerHandle,
		this,
		&AShootingRangeManager::HandleReadyFinished,
		1.0f,
		true   // loop
	);

	/*
	// Call HandleReadyFinished after readyTime 
	GetWorld()->GetTimerManager().SetTimer(
		ReadyTimerHandle,
		this,
		&AShootingRangeManager::HandleReadyFinished,
		ReadyTime,
		false
	);
	*/

	UE_LOG(LogTemp, Log, TEXT("Ready started: %.1f sec"), ReadyTime);
}

void AShootingRangeManager::HandleReadyFinished()
{
	// Player go out when ready or end state -> do not start
	if (!bRangeActive || bRangeFinished)
		return;

	//bIsReadyPhase = false;


	if (ReadyTime > 0.f)
	{
		// Count (3,2,1)
		if (ReadyCountdownWidget)
		{
			UFunction* Func = ReadyCountdownWidget->FindFunction(TEXT("SetCountdownText"));
			if (Func)
			{
				struct { FText Text; } Param;
				Param.Text = FText::AsNumber(FMath::CeilToInt(ReadyTime));
				ReadyCountdownWidget->ProcessEvent(Func, &Param);
			}
		}

		ReadyTime -= 1.0f;
	}
	else
	{
		// SHOOT!
		if (ReadyCountdownWidget)
		{
			UFunction* Func = ReadyCountdownWidget->FindFunction(TEXT("SetCountdownText"));
			if (Func)
			{
				struct { FText Text; } Param;
				Param.Text = FText::FromString(TEXT("SHOOT!"));
				ReadyCountdownWidget->ProcessEvent(Func, &Param);
			}
		}

		// Ready timer out
		GetWorld()->GetTimerManager().ClearTimer(ReadyTimerHandle);

		// Remove UI  + Shooting Start
		FTimerHandle TempHandle;
		GetWorld()->GetTimerManager().SetTimer(
			TempHandle,
			[this]()
			{
				if (ReadyCountdownWidget)
				{
					ReadyCountdownWidget->RemoveFromParent();
					ReadyCountdownWidget = nullptr;
				}

				bIsReadyPhase = false;
				// Shoot start!
				StartRange();
			},
			1.0f,
			false
		);
	}

	/*
	// shoot start
	StartRange();

	UE_LOG(LogTemp, Log, TEXT("Ready finished -> Start shooting!"));*/
}

void AShootingRangeManager::StartRange()
{
	ResetWaveState();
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

	ForceAllTargetsDownAndStop();
	
	ShowScoreUI();
	UpdateScoreUI();

	TimeLeft = bUseTimeLimit ? FMath::CeilToInt(TimeLimit) : 0.f;
	UpdateTimeUI();
	CheckGoalReached();

	ClearResultText();
	StartTimeTick();
	
	StartNewWave();
 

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
	Score= Score+100;
	UpdateScoreUI();
	CheckGoalReached();

	UE_LOG(LogTemp, Log, TEXT("Target Hit! Score: %d"), Score);

	if (HitTarget)
	{
		CurrentWaveTargets.Remove(HitTarget);
	}

	if (CurrentWaveTargets.Num() == 0)
	{
		// Next Wave
		GetWorld()->GetTimerManager().ClearTimer(NextWaveHandle);
		GetWorld()->GetTimerManager().SetTimer(
			NextWaveHandle,
			this,
			&AShootingRangeManager::StartNewWave,
			NextWaveDelay,
			false
		);
	}
}

void AShootingRangeManager::HandleTimeUp()
{
	if (bRangeFinished) return;
	
	bRangeFinished = true;
	bRangeActive = false;
	bIsReadyPhase = false;

	GetWorld()->GetTimerManager().ClearTimer(ReadyTimerHandle);
	GetWorld()->GetTimerManager().ClearTimer(TimeLimitHandle);
	GetWorld()->GetTimerManager().ClearTimer(TimeTickHandle);

	ForceAllTargetsDownAndStop();

	for (AShootingTargetBase* Target : RegisteredTargets)
	{
		if (Target)
		{
			Target->OnTargetHit.RemoveDynamic(this, &AShootingRangeManager::HandleTargetHit);
		}
	}
	
	UE_LOG(LogTemp, Log, TEXT("Time up! Final Score: %d"), Score);

	if (bUseGoalScore)
	{
		if (Score >= GoalScore)
		{
			SetResultColor(FLinearColor::Green);
			UpdateResultText(FText::FromString(TEXT("You Win!")));
		}
		else
		{
			SetResultColor(FLinearColor::Red);
			UpdateResultText(FText::FromString(TEXT("Not enough score\n Try Again!")));
		}
	}

}

void AShootingRangeManager::EndRange()
{
	// Clear all timer
	GetWorld()->GetTimerManager().ClearTimer(ReadyTimerHandle);
	GetWorld()->GetTimerManager().ClearTimer(TimeLimitHandle);
	GetWorld()->GetTimerManager().ClearTimer(TimeTickHandle);
	GetWorld()->GetTimerManager().ClearTimer(NextWaveHandle);

	if (ReadyCountdownWidget)
	{
		ReadyCountdownWidget->RemoveFromParent();
		ReadyCountdownWidget = nullptr;
	}
	
	bIsReadyPhase = false;

	UE_LOG(LogTemp, Log, TEXT("Range Ended. Final Score: %d"), Score);
	
	ForceAllTargetsDownAndStop();
	ClearResultText();
	HideScoreUI();
}


void AShootingRangeManager::ShowScoreUI()
{
	if (!GetWorld()) return;
	if (GetNetMode() == NM_DedicatedServer) return;

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->IsLocalController()) return;

	// 이미 있으면 중복 생성 방지
	if (ScoreWidget)
	{
		UpdateScoreUI();
		return;
	}

	if (!ScoreWidgetClass) return;

	ScoreWidget = CreateWidget<UUserWidget>(PC, ScoreWidgetClass);
	if (!ScoreWidget) return;

	ScoreWidget->AddToViewport(50);
	ScoreWidget->SetVisibility(ESlateVisibility::Visible);
	ScoreWidget->SetIsEnabled(true);

	UpdateScoreUI();
}

void AShootingRangeManager::UpdateScoreUI()
{
	if (!ScoreWidget) return;

	UFunction* Func = ScoreWidget->FindFunction(TEXT("SetScoreText"));
	if (!Func) return;

	struct { FText Text; } Param;
	//Param.Text = FText::FromString(FString::Printf(TEXT("%d"), Score));
	Param.Text = bUseGoalScore
	? FText::FromString(FString::Printf(TEXT("%d / %d"), Score, GoalScore))
	: FText::FromString(FString::Printf(TEXT("%d"), Score));

	ScoreWidget->ProcessEvent(Func, &Param);
}

void AShootingRangeManager::HideScoreUI()
{
	if (ScoreWidget)
	{
		ScoreWidget->RemoveFromParent();
		ScoreWidget = nullptr;
	}
}

void AShootingRangeManager::UpdateTimeUI()
{
	if (!ScoreWidget) return;
	if (!bUseTimeLimit) return;

	UFunction* Func = ScoreWidget->FindFunction(TEXT("SetTimeText"));
	if (!Func) return;

	struct { FText Text; } Param;
	Param.Text = FText::FromString(
		FString::Printf(TEXT("Time : %.2f"), TimeLeft)
	);

	ScoreWidget->ProcessEvent(Func, &Param);
}

void AShootingRangeManager::StartTimeTick()
{
	if (!GetWorld()) return;
	
	GetWorld()->GetTimerManager().ClearTimer(TimeTickHandle);

	if (!bUseTimeLimit || TimeLimit <= 0.f) return;
	
	GetWorld()->GetTimerManager().SetTimer(
		TimeTickHandle,
		this,
		&AShootingRangeManager::HandleTimeTick,
		0.01f,
		true
	);
}

void AShootingRangeManager::HandleTimeTick()
{
	if (!bRangeActive || bRangeFinished || bIsReadyPhase) return;

	TimeLeft = FMath::Max(0.f, TimeLeft - 0.01f);
	UpdateTimeUI();
	
	// UI refresh=> check 0
	if (TimeLeft <= 0.f)
	{
		GetWorld()->GetTimerManager().ClearTimer(TimeTickHandle);
		HandleTimeUp();
	}
}

void AShootingRangeManager::ForceAllTargetsDownAndStop()
{
	for (AShootingTargetBase* T : RegisteredTargets)
	{
		if (!T) continue;
		
		T->ResetSpeed();
		T->bAutoStandUp = false;   // Wave => no auto stand up
		T->StopAll();          
		T->ForceDown();
	}
}

void AShootingRangeManager::StartNewWave()
{
	WaveIndex++;
	const float Mult = GetCurrentWaveMultiplier();
	
	if (!bRangeActive || bRangeFinished) return;

	CurrentWaveTargets.Empty();

	// if RegisteredTargets<x or x> RegisteredTargets => clamp)
	const int32 Total = RegisteredTargets.Num();
	if (Total <= 0) return;

	const int32 MinN = FMath::Clamp(MinTargetsPerWave, 1, Total);
	const int32 MaxN = FMath::Clamp(MaxTargetsPerWave, MinN, Total);
	const int32 SpawnCount = FMath::RandRange(MinN, MaxN);
	
	TArray<AShootingTargetBase*> Shuffled = RegisteredTargets;
	for (int32 i = 0; i < Shuffled.Num(); ++i)
	{
		int32 SwapIdx = FMath::RandRange(i, Shuffled.Num() - 1);
		Shuffled.Swap(i, SwapIdx);
	}

	for (int32 i = 0; i < SpawnCount; ++i)
	{
		AShootingTargetBase* T = Shuffled[i];
		if (!T) continue;

		//T->bAutoStandUp = false;
		T->ResetSpeed();
		T->ApplySpeedMultiplier(Mult);
		
		T->SetHorizontalMoveEnabled(true);
		T->ForceUp();
		CurrentWaveTargets.Add(T);
	}
}

void AShootingRangeManager::CheckGoalReached()
{
	if (!bUseGoalScore) return;
	if (bRangeFinished) return;
	if (bGoalReached) return;

	if (Score >= GoalScore)
	{
		UE_LOG(LogTemp, Log, TEXT("Goal Reached! Score: %d / %d"), Score, GoalScore);
		SetResultColor(FLinearColor::Green);
		UpdateResultText(FText::FromString(TEXT("You Win!")));
		HandleTimeUp();
		
	}
}

void AShootingRangeManager::UpdateResultText(const FText& InText)
{
	if (!ScoreWidget) return;

	UFunction* Func = ScoreWidget->FindFunction(TEXT("SetResultText"));
	if (!Func) return;

	struct { FText Text; } Param;
	Param.Text = InText;
	ScoreWidget->ProcessEvent(Func, &Param);
}

void AShootingRangeManager::ClearResultText()
{
	if (!ScoreWidget) return;

	// Call ClearResultText
	if (UFunction* Func = ScoreWidget->FindFunction(TEXT("ClearResultText")))
	{
		ScoreWidget->ProcessEvent(Func, nullptr);
		return;
	}

	// SetResultText("")
	if (UFunction* Func2 = ScoreWidget->FindFunction(TEXT("SetResultText")))
	{
		struct { FText Text; } Param;
		Param.Text = FText::GetEmpty();
		ScoreWidget->ProcessEvent(Func2, &Param);
	}
}

void AShootingRangeManager::SetResultColor(const FLinearColor& InColor)
{
	if (!ScoreWidget) return;

	UFunction* Func = ScoreWidget->FindFunction(TEXT("SetResultColor"));
	if (!Func) return;

	struct { FLinearColor Color; } Param;
	Param.Color = InColor;

	ScoreWidget->ProcessEvent(Func, &Param);
}

float AShootingRangeManager::GetCurrentWaveMultiplier() const
{
	// WaveIndex: 1 to start
	float Mult = FMath::Pow(WaveSpeedMultiplierStep, FMath::Max(0, WaveIndex - 1));
	return FMath::Min(Mult, MaxWaveSpeedMultiplier);
}

void AShootingRangeManager::ResetWaveState()
{
	WaveIndex = 0;
	CurrentWaveTargets.Empty();
}
