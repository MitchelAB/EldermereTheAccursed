#include "WarlockStoryCharacter.h"
#include "VillageRoute.h"
#include "WarlockStoryCampaignSetup.h"
#include "HighlandMagicComponent.h"
#include "TarnHands.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/RootMotionSource.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "PlayerMappableKeySettings.h"
#include "UObject/ConstructorHelpers.h"
#include "WarlockStoryInputBindings.h"
#include "WarlockStoryHUD.h"
#include "WarlockStoryInteractable.h"
#include "WarlockStoryMovementComponent.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"

#define LOCTEXT_NAMESPACE "WarlockStoryCharacter"

namespace
{
    // Initialize the same per-key metadata the mapping editor sets on an asset.
    struct FPlayerMappableEntry : FEnhancedActionKeyMapping
    {
        FPlayerMappableEntry(FEnhancedActionKeyMapping&& Mapping, UPlayerMappableKeySettings* Settings)
            : FEnhancedActionKeyMapping(MoveTemp(Mapping))
        {
            SettingBehavior = EPlayerMappableKeySettingBehaviors::OverrideSettings;
            PlayerMappableKeySettings = Settings;
        }
    };
}

AWarlockStoryCharacter::AWarlockStoryCharacter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<UWarlockStoryMovementComponent>(CharacterMovementComponentName))
{
    GetCapsuleComponent()->InitCapsuleSize(34.0f, 92.0f);
    BaseEyeHeight = 66.0f;
    bUseControllerRotationYaw = true;

    FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
    FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
    FirstPersonCamera->SetRelativeLocation(FVector(0.0, 0.0, BaseEyeHeight));
    FirstPersonCamera->bUsePawnControlRotation = true;
    Resources = CreateDefaultSubobject<UWarlockStoryResourcesComponent>(TEXT("Resources"));
    Spellcasting = CreateDefaultSubobject<UWarlockStorySpellcastingComponent>(TEXT("Spellcasting"));

    // Attach the prototype body to the character mesh so it follows network smoothing.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> BodyShape(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    const auto AddBodyPart = [this](FName Name, FVector Position, FVector Scale)
    {
        auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(GetMesh());
        Part->SetStaticMesh(BodyShape.Object);
        Part->SetRelativeLocation(Position);
        Part->SetRelativeScale3D(Scale);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetOwnerNoSee(true);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->ComponentTags.Add(TEXT("RemotePlayerPlaceholder"));
    };
    AddBodyPart(TEXT("PlaceholderHead"), FVector(0, 0, 65), FVector(0.34, 0.34, 0.39));
    AddBodyPart(TEXT("PlaceholderTorso"), FVector(0, 0, 17), FVector(0.42, 0.58, 0.79));
    AddBodyPart(TEXT("PlaceholderArmLeft"), FVector(0, -32, 9), FVector(0.17, 0.17, 0.63));
    AddBodyPart(TEXT("PlaceholderArmRight"), FVector(0, 32, 9), FVector(0.17, 0.17, 0.63));
    AddBodyPart(TEXT("PlaceholderLegLeft"), FVector(0, -13, -51), FVector(0.22, 0.22, 0.78));
    AddBodyPart(TEXT("PlaceholderLegRight"), FVector(0, 13, -51), FVector(0.22, 0.22, 0.78));

    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
    Movement->SetCrouchedHalfHeight(55.0f);
    Movement->JumpZVelocity = 460.0f;
    Movement->AirControl = 0.3f;

    MoveAction = CreateDefaultSubobject<UInputAction>(TEXT("MoveAction"));
    MoveAction->ValueType = EInputActionValueType::Axis2D;
    MoveAction->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
    LookAction = CreateDefaultSubobject<UInputAction>(TEXT("LookAction"));
    LookAction->ValueType = EInputActionValueType::Axis2D;
    SprintAction = CreateDefaultSubobject<UInputAction>(TEXT("SprintAction"));
    JumpAction = CreateDefaultSubobject<UInputAction>(TEXT("JumpAction"));
    CrouchAction = CreateDefaultSubobject<UInputAction>(TEXT("CrouchAction"));
    InteractAction = CreateDefaultSubobject<UInputAction>(TEXT("InteractAction"));
    DodgeAction = CreateDefaultSubobject<UInputAction>(TEXT("DodgeAction"));
    CastPrimaryAction = CreateDefaultSubobject<UInputAction>(TEXT("CastPrimaryAction"));
    CastRightHandAction = CreateDefaultSubobject<UInputAction>(TEXT("CastRightHandAction"));
    CastAbilityOneAction = CreateDefaultSubobject<UInputAction>(TEXT("CastAbilityOneAction"));
    CastAbilityTwoAction = CreateDefaultSubobject<UInputAction>(TEXT("CastAbilityTwoAction"));
    OpenSpellLoadoutAction = CreateDefaultSubobject<UInputAction>(TEXT("OpenSpellLoadoutAction"));

    KeyboardMapping = CreateDefaultSubobject<UInputMappingContext>(TEXT("KeyboardMouseMapping"));
    UInputModifierNegate* Negate = CreateDefaultSubobject<UInputModifierNegate>(TEXT("NegateAxis"));
    UInputModifierSwizzleAxis* ForwardAxis = CreateDefaultSubobject<UInputModifierSwizzleAxis>(TEXT("ForwardAxis"));
    ForwardAxis->Order = EInputAxisSwizzle::YXZ;

    const auto MapPlayerKey = [this](UInputAction* Action, const FKey& Key, FName Name, const FText& DisplayName)
        -> FEnhancedActionKeyMapping&
    {
        FEnhancedActionKeyMapping& Mapping = KeyboardMapping->MapKey(Action, Key);
        auto* Settings = CreateDefaultSubobject<UPlayerMappableKeySettings>(Name);
        Settings->Name = Name;
        Settings->DisplayName = DisplayName;
        Mapping = FPlayerMappableEntry(MoveTemp(Mapping), Settings);
        return Mapping;
    };

    MapPlayerKey(MoveAction, EKeys::D, TEXT("MoveRight"), LOCTEXT("MoveRight", "Move right"));
    MapPlayerKey(MoveAction, EKeys::A, TEXT("MoveLeft"), LOCTEXT("MoveLeft", "Move left")).Modifiers.Add(Negate);
    MapPlayerKey(MoveAction, EKeys::W, TEXT("MoveForward"), LOCTEXT("MoveForward", "Move forward")).Modifiers.Add(ForwardAxis);
    FEnhancedActionKeyMapping& Backward =
        MapPlayerKey(MoveAction, EKeys::S, TEXT("MoveBackward"), LOCTEXT("MoveBackward", "Move backward"));
    Backward.Modifiers.Add(Negate);
    Backward.Modifiers.Add(ForwardAxis);

    UInputModifierNegate* InvertMouseY = CreateDefaultSubobject<UInputModifierNegate>(TEXT("InvertMouseY"));
    InvertMouseY->bX = false;
    InvertMouseY->bZ = false;
    KeyboardMapping->MapKey(LookAction, EKeys::Mouse2D).Modifiers.Add(InvertMouseY);
    MapPlayerKey(JumpAction, EKeys::SpaceBar, TEXT("Jump"), LOCTEXT("Jump", "Jump"));
    MapPlayerKey(SprintAction, EKeys::LeftShift, TEXT("Sprint"), LOCTEXT("Sprint", "Sprint"));
    MapPlayerKey(CrouchAction, EKeys::LeftControl, TEXT("Crouch"), LOCTEXT("Crouch", "Crouch"));
    MapPlayerKey(InteractAction, EKeys::E, UWarlockStoryInputBindings::InteractMapping, LOCTEXT("Interact", "Interact"));
    MapPlayerKey(DodgeAction, EKeys::Q, UWarlockStoryInputBindings::DodgeMapping, LOCTEXT("Dodge", "Dodge"));
    MapPlayerKey(CastPrimaryAction, EKeys::LeftMouseButton, UWarlockStoryInputBindings::CastPrimaryMapping,
        LOCTEXT("CastPrimary", "Cast left-hand spell"));
    MapPlayerKey(CastRightHandAction, EKeys::RightMouseButton, UWarlockStoryInputBindings::CastRightHandMapping,
        LOCTEXT("CastRightHand", "Cast right-hand spell"));
    MapPlayerKey(CastAbilityOneAction, EKeys::One, UWarlockStoryInputBindings::CastAbilityOneMapping,
        LOCTEXT("CastAbilityOne", "Cast ability 1"));
    MapPlayerKey(CastAbilityTwoAction, EKeys::Two, UWarlockStoryInputBindings::CastAbilityTwoMapping,
        LOCTEXT("CastAbilityTwo", "Cast ability 2"));
    MapPlayerKey(OpenSpellLoadoutAction, EKeys::Tab, UWarlockStoryInputBindings::SpellLoadoutMapping,
        LOCTEXT("OpenSpellLoadout", "Open spell loadout"));
}

