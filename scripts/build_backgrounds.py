#!/usr/bin/env python3
"""Builds the looping background clips in data/backgrounds/*.mp4 from Wikimedia Commons files (data/backgrounds.json
says which file, which seconds, the crop and the licence). Run by hand when a pick changes; the demos only play the
clips.

    scripts/build_backgrounds.py <key> --source <file>   # one clip; the source is the Commons video's 720p transcode
                                                         # (kept out of the repo) or the committed photo
    scripts/build_backgrounds.py measure <key>           # mean / brightest luma of a built clip, every half second

Each clip: 1280x720, 30 fps, H.264 (High, yuv420p, +faststart, no audio), for Unreal's Media Framework.
  - from a video: the chosen seconds, cropped toward the centre (to lose a window edge or a sign at the border),
    scaled to 1280x720;
  - from a photo (where Commons has no usable video): a 20 s drone-style push and pan across it, 10 % in and a
    third of the way across;
then blurred (box blur, radius 7, three passes, as the photos were) and darkened to 42 %, and played forward then
backward so the loop has no jump. Nothing is added; nothing in the picture is changed but the framing, blur and
brightness.
"""
import hashlib
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
JSON = os.path.join(ROOT, "data", "backgrounds.json")
FFMPEG = os.environ.get("FFMPEG", "/opt/homebrew/bin/ffmpeg")
W, H, FPS = 1280, 720, 30
PUSH_SECONDS = 20
TREAT = "boxblur=7:3,colorchannelmixer=rr=0.25:gg=0.25:bb=0.25"


def load():
    with open(JSON, encoding="utf-8") as f:
        return json.load(f)


def build(key, source):
    data = load()
    e = data["backgrounds"][key]
    out = os.path.join(ROOT, e["file"])
    c = e.get("crop", 1.0)
    if e["kind"] == "video":
        a, b = e["seconds"]
        inputs = ["-ss", str(a), "-to", str(b), "-i", source]
        frame = f"fps={FPS},crop=iw*{c}:ih*{c},scale={W}:{H}:flags=lanczos,setsar=1"
    else:
        n = PUSH_SECONDS * FPS
        inputs = ["-loop", "1", "-framerate", str(FPS), "-t", str(PUSH_SECONDS), "-i", source]
        # Up to 3840x2160 first so the push is smooth, then zoom 1.00 -> 1.10 while panning a third of the way across.
        frame = (f"scale=3840:2160:force_original_aspect_ratio=increase,crop=3840:2160,"
                 f"zoompan=z='1+0.10*on/{n}':x='(iw-iw/zoom)*(0.33+0.33*on/{n})':y='(ih-ih/zoom)*0.5':d=1:s={W}x{H}:fps={FPS},setsar=1")
    graph = f"[0:v]{frame},{TREAT},format=yuv420p,split[f][r];[r]reverse[b];[f][b]concat=n=2:v=1:a=0[v]"
    cmd = [FFMPEG, "-y", "-loglevel", "error", *inputs, "-filter_complex", graph, "-map", "[v]", "-an",
           "-c:v", "libx264", "-profile:v", "high", "-pix_fmt", "yuv420p", "-crf", "26", "-preset", "slow",
           "-g", str(FPS * 2), "-movflags", "+faststart", out]
    subprocess.run(cmd, check=True)
    e["sha256"] = hashlib.sha256(open(out, "rb").read()).hexdigest()
    e["bytes"] = os.path.getsize(out)
    e["luma"] = measure(out)
    with open(JSON, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=1, ensure_ascii=False)
        f.write("\n")
    print(f"{key}: {e['file']} {e['bytes'] / 1e6:.1f} MB, mean luma {e['luma']['mean']} (darkest frame "
          f"{e['luma']['mean_min']}, brightest frame {e['luma']['mean_max']}), brightest pixel {e['luma']['max']}")


def measure(path):
    """Luma 0-255 (BT.601 full range) of a frame every half second at 320x180."""
    raw = subprocess.run([FFMPEG, "-loglevel", "error", "-i", path, "-vf", "fps=2,scale=320:180:flags=area,format=gray",
                          "-f", "rawvideo", "-"], check=True, capture_output=True).stdout
    size = 320 * 180
    frames = [raw[i:i + size] for i in range(0, len(raw) - size + 1, size)]
    means = [sum(f) / size for f in frames]
    # The brightest pixel, ignoring the top 0.1 % (single hot pixels).
    tops = [sorted(f)[int(size * 0.999)] for f in frames]
    return {"mean": round(sum(means) / len(means)), "mean_min": round(min(means)), "mean_max": round(max(means)),
            "max": max(tops), "frames": len(frames)}


def main():
    a = sys.argv[1:]
    if len(a) == 2 and a[0] == "measure":
        print(json.dumps(measure(os.path.join(ROOT, load()["backgrounds"][a[1]]["file"]))))
    elif len(a) == 3 and a[1] == "--source":
        build(a[0], a[2])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
