from pathlib import Path
import struct, json, gi
gi.require_version("Rsvg","2.0")
from gi.repository import Rsvg, Gio
import fcntl
base=Path.home()/'.cache/cursor-vivo'
base.mkdir(parents=True,exist_ok=True)
lock=(base/'lock').open('w')
fcntl.flock(lock,fcntl.LOCK_EX)
settings=Gio.Settings.new('org.gnome.desktop.interface')
size=settings.get_int('cursor-size')
name=settings.get_string('cursor-theme')
themes=[p/name for p in (Path.home()/'.local/share/icons', Path.home()/'.icons',Path('/usr/share/icons')) if (p/name/'cursors').is_dir()]
themes=list(dict.fromkeys(themes+[Path('/usr/share/icons/Adwaita')]))
def frames(path):
    b=path.read_bytes()
    for i in range(struct.unpack_from('<I',b,12)[0]):
        kind,size,pos=struct.unpack_from('<III',b,16+12*i)
        if kind!=0xfffd0002: continue
        w,h,x,y=struct.unpack_from('<4I',b,pos+16)
        yield size,(w,h,x,y,b[pos+36:pos+36+w*h*4])
def generate():
    for theme in themes:
        if not (theme/'cursors').is_dir():continue
        count=0
        for p in sorted((theme/'cursors').iterdir()):
            if p.is_symlink() or not p.is_file():continue
            sizes={}
            for s,frame in frames(p):sizes.setdefault(s,[]).append(frame)
            folder=theme/'cursors_scalable'/p.name
            meta=folder/'metadata.json'
            for i,small in enumerate(sizes.get(min(sizes,key=lambda n:abs(n-size)),[]) if sizes else []):
                if meta.exists() and max(small[:2])<=64:
                    infos=json.loads(meta.read_text())
                    if i>=len(infos):continue
                    info=infos[i]
                    svg=(folder/info['filename']).resolve()
                    if not svg.is_relative_to(theme.resolve()) or not svg.is_file():continue
                    _,sw,sh=Rsvg.Handle.new_from_file(str(svg)).get_intrinsic_size_in_pixels()
                    if not sw or not sh:continue
                    yield small,(0,0,round(info['hotspot_x']*65536/sw),round(info['hotspot_y']*65536/sh),str(svg).encode()+b'\0')
                    count+=1
                    continue
                elif i<len(sizes[max(sizes)]):large=sizes[max(sizes)][i]
                else:continue
                yield small,large
                count+=1
        print(theme.name,count)
with (base/'atlas.tmp').open('wb') as f:
    for s,l in generate():
        f.write(struct.pack('<9I',*s[:4],*l[:4],len(l[4])))
        f.write(s[4]);f.write(l[4]);f.write(bytes(-len(l[4])%4))
(base/'atlas.tmp').replace(base/'atlas3.bin')
