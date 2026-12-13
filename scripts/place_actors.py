"""Places the graphics that aren't in level Main yet, at their documented spots, and saves the level.

Runs inside the editor (editor Python), once, at launch:

    UnrealEditor CommonCourtBroadcast.uproject -ExecutePythonScript="<repo>/scripts/place_actors.py"

The same as the click steps in the docs (Place Actors -> the class -> Details: Location, Rotation Z -90, label):
an actor that is already placed is left exactly where it is. Writes what it did to Saved/CCChecks/place_actors.txt.
"""
import os

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
REPORT = os.path.join(HERE, "..", "Saved", "CCChecks", "place_actors.txt")
ORIGIN_X, ORIGIN_Z, PLANE_Y = 496.0, 147.0, 100.0

# class name, actor label, canvas rectangle (x, y, w, h) of the graphic's box (its centre goes on the canvas).
PLACE = [
    ("CCSlate", "CCSlate", (96, 54, 1728, 972)),
    ("CCLeftPanel", "CCLeftPanel", (96, 256, 400, 530)),
]


def main():
    lines = []
    world = unreal.EditorLevelLibrary.get_editor_world()
    actors = unreal.EditorLevelLibrary.get_all_level_actors()
    changed = False
    for cls_name, label, (x, y, w, h) in PLACE:
        cls = getattr(unreal, cls_name, None)
        if cls is None:
            lines.append(f"FAIL {cls_name}: no such class (build the C++ first)")
            continue
        have = [a for a in actors if isinstance(a, cls)]
        if have:
            lines.append(f"OK {cls_name}: already placed ({have[0].get_actor_label()}), left as is")
            continue
        cx, cy = x + w / 2.0, y + h / 2.0
        loc = unreal.Vector(ORIGIN_X - cx, PLANE_Y, ORIGIN_Z - cy)
        actor = unreal.EditorLevelLibrary.spawn_actor_from_class(cls, loc, unreal.Rotator(0.0, 0.0, -90.0))
        actor.set_actor_label(label)
        changed = True
        lines.append(f"PLACED {cls_name} as {label} at {loc.x:.0f},{loc.y:.0f},{loc.z:.0f} (canvas {x},{y},{w},{h}), rotation Z -90")
    if changed:
        ok = unreal.EditorLevelLibrary.save_current_level()
        lines.append("SAVED level" if ok else "FAIL saving the level")
    lines.append(f"world {world.get_name() if world else '?'}")
    os.makedirs(os.path.dirname(REPORT), exist_ok=True)
    with open(REPORT, "w") as f:
        f.write("\n".join(lines) + "\n")
    for line in lines:
        unreal.log(f"place_actors: {line}")


main()
