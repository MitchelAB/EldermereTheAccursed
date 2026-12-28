#include "BloodFlow.h"
#include "DemoJourney.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "Motion02.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PrimitiveViewRelevance.h"
#include "PrimitiveSceneProxy.h"
#include "SceneInterface.h"
#include "SceneView.h"
#include "DynamicMeshBuilder.h"
#include "Misc/ScopeRWLock.h"

namespace
{
enum EFlowLayer { Claret, Ruby, Scarlet, Gilt, LayerCount };

struct FFlowLayer
{
    TArray<FDynamicMeshVertex> Vertices;
    TArray<uint32> Indices;
    void Reset(){Vertices.Reset();Indices.Reset();}

    // Each section shares its preceding edge. Width is measured in world cm.
    void Edge(FVector P,FVector Across,FVector Normal,bool First)
    {
        const uint32 I=Vertices.Num();
        const auto Tangent=FVector3f((Across^Normal).GetSafeNormal());
        Vertices.Emplace(FVector3f(P-Across),Tangent,FVector3f(Normal),FVector2f(0,0),FColor::White);
        Vertices.Emplace(FVector3f(P+Across),Tangent,FVector3f(Normal),FVector2f(0,1),FColor::White);
        if(!First)Indices.Append({I-2,I-1,I,I,I-1,I+1});
    }
};

struct FFlowFrame
{
    FFlowLayer Layers[LayerCount];
    FVector Eye=FVector::ZeroVector;
    void Reset(FVector Camera)
    {
        Eye=Camera;
        for(auto& Layer:Layers)Layer.Reset();
    }

    void Drop(int32 Layer,FVector P,FVector Velocity,double Width,double Length)
    {
        if(Width<.06)return;
        const FVector View=(Eye-P).GetSafeNormal();
        FVector Axis=FVector::VectorPlaneProject(Velocity,View).GetSafeNormal();
        if(Axis.IsNearlyZero())Axis=(View^FVector::RightVector).GetSafeNormal();
        const FVector Cross=(View^Axis)*Width;
        auto& Out=Layers[Layer];
        Out.Edge(P-Axis*Length,Cross*.04,View,true);
        Out.Edge(P+Axis*(Length*.09),Cross*.8,View,false);
        Out.Edge(P+Axis*(Length*.34),Cross,View,false);
        Out.Edge(P+Axis*(Length*.61),Cross*.13,View,false);
    }
};
}

// Geometry is authored on the game thread after both skeletons update. The render
// thread sees a whole immutable front frame, never actor, rig or story pointers.
struct FBloodBuffer
{
    FRWLock Lock;
    FFlowFrame Front,Back;
    void Publish()
    {
        FWriteScopeLock Guard(Lock);
        Swap(Front,Back);
    }
};

namespace
{
class FBloodFlowProxy final : public FPrimitiveSceneProxy
{
    TSharedPtr<FBloodBuffer,ESPMode::ThreadSafe> Data;
    FMaterialRelevance Relevance;
    const FMaterialRenderProxy* Paint[LayerCount]{};
public:
    FBloodFlowProxy(const UBloodFlowComponent* Source,TSharedPtr<FBloodBuffer,ESPMode::ThreadSafe> InData)
        : FPrimitiveSceneProxy(Source),Data(MoveTemp(InData))
    {
        Relevance=Source->GetMaterialRelevance(GetScene().GetShaderPlatform());
        for(int I=0;I<LayerCount;++I)Paint[I]=Source->GetMaterial(I)->GetRenderProxy();
    }
    virtual SIZE_T GetTypeHash() const override
    {
        static const uint8 Identity=0;
        return reinterpret_cast<SIZE_T>(&Identity);
    }
    virtual uint32 GetMemoryFootprint() const override {return sizeof(*this)+GetAllocatedSize();}
    virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View) const override
    {
        FPrimitiveViewRelevance Result;
        Result.bDrawRelevance=IsShown(View);
        Result.bDynamicRelevance=true;
        Result.bRenderInMainPass=ShouldRenderInMainPass();
        Relevance.SetPrimitiveViewRelevance(Result);
        return Result;
    }
    virtual void GetDynamicMeshElements(const TArray<const FSceneView*>& Views,const FSceneViewFamily& Family,
        uint32 Visibility,FMeshElementCollector& Collector) const override
    {
        FReadScopeLock Guard(Data->Lock);
        for(int V=0;V<Views.Num();++V)if(Visibility&(1u<<V))
        {
            for(int I=0;I<LayerCount;++I)
            {
                const auto& Strip=Data->Front.Layers[I];
                if(Strip.Indices.IsEmpty())continue;
                FDynamicMeshBuilder Builder(GetScene().GetFeatureLevel());
                Builder.AddVertices(Strip.Vertices);
                Builder.AddTriangles(Strip.Indices);
                Builder.GetMesh(FMatrix::Identity,Paint[I],SDPG_World,true,false,V,Collector);
            }
        }
    }
};

