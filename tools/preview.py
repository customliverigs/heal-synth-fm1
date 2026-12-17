"""Capture one full breathing cycle from the host build, including its audio."""
from pathlib import Path
from tempfile import TemporaryDirectory
from subprocess import run
from PIL import Image
import hashlib

dist = Path("dist")
dist.mkdir(exist_ok=True)
with TemporaryDirectory(dir="build") as scratch:
    root = Path(scratch)
    script = root/"cycle.txt"
    script.write_text("wait 600\nmaster 4096\nturn PRESET -1\ntap HOME\ntap PLAY\nwait 550\nwav audition.wav\n"
                      + "".join(f"wait 50\nshot {n:03}.png\n" for n in range(128))
                      + "wavstop\n")
    run(["build/app/build/host/heal_host", script, root], check=True, capture_output=True)
    labels, motion = set(), set()
    for n in range(128):
        with Image.open(root/f"{n:03}.png") as frame:
            assert frame.size == (240,240)
            labels.add(frame.crop((0,0,240,50)).tobytes() + frame.crop((0,152,240,240)).tobytes())
            motion.add(hashlib.sha256(frame.crop((0,50,240,152)).tobytes()).digest())
    print(f"{len(motion)} unique scene frames, {len(labels)} sets of title and footer pixels")
    assert len(labels)==1 and len(motion)>=120
    encode = ["ffmpeg","-v","error","-y","-framerate","20","-i",root/"%03d.png"]
    run(encode+["-i",root/"audition.wav","-vf","scale=720:720:flags=neighbor,format=yuv420p",
                "-c:v","libx264","-crf","14","-c:a","aac","-b:a","192k","-af",
                "afade=t=in:d=0.2,afade=t=out:st=6:d=0.4","-movflags","+faststart",
                "-shortest",dist/"Heal-Illumination.mp4"], check=True)
    run(encode+["-filter_complex","[0:v]scale=480:480:flags=neighbor,split[a][b];"
                "[a]palettegen[p];[b][p]paletteuse=dither=bayer:bayer_scale=3:diff_mode=rectangle",
                "-loop","0",dist/"Heal-Illumination.gif"], check=True)
