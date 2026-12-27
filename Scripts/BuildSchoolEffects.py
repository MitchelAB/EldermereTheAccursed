"""Build the reusable school profiles in the already cooked effects directory."""
from pathlib import Path
import sys
import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import AuthorVoidStudy as study
import ConventionalVigil
import AccursedVigil

# Ordinary Void contact disperses energy. Reserve a sustained tear for actual rupture events.
DISCHARGE = """
float2 p=Coords*2.-1.;
float r=length(p);
float mist=field.cloud(p*4.+Seconds*.54);
// Radial advection breaks the discharge into outgoing rays, without opening a rift.
float2 dir=p/max(.05,r);
float spokes=field.cloud(dir*5.+mist+Seconds*.9);
float fold=abs(r-.34-.33*(mist-.5));
float hot=exp(-38.*fold)*smoothstep(.28,.66,spokes);
float rays=smoothstep(.53,.72,spokes)*smoothstep(.0,.25,r);
float ripple=frac(r*2.6-Seconds*2.1+.43*mist);
float arc=exp(-18.*abs(ripple-.52))*smoothstep(.29,.66,spokes)*smoothstep(.23,.43,r);
hot+=.46*arc;
float3 light=float3(1.24,.68,2.04)*hot+float3(.59,.23,1.31)*rays;
return float4(light,saturate(hot+rays+.68*mist+.62*exp(-7.*r))*(1.-smoothstep(.42,.98,r)));
"""


def main(contacts_only=False):
    shapes={"Void":study.BOLT, **AccursedVigil.SHAPES, **ConventionalVigil.SHAPES}
    contacts={"Void":DISCHARGE, **AccursedVigil.IMPACTS}
    if len(shapes)!=13 or len(contacts)!=6 or not contacts.keys() <= shapes.keys():
        raise RuntimeError("Unexpected presentation catalogue")
    if contacts_only:
        # Rebuild only the six runtime contacts, leaving the study map and casts untouched.
        write_effects({k+"Impact":v for k,v in contacts.items()})
        return
    levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not levels.load_level(study.bench.MAP):
        raise RuntimeError("Missing approved benchmark")
    actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    light=next(a for a in actors.get_all_level_actors() if a.get_actor_label()=="Vigil reflected rupture")
    if not light.actor_has_tag("SchoolStudyBounce"):
        light.set_editor_property("tags",list(light.get_editor_property("tags"))+[unreal.Name("SchoolStudyBounce")])
        if not levels.save_current_level():
            raise RuntimeError("Benchmark lighting tag was not saved")
    write_effects({**shapes, **{k+"Impact":v for k,v in contacts.items()}})


def write_effects(profiles):
    previous=study.bench.FOLDER
    try:
        study.bench.FOLDER=study.arcane.FOLDER
        for name, code in profiles.items():
            system=study.effect(name,code)
            unreal.log(f"School system {system.get_path_name()}")
    finally:
        study.bench.FOLDER=previous


if __name__=="__main__":
    main("-VigilContactsOnly" in unreal.SystemLibrary.get_command_line().split())
