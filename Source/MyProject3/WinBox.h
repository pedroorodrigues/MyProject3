// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WinBox.generated.h"

class UBoxComponent;

UCLASS()
class MYPROJECT3_API AWinBox : public AActor
{
    GENERATED_BODY()

public:
    AWinBox();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    UBoxComponent* TriggerBox;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
    TSubclassOf<class UUserWidget> WinMessageClass;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
    float DelayBeforeMenu;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Levels")
    FName MainMenuLevelName;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
    class USoundBase* WinSound;


    UPROPERTY()
    class UUserWidget* WinMessageInstance;


    UFUNCTION()
    void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
        bool bFromSweep, const FHitResult& SweepResult);

    UFUNCTION()
    void HandleWin();


    UFUNCTION()
    void ReturnToMainMenu();


    FTimerHandle ReturnToMenuTimerHandle;
};