void AWarlockStoryCharacter::BeginPlay()
{
    Super::BeginPlay();
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
    GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;
}

void AWarlockStoryCharacter::NotifyControllerChanged()
{
    StopSprint();

    FModifyContextOptions Options;
    Options.bNotifyUserSettings = true;

    if (const APlayerController* PreviousPlayer = Cast<APlayerController>(PreviousController))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(
            PreviousPlayer->GetLocalPlayer()))
        {
            Input->RemoveMappingContext(KeyboardMapping, Options);
        }
    }

    Super::NotifyControllerChanged();

    if (const APlayerController* Player = Cast<APlayerController>(GetController()))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(
            Player->GetLocalPlayer()))
        {
            Input->AddMappingContext(KeyboardMapping, 0, Options);
        }
    }
}

void AWarlockStoryCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
    Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AWarlockStoryCharacter::Move);
    Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AWarlockStoryCharacter::Look);
    Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
    Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
    Input->BindAction(JumpAction, ETriggerEvent::Canceled, this, &ACharacter::StopJumping);
    Input->BindAction(SprintAction, ETriggerEvent::Started, this, &AWarlockStoryCharacter::StartSprint);
    Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &AWarlockStoryCharacter::StopSprint);
    Input->BindAction(SprintAction, ETriggerEvent::Canceled, this, &AWarlockStoryCharacter::StopSprint);
    Input->BindAction(CrouchAction, ETriggerEvent::Started, this, &AWarlockStoryCharacter::StartCrouch);
    Input->BindAction(CrouchAction, ETriggerEvent::Completed, this, &AWarlockStoryCharacter::StopCrouch);
    Input->BindAction(CrouchAction, ETriggerEvent::Canceled, this, &AWarlockStoryCharacter::StopCrouch);
    Input->BindAction(InteractAction, ETriggerEvent::Started, this, &AWarlockStoryCharacter::Interact);
    if (FVillageRoute::InDungeon(GetWorld()) || GetWorld()->GetMapName()==TEXT("L_Awakening") || FVillageRoute::InVillage(GetWorld())) TarnHands::Install(*this);
    if (GetWorld()->GetMapName() == TEXT("L_Awakening") || FVillageRoute::InVillage(GetWorld())) return;
    Input->BindAction(DodgeAction, ETriggerEvent::Started, this, &AWarlockStoryCharacter::Dodge);
    if (UHighlandMagicComponent::Enabled(GetWorld()))
    {
        auto* View=FindComponentByClass<UHighlandMagicComponent>();
        if (!View)
        {
            View=NewObject<UHighlandMagicComponent>(this);
            View->RegisterComponent();
        }
        Input->BindAction(CastPrimaryAction,ETriggerEvent::Started,View,&UHighlandMagicComponent::Fire);
        Input->BindAction(CastRightHandAction,ETriggerEvent::Started,View,&UHighlandMagicComponent::Hold);
        Input->BindAction(CastRightHandAction,ETriggerEvent::Completed,View,&UHighlandMagicComponent::Release);
        Input->BindAction(CastRightHandAction,ETriggerEvent::Canceled,View,&UHighlandMagicComponent::Release);
        return;
    }
    Input->BindAction(CastPrimaryAction, ETriggerEvent::Started, Spellcasting.Get(),
        &UWarlockStorySpellcastingComponent::CastPrimary);
    Input->BindAction(CastPrimaryAction, ETriggerEvent::Completed, Spellcasting.Get(),
        &UWarlockStorySpellcastingComponent::CancelChargedCast);
    Input->BindAction(CastPrimaryAction, ETriggerEvent::Canceled, Spellcasting.Get(),
        &UWarlockStorySpellcastingComponent::CancelChargedCast);
    Input->BindAction(CastRightHandAction, ETriggerEvent::Started, Spellcasting.Get(),
        &UWarlockStorySpellcastingComponent::CastRightHand);
    Input->BindAction(CastAbilityOneAction, ETriggerEvent::Started, Spellcasting.Get(),
        &UWarlockStorySpellcastingComponent::CastSlot, EWarlockStorySpellSlot::AbilityOne);
    Input->BindAction(CastAbilityTwoAction, ETriggerEvent::Started, Spellcasting.Get(),
        &UWarlockStorySpellcastingComponent::CastSlot, EWarlockStorySpellSlot::AbilityTwo);
    Input->BindAction(OpenSpellLoadoutAction, ETriggerEvent::Started, this, &AWarlockStoryCharacter::OpenSpellLoadout);
}

