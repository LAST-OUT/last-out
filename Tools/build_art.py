"""LAST OUT: builds every texture, material and mesh. Maps are not touched; run build_content.py for those.

  UnrealEditor-Cmd <uproject> -run=pythonscript -script=<root>/Tools/build_art.py [-LORebuildArt]
Everything is generated here. Nothing is downloaded. Replaced assets survive unless -LORebuildArt is given.
"""
import os
import sys
import unreal

sys.path.insert(0, os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Tools"))
import lo_arms
import lo_bay
import lo_exchange
import lo_body
import lo_city
import lo_downtown
import lo_underworks
import lo_station
import lo_exits
import lo_smuggler
import lo_infra
import lo_isle_kit
import lo_fob
import lo_safe
import lo_items
import lo_gear
import lo_head
import lo_materials
import lo_props
import lo_real
import lo_trucks

lo_materials.textures()
mats = lo_materials.materials()
body = lo_gear.measure()
lo_body.build_all(lo_materials.outfit_master())
lo_props.build(mats)
lo_gear.objects(mats)
lo_gear.clothing(mats, body)
lo_head.build(mats, lo_body.tops())
lo_arms.meshes(mats)
lo_arms.sights()
lo_arms.armor(mats, body)
lo_city.street(mats)
lo_real.build(mats)
lo_trucks.build(mats)
lo_bay.models(mats)
lo_exchange.models(mats)
lo_downtown.models(mats)
lo_underworks.models(mats)
lo_station.models(mats)
lo_exits.models(mats)
lo_smuggler.models(mats)
lo_infra.models(mats)
lo_infra.house_props(mats)
lo_items.models(mats)
lo_isle_kit.models(mats)
lo_fob.models(mats)
lo_safe.models(mats)
lo_materials.log("ART DONE")
