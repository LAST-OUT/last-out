"""LAST OUT: (re)builds the material set, moving the photo surfaces onto the photo masters. -LORetune re-applies their settings."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lo_materials  # noqa: E402

lo_materials.materials()