AActor* FlowTarget(UDemoJourney& J)
{
    if(J.Travelling || J.Dead || J.FailedSave || J.C->Life<=0 || !J.Crimson())return nullptr;
    if(J.State.Stage==EJourney::Ambush && J.SceneTime>=5.67f && J.SceneTime<6.39f)return J.Robber.Get();
    return J.C->Active==Starter::Drain?J.DrainTarget.Get():nullptr;
}

FVector Hand(UMotion02& Motion,bool Right)
{
    const auto Wrist=Motion.Rig->GetSocketLocation(Right?TEXT("hand_r"):TEXT("hand_l"));
    const auto Elbow=Motion.Rig->GetSocketLocation(Right?TEXT("lowerarm_r"):TEXT("lowerarm_l"));
    return Wrist+(Wrist-Elbow).GetSafeNormal()*7;
}

void Illuminate(UBloodFlowComponent& Art,bool Reduced)
{
    const float Glow[]={.82f,2.6f,5.6f,3.7f};
    for(int I=0;I<LayerCount;++I)
        CastChecked<UMaterialInstanceDynamic>(Art.GetMaterial(I))->SetScalarParameterValue(TEXT("Glow"),Glow[I]*(Reduced?.38f:1.f));
}
}

UBloodFlowComponent::UBloodFlowComponent()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetCanEverAffectNavigation(false);
    SetCastShadow(false);
    SetGenerateOverlapEvents(false);
}

void UBloodFlowComponent::Prepare(UDemoJourney& Journey,UMaterialInterface* Material)
{
    Story=&Journey;
    Motion=Journey.W->FindComponentByClass<UMotion02>();
    SetupAttachment(Journey.W->GetRootComponent());
    Buffer=MakeShared<FBloodBuffer,ESPMode::ThreadSafe>();
    const FLinearColor Dye[]={{.22f,.002f,.016f},{.82f,.004f,.027f},{1.f,.035f,.052f},{1.f,.46f,.095f}};
    for(int I=0;I<LayerCount;++I)
    {
        auto* Paint=UMaterialInstanceDynamic::Create(Material,this);
        Paint->SetVectorParameterValue(TEXT("Tint"),Dye[I]);
        SetMaterial(I,Paint);
    }
    Reduced=Journey.LessFlash;
    Illuminate(*this,Reduced);
    RegisterComponent();
    if(Motion.IsValid())AddTickPrerequisiteComponent(Motion.Get());
    if(auto* A=Journey.Robber.Get())
        if(auto* Victim=A->FindComponentByClass<UMotion02>())AddTickPrerequisiteComponent(Victim);
}

FBoxSphereBounds UBloodFlowComponent::CalcBounds(const FTransform& LocalToWorld) const
{
    return FBoxSphereBounds(LocalToWorld.GetLocation(),FVector(Radius),Radius);
}

FPrimitiveSceneProxy* UBloodFlowComponent::CreateSceneProxy()
{
    if(!Buffer)return nullptr;
    for(int I=0;I<LayerCount;++I)if(!GetMaterial(I))return nullptr;
    return new FBloodFlowProxy(this,Buffer);
}

void UBloodFlowComponent::Relax()
{
    if(auto* Beast=Flinching.Get())Beast->SetRelativeRotation(RestPose);
    Flinching.Reset();
}

