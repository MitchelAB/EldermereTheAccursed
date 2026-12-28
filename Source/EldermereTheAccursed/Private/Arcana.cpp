#include "Arcana.h"
#include "BurialDress.h"
#include "DemoJourney.h"
#include "TrialRange.h"
#include "Grounds.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationSystem.h"
#include "Misc/ConfigCacheIni.h"
#include "Engine/World.h"

UArcana::UArcana()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_PostPhysics;
    Slots.Init(-1,4);
}
AWalker* UArcana::Hero() const {return CastChecked<AWalker>(GetOwner());}
void UArcana::BeginPlay()
{
    Super::BeginPlay();
    LoadKeys();
    Restore();
}
static bool Usable(FKey Key)
{
    if(UDemoJourney::Enabled() && (Key==EKeys::BackSpace || Key==EKeys::E || Key==EKeys::I || Key==EKeys::H || Key==EKeys::M || Key==EKeys::J || Key==EKeys::K || Key==EKeys::Q || Key==EKeys::F || Key==EKeys::Enter || Key==EKeys::F12))return false;
    if(!Key.IsValid() || Key.IsGamepadKey() || Key.IsAxis1D() || Key.IsAxis2D() || Key.IsAxis3D())return false;
    static const TArray<FKey> Reserved={EKeys::LeftMouseButton,EKeys::SpaceBar,EKeys::MouseScrollUp,EKeys::MouseScrollDown,
        EKeys::Tab,EKeys::Escape,EKeys::F1,EKeys::F2,EKeys::F3,EKeys::F4,EKeys::F5,EKeys::F6,EKeys::F7,EKeys::F8,EKeys::F9,EKeys::F10,EKeys::F11,EKeys::Tilde};
    return !Reserved.Contains(Key);
}
void UArcana::LoadKeys()
{
    Keys={EKeys::RightMouseButton,EKeys::One,EKeys::Two,EKeys::Three,EKeys::R};
    FString Packed;
    if(!GConfig->GetString(TEXT("TrialInput"),TEXT("Keys"),Packed,GGameUserSettingsIni))return;
    TArray<FString> Names;
    Packed.ParseIntoArray(Names,TEXT(","));
    TArray<FKey> Proposed;
    for(const FString& Name:Names)
    {
        const FKey Key{FName(*Name)};
        if(!Usable(Key) || Proposed.Contains(Key))return;
        Proposed.Add(Key);
    }
    if(Proposed.Num()==5)Keys=Proposed;
}
bool UArcana::Bind(int32 Index,FKey Key)
{
    if(!Keys.IsValidIndex(Index) || !Usable(Key))return false;
    const int32 Other=Keys.Find(Key);
    if(Other!=-1)Keys[Other]=Keys[Index];
    Keys[Index]=Key;
    TArray<FString> Names;
    for(auto K:Keys)Names.Add(K.ToString());
    GConfig->SetString(TEXT("TrialInput"),TEXT("Keys"),*FString::Join(Names,TEXT(",")),GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
    return true;
}
bool UArcana::Allowed(int32 Id) const {return Library.IsValidIndex(Id) && Available.Contains(Id) && (!Affinity || Affinity(Id));}
bool UArcana::Equip(int32 Index,int32 Id)
{
    if(Hero()->Range && Hero()->Range->Story && !Hero()->Range->Story->CanEquip(Index))return false;
    if(Active!=-1 || !Slots.IsValidIndex(Index) || !Allowed(Id))return false;
    const int32 Other=Slots.Find(Id);
    if(Other!=-1)Slots[Other]=Slots[Index];
    Slots[Index]=Id;
    return true;
}
void UArcana::Restore()
{
    Interrupt();
    Life=MaxLife;
    Mana=MaxMana;
    Cool.Init(0,Library.Num());
}
bool UArcana::Validate(EAim Mode,float Range,const FMark& Mark) const
{
    const FVector P=GetOwner()->GetActorLocation();
    if(Mode==EAim::Self)return true;
    AActor* Object=Mark.Object.Get();
    const FVector To=Object?Object->GetActorLocation():Mark.Point;
    if(To.ContainsNaN() || (Mode!=EAim::Direction && FVector::Dist(P,To)>Range))return false;
    if(Mode==EAim::Direction && FVector::Dist2D(To,P)<12)return false;
    if(Mode==EAim::Pull)Mode=Object && Object->ActorHasTag("Stone")?EAim::Stone:EAim::Enemy;
    if(Mode==EAim::Raise)Mode=Object?EAim::Remains:EAim::Floor;
    if(Mode==EAim::Floor)
    {
        FNavLocation Floor;
        auto* Nav=UNavigationSystemV1::GetCurrent(GetWorld());
        if(Object || !Nav || !Nav->ProjectPointToNavigation(To,Floor,FVector(24,24,44)))return false;
    }
    else if(Mode!=EAim::Direction)
    {
        if(!Object || Object->ActorHasTag("Protected"))return false;
        if(Mode==EAim::Vitality && (!Hero()->Range || !Hero()->Range->Story || !Hero()->Range->Story->DrainEligible(Object)))return false;
        if(Mode==EAim::Enemy && !Object->ActorHasTag("Enemy"))return false;
        if(Mode==EAim::Ally && (!Object->ActorHasTag("Ally") || Object->GetOwner()!=GetOwner()))return false;
        if(Mode==EAim::Remains && !Object->ActorHasTag("Remains"))return false;
        if(Mode==EAim::Stone && !Object->ActorHasTag("Stone"))return false;
    }
    FCollisionQueryParams Query(SCENE_QUERY_STAT(TrialSight),false,GetOwner());
    if(Object)Query.AddIgnoredActor(Object);
    const FVector Aim=Mode==EAim::Direction?P+(To-P).GetSafeNormal2D()*FMath::Min(double(Range),FVector::Dist2D(P,To)):
        To+FVector(0,0,Object?0:48);
    FHitResult Barrier;
    return !GetWorld()->LineTraceSingleByObjectType(Barrier,P,Aim,FCollisionObjectQueryParams(ECC_WorldStatic),Query);
}
bool UArcana::Start(int32 Slot,FMark Mark)
{
    auto Deny=[this](const TCHAR* Reason){Hint=Reason;return false;};
    if(!GetOwner()->HasAuthority() || Life<=0 || Active!=-1 || Hero()->IsRolling())return Deny(TEXT("Busy"));
    if(!Slots.IsValidIndex(Slot))return Deny(TEXT("Ultimate locked"));
    if(Hero()->Range && Hero()->Range->Story && (Hero()->Range->Story->StoryLocked() || (Slot>0 && !Hero()->Range->Story->Escaped())))return Deny(TEXT("Sealed"));
    const int32 Id=Slots[Slot];
    if(!Allowed(Id) || !Cool.IsValidIndex(Id))return Deny(TEXT("Choose a spell with Tab"));
    const FArt& A=Library[Id];
    if(Cool[Id]>0)return Deny(TEXT("Recharging"));
    if(Eligible && !Eligible(Id,Mark))return Deny(TEXT("Target or summoning capacity unavailable"));
    if(Mana<(ManaCost?ManaCost(Id,Mark):A.Cost))return Deny(TEXT("Insufficient mana"));
    if(LifeCost && Life<=LifeCost(Id))return Deny(TEXT("Insufficient life"));
    if(!Validate(A.Aim,A.Range,Mark))return Deny(TEXT("Invalid, obstructed or distant target"));
    Pending=Mark;
    Active=Id;
    Clock=0;
    Focus=Mark.Point;
    Facing=(Focus-Hero()->GetActorLocation()).Rotation().Yaw;
    if(!Hero()->Walking() && Hero()->GetVelocity().Size2D()<5)
        Hero()->SetActorRotation(FRotator(0,Facing,0));
    if(A.Heavy)Hero()->GetCharacterMovement()->MaxWalkSpeed=Hero()->WalkSpeed*HeavySpeed;
    if(A.Aim==EAim::Vitality)
    {
        Mana-=A.Cost;
        ChannelKey=Keys[Slot];
        LastArt=Id;Gesture=0;
        ++Releases;
        if(Deliver)Deliver(Id,Pending);
    }
    else if(A.Rhythm==ERhythm::Instant)Release();
    return true;
}
void UArcana::Interrupt()
{
    if(Active==Starter::Drain && OnInterrupted)OnInterrupted();
    ChannelKey=EKeys::Invalid;
    Active=-1;
    Clock=0;
    Hero()->GetCharacterMovement()->MaxWalkSpeed=Hero()->WalkSpeed;
}
void UArcana::Release()
{
    const int32 Id=Active;
    Interrupt();
    if(!Allowed(Id) || Life<=0)return;
    const FArt& A=Library[Id];
    if(Pending.Object.IsStale() || (Eligible && !Eligible(Id,Pending)) || !Validate(A.Aim,A.Range,Pending))return;
    const float Cost=ManaCost?ManaCost(Id,Pending):A.Cost;
    const float Blood=LifeCost?LifeCost(Id):0;
    if(Mana<Cost || Life<=Blood)return;
    Mana-=Cost;
    Life-=Blood;
    Cool[Id]=A.Recharge;
    LastArt=Id;
    Gesture=ActionLength;
    ++Releases;
    if(Deliver)Deliver(Id,Pending);
}
void UArcana::Pose()
{
    auto* Source=Hero()->GetMesh();
    if(!Source->GetSkeletalMeshAsset())return;
    // The regular skeletal mesh already plays locomotion. Only copy a pose during a gesture.
    if(Active<0 && Gesture<=0)
    {
        if(Body && Body->IsVisible())
        {
            if(Hero()->bSessionActor || (Hero()->Range && Hero()->Range->Story))BurialDress::Transfer(Body,Source);
            Body->SetVisibility(false);
            Source->SetVisibility(true,false);
        }
        return;
    }
    if(!Body)
    {
        Body=NewObject<UPoseableMeshComponent>(Hero());
        Body->SetupAttachment(Source);
        Body->SetSkinnedAssetAndUpdate(Source->GetSkeletalMeshAsset());
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(Hero()->bSessionActor || (Hero()->Range && Hero()->Range->Story))
        {
            Body->SetCastShadow(false);
            Body->SetRenderInMainPass(false);
            Body->SetRenderInDepthPass(false);
        }
        Body->RegisterComponent();
        Source->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        for(int I=0;I<Source->GetNumMaterials();++I)Body->SetMaterial(I,Source->GetMaterial(I));
    }
    if(Source->IsVisible())
    {
        if(Hero()->bSessionActor || (Hero()->Range && Hero()->Range->Story))BurialDress::Transfer(Source,Body);
        Source->SetVisibility(false,false);
        Body->SetVisibility(true);
    }
    Body->CopyPoseFromSkeletalComponent(Source);
    // Sample the cast over the walking pose. No root motion or gameplay delay.
    const bool Charging=Active>=0;
    const float T=Charging?0.f:1-Gesture/ActionLength;
    const auto Curve=[](double A,double B,double Time){return FMath::SmoothStep(A,B,Time);};
    const double Gather=Charging?Curve(0,.22,Clock):1-Curve(.04,.24,T);
    const double Push=Charging?0:Curve(.02,.23,T)*(1-Curve(.31,.75,T));
    const double Return=Charging?0:Curve(.28,.54,T)*(1-Curve(.54,1.,T));
    const double Weight=Charging?Gather:(Library[LastArt].Rhythm==ERhythm::Charged?1.:Curve(0,.11,T))*(1-Curve(.58,1.,T));
    const double Sweep=(!Charging && Library[LastArt].bSweep)?1.:0.;
    const double Lift=Charging?Curve(0,Library[Active].Duration,Clock):0.;
    const double Turn=FMath::FindDeltaAngleDegrees(double(Hero()->GetActorRotation().Yaw),double(Facing));
    Body->SetRelativeRotation(FRotator(0,Turn*Weight,0));
    const auto Space=EBoneSpaces::ComponentSpace;
    auto Joint=[&](FName Name){return Body->GetBoneTransformByName(Name,Space);};
    auto Rotate=[&](FName Name,FQuat Delta)
    {
        FTransform Bone=Joint(Name);
        Bone.SetRotation((FQuat::Slerp(FQuat::Identity,Delta,Weight)*Bone.GetRotation()).GetNormalized());
        Body->SetBoneTransformByName(Name,Bone,Space);
    };
    // Manny faces local +Y. Twist, reach, wrist roll and recoil have different timings.
    const double Twist=(Gather*31-Push*25+Return*9)*(1+.5*Sweep);
    const double Lean=Gather*7-Push*16+Return*6;
    for(auto Name:{TEXT("spine_01"),TEXT("spine_03"),TEXT("spine_05")})
        Rotate(Name,FRotator(0,Twist/3,-Lean/3).Quaternion());
    Rotate(TEXT("neck_01"),FRotator(0,-Twist*.68,Lean*.33).Quaternion());
    auto Point=[&](FName From,FName To,FVector Direction)
    {
        FVector Axis=Joint(To).GetLocation()-Joint(From).GetLocation();
        if(!Axis.IsNearlyZero())Rotate(From,FQuat::FindBetweenNormals(Axis.GetSafeNormal(),Direction.GetSafeNormal()));
    };
    for(bool Right:{true,false})
    {
        const double Side=Right?-1:1;
        const double Reach=Right?Push:Push*.72;
        const double Across=Right?Sweep*(Gather*1.1-Push*.82):0;
        const FName Shoulder=Right?TEXT("upperarm_r"):TEXT("upperarm_l");
        const FName Elbow=Right?TEXT("lowerarm_r"):TEXT("lowerarm_l");
        const FName Wrist=Right?TEXT("hand_r"):TEXT("hand_l");
        Point(Shoulder,Elbow,FVector(Side*(.54+.48*Gather-.34*Reach+Across),.48+Reach-.83*Gather,-.67+.65*Reach+.94*Lift+.25*Return));
        Point(Elbow,Wrist,FVector(-Side*(.54-.42*Reach-Across),.85+Reach,.21+.64*Gather-.38*Return));
        Rotate(Wrist,FRotator(Side*(Gather*29-Push*22),Side*Push*17,Push*24).Quaternion());
    }
}
FVector UArcana::Palm() const
{
    return Body && Body->IsVisible()?Body->GetBoneTransformByName(TEXT("hand_r"),EBoneSpaces::ComponentSpace).GetLocation():
        Hero()->GetMesh()->GetSocketTransform(TEXT("hand_r"),RTS_Component).GetLocation();
}
void UArcana::TickComponent(float Dt,ELevelTick Type,FActorComponentTickFunction* Func)
{
    Super::TickComponent(Dt,Type,Func);
    Gesture=FMath::Max(0.f,Gesture-Dt);
    if(Life>0)Mana=FMath::Min(MaxMana,Mana+Regen*Dt);
    for(float& Wait:Cool)Wait=FMath::Max(0.f,Wait-Dt);
    if(Active>=0)
    {
        Clock+=Dt;
        if(!Allowed(Active) || Life<=0)Interrupt();
        else
        {
            const FArt& Art=Library[Active];
            if(Art.Aim==EAim::Vitality)
            {
                if(!GetOwner()->HasAuthority() || !Channel || !Validate(Art.Aim,Art.Range,Pending))Interrupt();
                else
                {
                    Facing=(Pending.Object->GetActorLocation()-Hero()->GetActorLocation()).Rotation().Yaw;
                    Channel(Active,Pending,Dt);
                }
            }
            else if(Art.Rhythm==ERhythm::Sustained && Channel)
            {
                if(!Validate(Art.Aim,Art.Range,Pending)){Interrupt();return;}
                Channel(Active,Pending,FMath::Min(Dt,Art.Duration-Clock+Dt));
            }
            if(Active>=0 && Art.Aim!=EAim::Vitality && Clock>=Art.Duration)Release();
        }
    }
    Pose();
}
void UArcana::PreviewPose(bool Pulse,bool Drinking,FVector To,float Dt)
{
    if(Pulse && !Drinking){LastArt=Starter::Bolt;Gesture=ActionLength;}
    Gesture=FMath::Max(0.f,Gesture-Dt);
    Facing=(To-Hero()->GetActorLocation()).Rotation().Yaw;
    Active=Drinking?Starter::Drain:-1;
    Clock=Drinking?Clock+Dt:0;
    Pose();
}
