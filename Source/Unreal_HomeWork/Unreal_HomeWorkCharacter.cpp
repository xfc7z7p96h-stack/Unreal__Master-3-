// Copyright Epic Games, Inc. All Rights Reserved.

#include "Unreal_HomeWorkCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Engine/DamageEvents.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "ShotGun.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

//////////////////////////////////////////////////////////////////////////
// AUnreal_HomeWorkCharacter

AUnreal_HomeWorkCharacter::AUnreal_HomeWorkCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true; // Character moves in the direction of input...	
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f); // ...at this rotation rate

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 700.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f; // The camera follows at this distance behind the character	
	CameraBoom->bUsePawnControlRotation = true; // Rotate the arm based on the controller

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName); // Attach the camera to the end of the boom and let the boom adjust to match the controller orientation
	FollowCamera->bUsePawnControlRotation = false; // Camera does not rotate relative to arm

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
	
	ShoutGunAmmo = 2;
}

//////////////////////////////////////////////////////////////////////////
// Input

void AUnreal_HomeWorkCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	// Add Input Mapping Context
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
}

void AUnreal_HomeWorkCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AUnreal_HomeWorkCharacter::Move);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AUnreal_HomeWorkCharacter::Look);
		
		// FireShoutGun
		EnhancedInputComponent->BindAction(ShotAction, ETriggerEvent::Started, this, &AUnreal_HomeWorkCharacter::FireShotGun);
		
		// ReloadShotGun
		EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &AUnreal_HomeWorkCharacter::ReloadAmmo);
	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AUnreal_HomeWorkCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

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
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AUnreal_HomeWorkCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

float AUnreal_HomeWorkCharacter::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser)
{
	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	
	
	const UDamageType* DT = DamageEvent.DamageTypeClass->GetDefaultObject<UDamageType>();
	
	
	return ActualDamage;
}

void AUnreal_HomeWorkCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	if (ShotGunDataClass)
	{
		CurrentShotGun = NewObject<UShotGun>(this,ShotGunDataClass);
	}
}

void AUnreal_HomeWorkCharacter::FireShotGun(const FInputActionValue& Value)
{
	
	if (ShoutGunAmmo <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("ShotGun Ammo is Zero"));
		return;
	}
	
	
		APlayerController* PC = Cast<APlayerController>(GetController());
		if (!PC) return;
	
	    ShoutGunAmmo -= 1;

	    //플레이어가 보는 위피를 가져온다
		FVector CamLoc;
		FRotator CamRot;
		PC->GetPlayerViewPoint(CamLoc, CamRot);

		FVector Start = GetActorLocation() + FVector(0, 0, 74.f); // 캐릭터 가슴쯤
		FVector AimDir = CamRot.Vector();
	
	    
	    if (!CurrentShotGun) return;

	    //나 무시
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(this);
	
	    //반동
	    PC->AddPitchInput(-3.f);
	    PC->AddYawInput(2.f);

	
	 
  	    //산탄 총이니 반복 카운트 만큼
		for (int32 i = 0; i < CurrentShotGun->PelletCount; i++)
		{
			FVector ShotDir = FMath::VRandCone(
				AimDir,
				FMath::DegreesToRadians(CurrentShotGun->SpreadAngle)
			);
            //끝 위치
			FVector End = Start + ShotDir * CurrentShotGun->Range;

			FHitResult Hit;
			bool bHit = GetWorld()->LineTraceSingleByChannel(
				Hit,
				Start,
				End,
				ECC_Visibility,
				Params
			);

			DrawDebugLine(
				GetWorld(),
				Start,
				bHit ? Hit.ImpactPoint : End,
				bHit ? FColor::Green : FColor::Red,
				false,
				1.f,
				0,
				1.f
			);

			if (bHit && Hit.GetActor())
			{
				UGameplayStatics::ApplyDamage(
					Hit.GetActor(),
					CurrentShotGun->Damage,
					PC,
					this,
					nullptr
				);
			}
			
			
		}
	};


void AUnreal_HomeWorkCharacter::ReloadAmmo()
{
	if (ShoutGunAmmo == 2)
	{
		UE_LOG(LogTemp, Warning, TEXT("Ammo full!!"));
		return;
	}
	UE_LOG(LogTemp, Warning, TEXT("Reloading......"));
	GetWorld()->GetTimerManager().SetTimer(
		ReloadTimer,
		[this]()
		{
			ShoutGunAmmo = 2;
	        UE_LOG(LogTemp, Warning, TEXT("Reload Ammo!!!"));
		},
		2.f,
		false
		);
}