void BloodFlow::Tick(UDemoJourney& J,float Dt)
{
    if(Dt<=0 || !FApp::CanEverRender() || !FlowTarget(J))return;
    if(auto* Art=J.BloodVisual.Get()){Art->SetComponentTickEnabled(true);return;}
    if(auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Prototype/M_Cinder")))
    {
        auto* Art=NewObject<UBloodFlowComponent>(J.W);
        Art->Prepare(J,Paint);
        J.BloodVisual=Art;
    }
}

void BloodFlow::Reset(UDemoJourney& J)
{
    if(auto* Art=J.BloodVisual.Get())
    {
        Art->Relax();
        Art->DestroyComponent();
    }
    J.BloodVisual.Reset();
}

void UBloodFlowComponent::TickComponent(float Dt,ELevelTick TickType,FActorComponentTickFunction* ThisTick)
{
    Super::TickComponent(Dt,TickType,ThisTick);
    auto* Journey=Story.Get();
    auto* Performer=Motion.Get();
    if(!Journey || !Performer || !Performer->Rig || Dt<=0)return;
    auto* Target=FlowTarget(*Journey);
    const bool Awakening=Journey->State.Stage==EJourney::Ambush;
    const double Beat=Awakening?1-FMath::SmoothStep(5.8f,6.19f,Journey->SceneTime):
        FMath::Clamp(Journey->DrainPulse,0.f,1.f);
    if(Reduced!=Journey->LessFlash)
    {
        Reduced=Journey->LessFlash;
        Illuminate(*this,Reduced);
    }
    if(Target && LastTarget.Get()!=Target)
    {
        Relax();
        Strength=Age=0;
        LastTarget=Target;
    }
    Age+=Dt;
    Strength=FMath::Clamp(Strength+(Target?Dt/.155f:-Dt/.19f),0.f,1.f);
    auto& Frame=Buffer->Back;
    Frame.Reset(Journey->W->Eye());
    if(Strength<=0)
    {
        Relax();
        LastTarget.Reset();
        Buffer->Publish();
        SetComponentTickEnabled(false);
        return;
    }
    const FVector Left=Hand(*Performer,false),Right=Hand(*Performer,true);
    const FVector Sink=(Left+Right)*.5;
    if(auto* Unit=Cast<APracticeUnit>(Target);Unit && Unit->Beast)
    {
        auto* Beast=Unit->Beast.Get();
        if(Flinching.Get()!=Beast)
        {
            Relax();
            Flinching=Beast;
            RestPose=Beast->GetRelativeRotation();
        }
        // Tiny visual flinch at contact, with no change to collision, animation
        // playback, attack timing, actor location or orientation.
        const double Flinch=4*Beat*(1-Beat)*(Unit==Journey->Boss.Get()?.46:1.);
        Beast->SetRelativeRotation(RestPose+FRotator(1.65*Flinch,0,-1.2*Flinch));
        const FName Chest=Unit==Journey->Boss.Get()?TEXT("neck"):TEXT("chest");
        Origin=Beast->GetBoneIndex(Chest)!=INDEX_NONE?Beast->GetSocketLocation(Chest):Unit->GetActorLocation();
        Origin+=(Sink-Origin).GetSafeNormal()*15;
    }
    else
    {
        Relax();
        if(Target)
        {
            Origin=Target->GetActorLocation()+FVector(-30,0,0);
            if(Awakening)
            {
                auto* Victim=Target->FindComponentByClass<UMotion02>();
                Origin=Victim && Victim->Rig?Victim->Rig->GetSocketLocation(TEXT("spine_04")):Target->GetActorLocation()+FVector(0,0,119);
            }
        }
    }

    const double Weight=FMath::SmoothStep(0.,1.,double(Strength));
    const double Width=FMath::Clamp(Journey->W->Arm/1380.,.8,1.56)*Weight;
    const double Pulse=Target?Beat:0.;
    const double Wave=Reduced?.34:1.;
    const double Clock=Age;
    const FVector Source=Target?Origin:FMath::Lerp(Sink,Origin,Weight);
    const double Distance=(Sink-Source).Size();
    const double Extent=Distance+360;
    if(Extent>Radius)
    {
        Radius=float(Extent+120);
        UpdateBounds();
        MarkRenderTransformDirty();
    }
    const FVector Axis=(Sink-Source).GetSafeNormal(UE_SMALL_NUMBER,FVector::ForwardVector);
    const FVector Side=(FVector::UpVector^Axis).GetSafeNormal(UE_SMALL_NUMBER,FVector::RightVector);
    const FVector Up=(Axis^Side).GetSafeNormal();
    const double Coil=FMath::Clamp(8.+Distance*.061,10.,48.)*Weight;
    const double Arch=FMath::Clamp(13.+Distance*.072,17.,83.)*Weight;
    const double Spin=Clock*4.8;
    const double Phase=1.-Pulse;
    const int Steps=FMath::Clamp(28+int(Distance/23.),28,76);

    // Parametric time runs strictly source -> hands. The two unequal braids
    // split to the wrists, with an intermittent filament trailing between them.
    auto Curve=[&](int Strand,double T)
    {
        const FVector Palm=Strand==0?Right:(Strand==1?Left:Sink);
        const double Theta=Strand*2.52+T*(7.3+Distance*.0038)-Spin;
        const double Envelope=FMath::Sin(UE_DOUBLE_PI*T);
        const double RadiusAtT=Coil*Envelope*(1.32-.84*T)*(Strand==2?1.49:1.);
        const double Bend=FMath::Sin(Theta*.53+T*4.2)*.31;
        return FMath::Lerp(Source,Palm,T)+Up*(Arch*Envelope)+
            RadiusAtT*(Side*(FMath::Cos(Theta)+Bend)+Up*(FMath::Sin(Theta)*.77));
    };
    for(int Strand=0;Strand<3;++Strand)
    {
        FVector LastAcross=FVector::ZeroVector;
        FVector Before=Curve(Strand,0);
        FVector Here=Before;
        for(int I=0;I<=Steps;++I)
        {
            const double T=double(I)/Steps;
            const FVector After=Curve(Strand,FMath::Min(1.,T+1./Steps));
            const FVector View=(Frame.Eye-Here).GetSafeNormal();
            FVector Across=(View^(After-Before)).GetSafeNormal(UE_SMALL_NUMBER,Side);
            if((Across|LastAcross)<0)Across=-Across;
            LastAcross=Across;
            const double Ripple=.5+.5*FMath::Sin(19*T-Clock*15.4+Strand*2.13);
            const double Packet=FMath::Max(0.,1.-FMath::Abs(T-Phase)*6.7)*Wave*(Pulse>0?1.:0.);
            const double Taper=.34+.66*FMath::Sin(UE_DOUBLE_PI*T);
            const double Size=(Strand==0?4.7:Strand==1?3.15:1.52)*Width*Taper*
                (.68+.44*Ripple+.66*Packet)*(Strand==2?Ripple:1.);
            if(Strand!=2)Frame.Layers[Claret].Edge(Here,Across*Size*1.39,View,I==0);
            Frame.Layers[Ruby].Edge(Here+View*.47,Across*Size,View,I==0);
            if(Strand!=2)
            {
                const double Glint=Size*(.08+.24*Ripple+.23*Packet);
                Frame.Layers[Scarlet].Edge(Here+View*.94+Across*Size*.28,Across*Glint,View,I==0);
            }
            Before=Here;
            Here=After;
        }
    }
    // Individually accelerating teardrops peel off the source in a wide
    // funnel and tighten into the bright heart of each ribbon.
    for(int I=0;I<32;++I)
    {
        const double U=FMath::Frac(Clock*(.92+.079*(I%7))+.618034*I);
        const double T=U*(.43+.57*U);
        const bool Gold=I%5==0;
        const double Angle=I*2.39996+T*4.-Spin*.44;
        const double Spread=(16.+I%6*6.+Coil*.38)*(1-T)*(1-T)*Weight;
        const FVector Offset=(Side*FMath::Cos(Angle)+Up*FMath::Sin(Angle))*Spread;
        const FVector P=Curve(I%2,T)+Offset;
        const FVector Tangent=Curve(I%2,T+.008)-Curve(I%2,T)-Offset*.024;
        const double Shape=Width*FMath::Sin(UE_DOUBLE_PI*U);
        const double Tail=FMath::Clamp(Distance*.027,4.,24.);
        Frame.Drop(Gold?Gilt:((I%3==0)?Ruby:Scarlet),P,Tangent,Shape*(Gold?1.63:2.03),Shape*(Gold?5.:Tail));
    }
    // Small arcs close around animated palms. Their radius contracts on receipt.
    for(int H=0;H<2;++H)
    {
        const FVector Palm=H?Left:Right;
        for(int I=0;I<7;++I)
        {
            const double Angle=I*2.4+Spin*(H?-1.:1.);
            const double Cycle=FMath::Frac(Clock*1.91+I*.618);
            const FVector Offset=(Side*FMath::Cos(Angle)+Up*FMath::Sin(Angle))*(7.+11.*Cycle)*Weight;
            Frame.Drop(I==3?Gilt:Scarlet,Palm+Offset-Axis*(Cycle*9),Axis-Offset*.1,
                Width*(1.52+Wave*Pulse*.47)*FMath::Sin(UE_DOUBLE_PI*Cycle),Width*(4.+Cycle*3.));
        }
    }
    Buffer->Publish();
}
