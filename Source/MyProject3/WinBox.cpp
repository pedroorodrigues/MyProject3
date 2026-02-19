// Fill out your copyright notice in the Description page of Project Settings.

#include "WinBox.h"
#include "Components/BoxComponent.h"
#include "Blueprint/UserWidget.h"
#include "MyProject3Character.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AWinBox::AWinBox()
{
    PrimaryActorTick.bCanEverTick = false;


    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    RootComponent = TriggerBox;
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
    TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    TriggerBox->SetBoxExtent(FVector(100.0f, 100.0f, 100.0f));
    TriggerBox->SetHiddenInGame(false);


    DelayBeforeMenu = 3.0f;
    MainMenuLevelName = FName("MainMenu");
    WinSound = nullptr;
    WinMessageInstance = nullptr;
}


void AWinBox::BeginPlay()
{

    AActor::BeginPlay();


    if (TriggerBox)
    {
        TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AWinBox::OnOverlapBegin);
    }
}

void AWinBox::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
    bool bFromSweep, const FHitResult& SweepResult)
{

    AMyProject3Character* PlayerCharacter = Cast<AMyProject3Character>(OtherActor);
    if (PlayerCharacter)
    {
        HandleWin();
    }
}

void AWinBox::HandleWin()
{

    APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
    if (!PlayerController) return;


    if (WinSound)
    {
        UGameplayStatics::PlaySound2D(this, WinSound);
    }


    if (WinMessageClass && !WinMessageInstance)
    {
        WinMessageInstance = CreateWidget<UUserWidget>(PlayerController, WinMessageClass);
    }

    if (WinMessageInstance && !WinMessageInstance->IsInViewport())
    {
        WinMessageInstance->AddToViewport(100);


        PlayerController->bShowMouseCursor = true;
        PlayerController->SetInputMode(FInputModeUIOnly());


        AMyProject3Character* PlayerCharacter = Cast<AMyProject3Character>(PlayerController->GetPawn());
        if (PlayerCharacter)
        {
            PlayerCharacter->DisableInput(PlayerController);
        }
    }


    if (TriggerBox)
    {
        TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }


    GetWorldTimerManager().SetTimer(ReturnToMenuTimerHandle, this, &AWinBox::ReturnToMainMenu, DelayBeforeMenu, false);

    UE_LOG(LogTemp, Warning, TEXT("Player Won! Returning to main menu in %.f seconds"), DelayBeforeMenu);
}

void AWinBox::ReturnToMainMenu()
{

    GetWorldTimerManager().ClearTimer(ReturnToMenuTimerHandle);


    if (WinMessageInstance && WinMessageInstance->IsInViewport())
    {
        WinMessageInstance->RemoveFromParent();
        WinMessageInstance = nullptr;
    }

    if (!MainMenuLevelName.IsNone())
    {
        UGameplayStatics::OpenLevel(this, MainMenuLevelName);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("MainMenuLevelName is not set in WinBox!"));
    }
}