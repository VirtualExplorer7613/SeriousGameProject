// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShootingTargetBase.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTargetHitEvent, AShootingTargetBase*, Target);

UCLASS()
class LAB1_API AShootingTargetBase : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AShootingTargetBase();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, Category="Target")
	float movingSpeed = 100.f;

	UPROPERTY(EditAnywhere, Category="Target")
	float rotationSpeed = 10.0f;

	UPROPERTY(EditAnywhere, Category="Target")
	float timer = 3.0f;
	
	UFUNCTION(BlueprintNativeEvent, Category="Target")
	void FlipDown();
	virtual void FlipDown_Implementation();

	UFUNCTION(BlueprintNativeEvent, Category="Target")
	void FlipUp();
	virtual void FlipUp_Implementation();

	// When target hit
	UFUNCTION(BlueprintCallable, Category="Target")
	void OnHitTarget();

	//
	
	UPROPERTY(BlueprintAssignable, Category="Target")
	FTargetHitEvent OnTargetHit;

	// Auto StandUp (default true)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Target")
	bool bAutoStandUp = true;

	UFUNCTION(BlueprintCallable, Category="Target")
	void ForceDown();

	UFUNCTION(BlueprintCallable, Category="Target")
	void ForceUp();

	UFUNCTION(BlueprintCallable, Category="Target")
	void StopAll();

	UFUNCTION(BlueprintCallable, Category="Target")
	bool IsDown() const { return bIsDown; }

	
protected:
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Target")
	bool bIsDown = false;

	bool bIsStandingUp = false;
	
	FRotator InitialRotation;

	FRotator TargetRotation;
	
	FTimerHandle StandUpTimerHandle;
	
	UFUNCTION()
	void HandleStandUp();


	// Random Movement
	FVector InitialLocation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Target|Move")
	bool bEnableHorizontalMove = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Target|Move")
	float HorizontalMoveRange = 500.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Target|Move")
	float HorizontalMoveSpeed = 1.0f;

	// Random offset
	float MoveTimeOffset = 0.0f;

	float DefaultHorizontalMoveSpeed = 1.0f;
	float DefaultRotationSpeed = 10.0f;

public:
	UFUNCTION(BlueprintCallable, Category="Target|Move")
	void SetHorizontalMoveEnabled(bool bEnable);

	UFUNCTION(BlueprintCallable, Category="Target|Speed")
	void ApplySpeedMultiplier(float Mult);

	UFUNCTION(BlueprintCallable, Category="Target|Speed")
	void ResetSpeed();
};
