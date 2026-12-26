#include "WarlockStoryNiagaraAuthoring.h"

#if WITH_EDITOR
#include "NiagaraEditorUtilities.h"
#include "NiagaraEmitter.h"
#include "NiagaraSpriteRendererProperties.h"
#include "NiagaraSystem.h"
#endif

bool UWarlockStoryNiagaraAuthoring::ConfigureSystem(UNiagaraSystem* System, UNiagaraEmitter* TemplateEmitter,
    UMaterialInterface* SpriteMaterial, bool bFollowAttachment)
{
#if WITH_EDITOR
    if (!System || !TemplateEmitter || !SpriteMaterial)
    {
        return false;
    }
    if (System->GetEmitterHandles().IsEmpty())
    {
        FNiagaraEditorUtilities::AddEmitterToSystem(*System, *TemplateEmitter, TemplateEmitter->GetExposedVersion().VersionGuid);
    }
    if (System->GetEmitterHandles().IsEmpty())
    {
        return false;
    }
    const FNiagaraEmitterHandle& Handle = System->GetEmitterHandles()[0];
    FVersionedNiagaraEmitterData* Emitter = Handle.GetEmitterData();
    if (!Emitter)
    {
        return false;
    }
    Emitter->bLocalSpace = bFollowAttachment;
    bool bHasSprite = false;
    for (UNiagaraRendererProperties* Renderer : Emitter->GetRenderers())
    {
        if (auto* Sprite = Cast<UNiagaraSpriteRendererProperties>(Renderer))
        {
            Sprite->Modify();
            Sprite->Material = SpriteMaterial;
            if (bFollowAttachment)
            {
                const FNiagaraVariable Size(FNiagaraTypeDefinition::GetVec2Def(), TEXT("User.HoldDiameter"));
                System->GetExposedParameters().SetParameterValue(FVector2f(115.0f), Size, true);
                Sprite->SourceMode = ENiagaraRendererSourceDataMode::Emitter;
                Sprite->FacingMode = ENiagaraSpriteFacingMode::FaceCameraPlane;
                const FVersionedNiagaraEmitterBase Source(Handle.GetEmitterBase(), Handle.GetInstance().Version);
                Sprite->SpriteSizeBinding.SetValue(Size.GetName(), Source, Sprite->SourceMode);
                FPropertyChangedEvent Change(FindFProperty<FProperty>(UNiagaraSpriteRendererProperties::StaticClass(),
                    GET_MEMBER_NAME_CHECKED(UNiagaraSpriteRendererProperties, SourceMode)));
                Sprite->PostEditChangeProperty(Change);
            }
            bHasSprite = true;
        }
    }
    System->RequestCompile(true);
    System->WaitForCompilationComplete(false, false);
    System->MarkPackageDirty();
    return bHasSprite && System->IsValid();
#else
    return false;
#endif
}
