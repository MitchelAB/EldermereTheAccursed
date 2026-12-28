"""Bake the existing opening into a standalone Level Sequence and MRQ preset.

PowerShell, from E:/Codex, in two separate Unreal processes:

$ue = 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$project = 'E:/Codex/WarlockStory.uproject'
$plugins = '-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities,SequencerScripting,MovieRenderPipeline'
$take = 'Review01'
& $ue $project $plugins -run=pythonscript '-script=E:/Codex/Scripts/RenderBlackDawn.py' "-DawnTake=$take" -NullRHI -NoSound -Unattended -NoSplash -NoLiveCoding -NoSaveConfig
if ($LASTEXITCODE -ne 0) { throw 'Sequence creation failed' }
$folder = "/Game/WarlockStory/Dev/BlackDawnMRQ/$take"
& $ue $project '-EnablePlugins=MovieRenderPipeline' '/Game/WarlockStory/Campaign/Opening/L_BlackDawnOpening?game=/Script/MovieRenderPipelineCore.MoviePipelineGameMode' -game "-LevelSequence=$folder/LS_BlackDawn.LS_BlackDawn" "-MoviePipelineConfig=$folder/MRQ_BlackDawn.MRQ_BlackDawn" -RenderOffscreen -Unattended -NoSound -NoSplash -NoLiveCoding -NoSaveConfig

Use a new take for another bake. No source level, controller, game settings or
existing sequence is changed. Output is silent PNG with a separate subtitle
file because the title-screen controller and its widget must not run in MRQ.
"""
import math
import re
from pathlib import Path

import unreal as ue


MAP = "/Game/WarlockStory/Campaign/Opening/L_BlackDawnOpening"
FPS = 24
LENGTH = 7 * FPS
# AWarlockStoryOpeningController::ShowCinematicShot. Position, end, look target,
# horizontal field of view, daylight intensity, sRGB light colour.
SHOTS = (
    ((-940, -125, 100), (-460, -20, 172), (2200, 40, 400), 61, .65, (164, 182, 220)),
    ((-500, 44, 352), (-140, 0, 485), (6090, 0, 1610), 46, 1.65, (255, 165, 118)),
    ((-240, -85, 625), (-815, 160, 1130), (3050, -110, 595), 64, 6.1, (255, 230, 198)),
)
CAPTIONS = (
    "Fifteen years ago, in Everlight, the Black Dawn began.\nIn a single night, the first Accursed appeared.",
    "Morning came.\nAbove the rooftops rose a black sun.",
    "Then sunlight returned.\nIn its light lay the ruins of Caelrath.",
)


def pose(beat, frame):
    start, end, focus = SHOTS[beat][:3]
    alpha = (frame + .5) / LENGTH
    t = alpha * alpha * (3 - 2 * alpha)
    curve = (0, -70 if beat == 2 else 26, 12)
    pos = tuple(a + (b - a) * t + c * math.sin(math.pi * t)
                for a, b, c in zip(start, end, curve))
    dx, dy, dz = (a - b for a, b in zip(focus, pos))
    pitch = math.degrees(math.atan2(dz, math.hypot(dx, dy)))
    yaw = math.degrees(math.atan2(dy, dx))
    return (*pos, 0., pitch, yaw, 1., 1., 1.)


def linear(byte):
    v = byte / 255.
    return v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4


def bind_component(sequence, actor, component):
    owner = sequence.add_possessable(actor)
    child = sequence.add_possessable(component)
    child.set_parent(owner)
    return owner, child


def property_track(binding, kind, name):
    track = binding.add_track(kind)
    track.set_property_name_and_path(name, name)
    return track


def channels(track, first, count, channel_type=None):
    section = track.add_section()
    section.set_range(first, first + LENGTH)
    # Transform tracks can also expose a float weight before the nine doubles.
    result = section.get_channels_by_type(channel_type) if channel_type else section.get_all_channels()
    if len(result) < count:
        raise RuntimeError(f"Missing Sequencer channels for {track.get_name()}")
    return result[:count]


