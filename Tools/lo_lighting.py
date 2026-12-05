"""LAST OUT: grading pass on the lighting already in each map (no map rebuild).

Touches only the unbound PostProcessVolume, the sky light and the height fog that the map builders place.
Safe to rerun: every value is set, not multiplied. Maps without a post-process volume are left alone.
Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_lighting.py
"""
import unreal

MAPS = ("L_Outskirts", "L_RavensGate_Slice", "L_BlackPerch", "L_Opening")
ROOT = "/Game/LastOut/Maps/"

# Grade: matches the owner's screenshots. High-key and warm: bright exposure, golden sun, soft lifted shadows (never black),
# clean colour with saturated accents, light haze, no grain, barely any vignette.
LOOK = (
    ("auto_exposure_bias", 0.75),
    ("bloom_intensity", 0.45),
    ("vignette_intensity", 0.15),
    ("film_grain_intensity", 0.0),
    ("ambient_occlusion_intensity", 0.6),
    ("ambient_occlusion_radius", 120.0),
    ("color_saturation", unreal.Vector4(1.08, 1.08, 1.08, 1.0)),
    ("color_contrast", unreal.Vector4(0.96, 0.96, 0.96, 1.0)),
    ("color_saturation_highlights", unreal.Vector4(1.0, 1.0, 1.0, 1.0)),
    ("color_gain_highlights", unreal.Vector4(1.04, 1.0, 0.93, 1.0)),
    ("color_gain_shadows", unreal.Vector4(1.0, 1.0, 1.04, 1.0)),
    ("color_gamma_shadows", unreal.Vector4(1.12, 1.12, 1.14, 1.0)),
    ("sharpen", 0.3),
)
SUN = (4.4, unreal.LinearColor(1.0, 0.88, 0.72, 1.0))  # warm golden key light
SKY = 2.3
FOG = (unreal.LinearColor(0.55, 0.62, 0.72, 1.0), 0.005)  # warm sand haze

def log(text):
    unreal.log("LOBUILD " + text)


def grade(world_actors):
    done = []
    for actor in world_actors:
        if isinstance(actor, unreal.PostProcessVolume) and actor.get_editor_property("unbound"):
            look = actor.get_editor_property("settings")
            for key, value in LOOK:
                try:
                    look.set_editor_property("override_" + key, True)
                    look.set_editor_property(key, value)
                except Exception as e:  # a setting missing in this engine build: skip it, keep the rest
                    log("skip {} ({})".format(key, e))
            actor.set_editor_property("settings", look)
            done.append("post")
        elif isinstance(actor, unreal.DirectionalLight):
            sun = actor.get_component_by_class(unreal.DirectionalLightComponent)
            # Builders use 3.6 for the daylight sun; night maps use their own value and are left alone.
            if min(abs(sun.get_editor_property("intensity") - v) for v in (3.6, SUN[0])) < 0.01:
                sun.set_intensity(SUN[0])
                sun.set_light_color(SUN[1])
                done.append("sun")
        elif isinstance(actor, unreal.SkyLight):
            sky = actor.get_component_by_class(unreal.SkyLightComponent)
            # Builders use 1.7 for daylight maps; night maps use their own value and are left alone.
            if min(abs(sky.get_editor_property("intensity") - v) for v in (1.7, 1.4, 1.55, 2.3)) < 0.01:
                sky.set_intensity(SKY)
                done.append("sky")
        elif isinstance(actor, unreal.ExponentialHeightFog):
            fog = actor.get_component_by_class(unreal.ExponentialHeightFogComponent)
            if min(abs(fog.get_editor_property("fog_density") - v) for v in (0.006, 0.009, 0.013, 0.012, 0.005)) < 0.0001:
                fog.set_editor_property("fog_density", FOG[1])
                fog.set_editor_property("fog_inscattering_luminance", FOG[0])
                fog.set_editor_property("fog_height_falloff", 0.12)
                done.append("fog")
    return done


def main():
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    for name in MAPS:
        path = ROOT + name
        if not unreal.EditorAssetLibrary.does_asset_exist(path):
            log("no map " + name)
            continue
        if not unreal.EditorLoadingAndSavingUtils.load_map(path):
            log("load failed " + name)
            continue
        done = grade(eas.get_all_level_actors())
        if "post" not in done:
            log("left alone (no post volume) " + name)
            continue
        if not unreal.EditorLoadingAndSavingUtils.save_map(ues.get_editor_world(), path):
            raise RuntimeError("save failed " + name)
        log("graded {} : {}".format(name, ",".join(done)))


main()