void AWarlockStoryCharacter::OpenSpellLoadout()
{
    const auto* Player = Cast<APlayerController>(GetController());
    if (auto* HUD = Player ? Cast<AWarlockStoryHUD>(Player->GetHUD()) : nullptr)
    {
        StopSprint();
        StopJumping();
        UnCrouch();
        HUD->OpenSpellLoadout();
    }
}

void AWarlockStoryCharacter::Move(const FInputActionValue& Value)
{
    const FVector2D Movement = Value.Get<FVector2D>();
    const FRotator Facing(0.0, GetControlRotation().Yaw, 0.0);
    const FRotationMatrix Axes(Facing);
    AddMovementInput(Axes.GetUnitAxis(EAxis::X), Movement.Y);
    AddMovementInput(Axes.GetUnitAxis(EAxis::Y), Movement.X);
}

void AWarlockStoryCharacter::Look(const FInputActionValue& Value)
{
    const FVector2D MouseDelta = Value.Get<FVector2D>() * LookSensitivity;
    AddControllerYawInput(MouseDelta.X);
    AddControllerPitchInput(MouseDelta.Y);
}

void AWarlockStoryCharacter::StartSprint()
{
    CastChecked<UWarlockStoryMovementComponent>(GetCharacterMovement())->SetSprintRequested(true);
}

