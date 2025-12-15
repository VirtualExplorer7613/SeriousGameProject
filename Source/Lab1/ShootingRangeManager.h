// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/BoxComponent.h"
#include "Blueprint/UserWidget.h"
#include "ShootingRangeManager.generated.h"


UCLASS()
class LAB1_API AShootingRangeManager : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AShootingRangeManager();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;


	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Range")
	UBoxComponent* RangeTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Range")
	bool bRangeActive = false;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Range")
	bool bRangeFinished = false;

	// Current Score
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Range")
	int32 Score = 0;

	// Time limit Option
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Range")
	bool bUseTimeLimit = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Range", meta=(EditCondition="bUseTimeLimit"))
	float TimeLimit = 60.0f;

	FTimerHandle TimeLimitHandle;

	// Assigned Targets
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Range")
	TArray<AShootingTargetBase*> RegisteredTargets;

	// Time up
	void HandleTimeUp();
	
	// Call when target hit
	UFUNCTION()
	void HandleTargetHit(AShootingTargetBase* HitTarget);

	UFUNCTION()
	void OnRangeBeginOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	// Ready timer
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Range")
	float ReadyTime = 3.0f;

	FTimerHandle ReadyTimerHandle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Range")
	bool bIsReadyPhase = false;

	void StartReady();
	void HandleReadyFinished();

	UFUNCTION()
	void OnRangeEndOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex
	);

	// Ready Countdown UO
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="UI")
    TSubclassOf<UUserWidget> ReadyCountdownWidgetClass;

	UPROPERTY()
	UUserWidget* ReadyCountdownWidget = nullptr;

	// Score UI
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="UI")
	TSubclassOf<UUserWidget> ScoreWidgetClass;

	UPROPERTY()
	UUserWidget* ScoreWidget = nullptr;


	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Range")
	float  TimeLeft = 0.f;

	FTimerHandle TimeTickHandle;

	void StartTimeTick();
	void HandleTimeTick();

	


public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category="Range")
	int32 GetScore() const { return Score; }

	UFUNCTION(BlueprintCallable, Category="Range")
	void StartRange();
	void EndRange();

	void ShowScoreUI();
	void UpdateScoreUI();
	void HideScoreUI();
	void UpdateTimeUI();

	// Wave Setting
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Range|Wave")
	int32 MinTargetsPerWave = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Range|Wave")
	int32 MaxTargetsPerWave = 999;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Range|Wave")
	float NextWaveDelay = 2.0f;

	FTimerHandle NextWaveHandle;

	UPROPERTY()
	TArray<AShootingTargetBase*> CurrentWaveTargets;

	void ForceAllTargetsDownAndStop();
	void StartNewWave();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Range|Goal")
	bool bUseGoalScore = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Range|Goal", meta=(EditCondition="bUseGoalScore"))
	int32 GoalScore = 3000;


	bool bGoalReached = false;
	
	void UpdateResultText(const FText& InText);
	void ClearResultText();
	void CheckGoalReached();
	void SetResultColor(const FLinearColor& InColor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Range|Wave")
	int32 WaveIndex = 0;

	// Wave speed

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Range|Wave")
	float WaveSpeedMultiplierStep = 1.15f; // 15% up

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Range|Wave")
	float MaxWaveSpeedMultiplier = 3.0f;   // limit speed

	float GetCurrentWaveMultiplier() const;
	void ResetWaveState();

};
