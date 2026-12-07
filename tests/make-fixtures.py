"""Recreate the synthetic samples. Requires FFmpeg, Pillow and Python 3."""
import subprocess
from pathlib import Path
from PIL import Image, ImageDraw

dest = Path(__file__).resolve().parent / "media"
dest.mkdir(exist_ok=True)
land = Image.new("RGB", (160, 90), "#ef312b")
ImageDraw.Draw(land).rectangle((0, 45, 159, 89), fill="#254adb")
for ext in ("jpg", "bmp", "tiff", "webp"):
    land.save(dest / ("bands." + ext))
exif = Image.Exif()
exif[274] = 6
land.save(dest / "oriented.jpeg", exif=exif)
portrait = Image.new("RGBA", (90, 160), (0, 0, 0, 0))
ImageDraw.Draw(portrait).rectangle((0, 0, 44, 159), fill="#398446")
portrait.save(dest / "portrait.png")
land.resize((64, 64)).save(dest / "image.ico")
land.save(dest / "animated.gif", save_all=True, append_images=[Image.new("RGB", land.size, "green")], duration=120, loop=0)
Image.new("RGB", (15000, 400), "#14648c").save(dest / "large.jpg")
(dest / "shape.svg").write_text('<svg xmlns="http://www.w3.org/2000/svg" width="120" height="80"><rect width="120" height="80" fill="#daa639"/></svg>')
(dest / "captions.srt").write_text("1\n00:00:00,100 --> 00:00:01,500\nRViewer subtitle fixture\n")
(dest / "captions.ass").write_text("[Script Info]\nScriptType: v4.00+\nPlayResX: 160\nPlayResY: 90\n[V4+ Styles]\nFormat: Name,Fontname,Fontsize,PrimaryColour,SecondaryColour,OutlineColour,BackColour,Bold,Italic,Underline,StrikeOut,ScaleX,ScaleY,Spacing,Angle,BorderStyle,Outline,Shadow,Alignment,MarginL,MarginR,MarginV,Encoding\nStyle: Default,Arial,12,&H00FFFFFF,&H000000FF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,1,0,2,4,4,4,1\n[Events]\nFormat: Layer,Start,End,Style,Name,MarginL,MarginR,MarginV,Effect,Text\nDialogue: 0,0:00:00.10,0:00:01.50,Default,,0,0,0,,ASS fixture\n")
def ff(*args):
    subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", *map(str,args)], check=True,cwd=dest)
def encode(name, codec, *, duration=2, pix="yuv420p", extra=()):
    ff("-f","lavfi","-i","color=red:size=160x90:rate=12,drawbox=y=45:w=160:h=45:color=blue:t=fill",
       "-t",duration,"-c:v",codec,"-threads","2","-pix_fmt",pix,*extra,name)
encode("avc.mp4","libx264",duration=48,extra=["-g","12"])
for pix, name in [("yuv420p","hevc.mp4"),("yuv420p10le","main10.mkv")]:
    encode(name,"libx265",pix=pix,extra=["-x265-params","pools=1:frame-threads=1:log-level=error"])
encode("vp8.webm","libvpx")
encode("vp9.webm","libvpx-vp9")
encode("av1.mkv","libaom-av1",extra=["-cpu-used","8"])
encode("part2.avi","mpeg4")
encode("mpeg2.mpg","mpeg2video")
encode("flash.flv","flv")
encode("windows.wmv","wmv2")
for name in ["transport.ts","transport.m2ts","quicktime.mov","mobile.3gp","movie.m4v"]:
    ff("-i","avc.mp4","-t","2","-c","copy",name)
ff("-i","mpeg2.mpg","-c","copy","program.mpeg")
ff("-display_rotation:v:0","90","-i","avc.mp4","-t","2","-c","copy","rotated.mov")
encode("anamorphic.mp4","libx264",extra=["-vf","setsar=2/1"])
ff("-i","avc.mp4","-f","lavfi","-i","sine=frequency=440:sample_rate=16000",
   "-i","captions.srt","-t","3","-map","0:v","-map","1:a","-map","1:a","-map","2:s",
   "-c:v","copy","-c:a","aac","-c:s","srt","tracks.mkv")