void AWarlockStoryCharacter::StopSprint()
{
    CastChecked<UWarlockStoryMovementComponent>(GetCharacterMovement())->SetSprintRequested(false);
}

void AWarlockStoryCharacter::StartCrouch()
{
    Crouch();
}

void AWarlockStoryCharacter::StopCrouch()
{
    UnCrouch();
}

void AWarlockStoryCharacter::Dodge()
{
    const auto* Player = Cast<APlayerController>(GetController());
    const auto* Input = Player ? Cast<UEnhancedPlayerInput>(Player->PlayerInput) : nullptr;
    if (!Input)
    {
        return;
    }

    const FVector2D MoveInput = Input->GetActionValue(MoveAction).Get<FVector2D>();
    const FRotator Facing(0.0, GetViewRotation().Yaw, 0.0);
    const FVector Direction = MoveInput.IsNearlyZero() ? Facing.Vector()
        : Facing.RotateVector(FVector(MoveInput.Y, MoveInput.X, 0.0)).GetSafeNormal2D();

    if (HasAuthority())
    {
        TryDodgeOnAuthority(Direction);
    }
    else if (IsLocallyControlled())
    {
        ServerDodge(Direction);
    }
}

void AWarlockStoryCharacter::ServerDodge_Implementation(FVector_NetQuantizeNormal Direction)
{
    TryDodgeOnAuthority(Direction);
}

