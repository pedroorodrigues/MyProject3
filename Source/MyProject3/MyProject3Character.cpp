// Copyright Epic Games, Inc. All Rights Reserved.

#include "MyProject3Character.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "MyProject3.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/UserWidget.h"

// Define the log category
DEFINE_LOG_CATEGORY(LogTemplateCharacter);

AMyProject3Character::AMyProject3Character()
{
    // Set size for collision capsule
    GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

    // Don't rotate when the controller rotates. Let that just affect the camera.
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    // Configure character movement
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
    GetCharacterMovement()->JumpZVelocity = 500.f;
    GetCharacterMovement()->AirControl = 0.35f;
    GetCharacterMovement()->MaxWalkSpeed = 500.f;
    GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
    GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
    GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

    // Create a camera boom (pulls in towards the player if there is a collision)
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 400.0f;
    CameraBoom->bUsePawnControlRotation = true;

    // Create a follow camera
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

    // Initialize pause menu variables
    PauseMenuInstance = nullptr;
    PauseMenuClass = nullptr;
}

void AMyProject3Character::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    // Set up action bindings
    if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        // Jumping
        EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
        EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

        // Moving
        EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMyProject3Character::Move);

        // Looking (for gamepad/analog)
        EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMyProject3Character::Look);

        // Mouse Look
        EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AMyProject3Character::Look);

        // Pause - Using Triggered to ensure it captures the key press
        EnhancedInputComponent->BindAction(PauseAction, ETriggerEvent::Started, this, &AMyProject3Character::Pause);
    }
    else
    {
        UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
    }
}

void AMyProject3Character::Move(const FInputActionValue& Value)
{
    // input is a Vector2D
    FVector2D MovementVector = Value.Get<FVector2D>();

    if (Controller != nullptr)
    {
        // Call DoMove with the input values
        DoMove(MovementVector.X, MovementVector.Y);
    }
}

void AMyProject3Character::Look(const FInputActionValue& Value)
{
    // input is a Vector2D
    FVector2D LookAxisVector = Value.Get<FVector2D>();

    if (Controller != nullptr)
    {
        // Call DoLook with the input values
        DoLook(LookAxisVector.X, LookAxisVector.Y);
    }
}

void AMyProject3Character::DoMove(float Right, float Forward)
{
    if (Controller != nullptr)
    {
        // find out which way is forward
        const FRotator Rotation = Controller->GetControlRotation();
        const FRotator YawRotation(0, Rotation.Yaw, 0);

        // get forward vector
        const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

        // get right vector
        const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

        // add movement
        AddMovementInput(ForwardDirection, Forward);
        AddMovementInput(RightDirection, Right);
    }
}

void AMyProject3Character::DoLook(float Yaw, float Pitch)
{
    if (Controller != nullptr)
    {
        // add yaw and pitch input to controller
        AddControllerYawInput(Yaw);
        AddControllerPitchInput(Pitch);
    }
}

void AMyProject3Character::DoJumpStart()
{
    Jump();
}

void AMyProject3Character::DoJumpEnd()
{
    StopJumping();
}

void AMyProject3Character::Pause()
{
    APlayerController* PlayerController = GetController<APlayerController>();
    if (!PlayerController) return;

    // Check if the game is already paused
    if (PlayerController->IsPaused())
    {
        // If paused, unpause
        UnpauseGame();
    }
    else
    {
        // If not paused, pause the game
        PlayerController->SetPause(true);

        // Show mouse cursor for UI interaction
        PlayerController->bShowMouseCursor = true;

        // Set input mode to UI only
        FInputModeUIOnly InputMode;
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        InputMode.SetWidgetToFocus(nullptr);
        PlayerController->SetInputMode(InputMode);

        // Create and show pause menu if class is set
        if (PauseMenuClass && !PauseMenuInstance)
        {
            PauseMenuInstance = CreateWidget<UUserWidget>(PlayerController, PauseMenuClass);
        }

        if (PauseMenuInstance && !PauseMenuInstance->IsInViewport())
        {
            PauseMenuInstance->AddToViewport(100); // High Z-order to ensure it's on top
        }

        UE_LOG(LogTemplateCharacter, Log, TEXT("Game Paused"));
    }
}

void AMyProject3Character::UnpauseGame()
{
    APlayerController* PlayerController = GetController<APlayerController>();
    if (!PlayerController) return;

    // Unpause the game
    PlayerController->SetPause(false);

    // Hide mouse cursor
    PlayerController->bShowMouseCursor = false;

    // Set input mode back to game only
    FInputModeGameOnly InputMode;
    PlayerController->SetInputMode(InputMode);

    // Remove pause menu from viewport
    if (PauseMenuInstance && PauseMenuInstance->IsInViewport())
    {
        PauseMenuInstance->RemoveFromParent();
        PauseMenuInstance = nullptr;
    }

    UE_LOG(LogTemplateCharacter, Log, TEXT("Game Unpaused"));
}