def bake(sequence, actors):
    def tagged(tag):
        matches = [actor for actor in actors if actor.actor_has_tag(tag)]
        if len(matches) != 1:
            raise RuntimeError(f"Expected one {tag}, found {len(matches)}")
        return matches[0]

    sequence.set_display_rate(ue.FrameRate(FPS, 1))
    sequence.set_playback_start(0)
    sequence.set_playback_end(LENGTH * len(SHOTS))
    camera, light = tagged("OpeningCamera"), tagged("OpeningKey")
    cam, lens = bind_component(sequence, camera, camera.camera_component)
    _, key = bind_component(sequence, light, light.get_component_by_class(ue.DirectionalLightComponent))
    transform = cam.add_track(ue.MovieScene3DTransformTrack)
    fov = property_track(lens, ue.MovieSceneFloatTrack, "FieldOfView")
    intensity = property_track(key, ue.MovieSceneFloatTrack, "Intensity")
    color = property_track(key, ue.MovieSceneColorTrack, "LightColor")
    eclipse = [property_track(sequence.add_possessable(actor), ue.MovieSceneVisibilityTrack, "bHidden")
               for actor in actors if actor.actor_has_tag("OpeningEclipse")]
    if len(eclipse) != 2:
        raise RuntimeError("Expected both the black disc and its halo")
    cuts = sequence.add_track(ue.MovieSceneCameraCutTrack)
    binding = ue.MovieSceneObjectBindingID()
    binding.set_editor_property("Guid", cam.get_id())
    for beat, shot in enumerate(SHOTS):
        first = beat * LENGTH
        cut = cuts.add_section()
        cut.set_range(first, first + LENGTH)
        cut.set_editor_property("CameraBindingID", binding)
        # Independent sections avoid interpolation across hard cuts.
        movement = channels(transform, first, 9, ue.MovieSceneScriptingDoubleChannel)
        for frame in range(LENGTH):
            for channel, value in zip(movement, pose(beat, frame)):
                channel.add_key(ue.FrameNumber(first + frame), value, 0.,
                                ue.MovieSceneTimeUnit.DISPLAY_RATE, ue.MovieSceneKeyInterpolation.LINEAR)
        channels(fov, first, 1)[0].set_default(float(shot[3]))
        channels(intensity, first, 1)[0].set_default(shot[4])
        for channel, value in zip(channels(color, first, 4), (*map(linear, shot[5]), 1.)):
            channel.set_default(value)
        for track in eclipse:
            # Visibility sections store visible, even though the bound property is bHidden.
            channels(track, first, 1)[0].set_default(beat == 1)


def configure(preset, directory):
    setting = preset.find_or_add_setting_by_class
    setting(ue.MoviePipelineGameOverrideSetting)  # defaults to MoviePipelineGameMode
    setting(ue.MoviePipelineDeferredPassBase)
    setting(ue.MoviePipelineImageSequenceOutput_PNG)
    aa = setting(ue.MoviePipelineAntiAliasingSetting)
    aa.set_editor_property("spatial_sample_count", 4)
    aa.set_editor_property("temporal_sample_count", 1)
    aa.set_editor_property("engine_warm_up_count", 16)
    aa.set_editor_property("render_warm_up_count", 16)
    out = setting(ue.MoviePipelineOutputSetting)
    out.set_editor_property("output_resolution", ue.IntPoint(1920, 1080))
    out.set_editor_property("output_directory", ue.DirectoryPath(path=directory.as_posix()))
    out.set_editor_property("file_name_format", "Dawn{frame_number}")
    out.set_editor_property("zero_pad_frame_numbers", 4)
    out.set_editor_property("override_existing_output", False)


def main():
    args = ue.SystemLibrary.get_command_line()
    match = re.search(r"(?:^|\s)-DawnTake=([A-Za-z0-9_]{1,40})(?=\s|$)", args)
    if not match:
        raise RuntimeError("Specify a new take such as -DawnTake=Review01")
    take = match.group(1)
    folder = f"/Game/WarlockStory/Dev/BlackDawnMRQ/{take}"
    directory = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / "BlackDawnMRQ" / take
    if directory.exists() or ue.EditorAssetLibrary.does_directory_exist(folder):
        raise RuntimeError("Existing take, select another -DawnTake to preserve the earlier version")
    if not ue.get_editor_subsystem(ue.LevelEditorSubsystem).load_level(MAP):
        raise RuntimeError(f"Unable to open {MAP}")
    tools = ue.AssetToolsHelpers.get_asset_tools()
    sequence = tools.create_asset("LS_BlackDawn", folder, ue.LevelSequence, ue.LevelSequenceFactoryNew())
    preset = tools.create_asset("MRQ_BlackDawn", folder, ue.MoviePipelinePrimaryConfig,
                                ue.MoviePipelinePrimaryConfigFactory())
    if not sequence or not preset:
        raise RuntimeError("Could not create sequence and MRQ preset")
    bake(sequence, ue.get_editor_subsystem(ue.EditorActorSubsystem).get_all_level_actors())
    configure(preset, directory)
    for asset in (sequence, preset):
        if not ue.EditorAssetLibrary.save_loaded_asset(asset, False):
            raise RuntimeError(f"Failed to save {asset.get_path_name()}")
    directory.mkdir(parents=True)
    with (directory / "BlackDawn.srt").open("x", encoding="utf-8") as subtitles:
        for i, caption in enumerate(CAPTIONS):
            subtitles.write(f"{i+1}\n00:00:{i*7:02d},000 --> 00:00:{(i+1)*7:02d},000\n{caption}\n\n")
    ue.log(f"Prepared {folder}. Run MRQ separately. Expect Dawn0000.png through Dawn0503.png in {directory}")


if __name__ == "__main__":
    main()