void AWarlockStoryCharacter::TryDodgeOnAuthority(FVector Direction)
{
    UCharacterMovementComponent* Movement = GetCharacterMovement();
    const double Now = GetWorld()->GetTimeSeconds();
    if (!HasAuthority() || !IsPlayerControlled() || !Movement->IsMovingOnGround() || bIsCrouched
        || Now < NextDodgeTime || Direction.ContainsNaN())
    {
        return;
    }

    Direction = Direction.GetSafeNormal2D();
    if (Direction.IsNearlyZero())
    {
        return;
    }

    // Character Movement sweeps the capsule and sends normal movement corrections to clients.
    auto Source = MakeShared<FRootMotionSource_ConstantForce>();
    Source->InstanceName = TEXT("WarlockStoryDodge");
    Source->AccumulateMode = ERootMotionAccumulateMode::Override;
    Source->Priority = 5;
    Source->Duration = DodgeDuration;
    Source->Force = Direction * DodgeSpeed;
    Source->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
    Source->FinishVelocityParams.ClampVelocity = WalkSpeed;
    Movement->ApplyRootMotionSource(Source);
    NextDodgeTime = Now + FMath::Max(DodgeCooldown, DodgeDuration);
}

float AWarlockStoryCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    if (!HasAuthority() || !CanBeDamaged() || !FMath::IsFinite(DamageAmount) || DamageAmount <= 0.0f)
    {
        return 0.0f;
    }

    const float Damage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
    const float Applied = Resources->RemoveHealth(Damage);
    if (Applied > 0.0f && EventInstigator && EventInstigator != GetController())
    {
        Resources->NotifyCombatActivity();
    }
    return Applied;
}

AActor* AWarlockStoryCharacter::FindInteractionTarget() const
{
    const FVector Start = FirstPersonCamera->GetComponentLocation();
    const FVector End = Start + GetViewRotation().Vector() * InteractionRange;
    FHitResult Hit;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(WarlockStoryInteraction), false, this);
    if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Query))
    {
        AActor* Target = Hit.GetActor();
        if (IsValid(Target) && Target->Implements<UWarlockStoryInteractable>())
        {
            return Target;
        }
    }

    return nullptr;
}

void AWarlockStoryCharacter::Interact()
{
    if (auto* PC = Cast<AWarlockStoryCampaignController>(GetController()); PC && PC->IsAwakening())
    {
        PC->TendBrazier();
        return;
    }
    AActor* Target = FindInteractionTarget();
    if (!Target)
    {
        return;
    }

    if (HasAuthority())
    {
        TryInteractOnAuthority(Target);
    }
    else if (IsLocallyControlled())
    {
        ServerInteract(Target);
    }
}

void AWarlockStoryCharacter::ServerInteract_Implementation(AActor* ExpectedTarget)
{
    TryInteractOnAuthority(ExpectedTarget);
}

void AWarlockStoryCharacter::TryInteractOnAuthority(AActor* ExpectedTarget)
{
    if (HasAuthority() && IsPlayerControlled() && IsValid(ExpectedTarget)
        && FindInteractionTarget() == ExpectedTarget)
    {
        IWarlockStoryInteractable::Execute_Interact(ExpectedTarget, this);
    }
}

#undef LOCTEXT_NAMESPACE
