from pathlib import Path
import struct, json, cairo, gi
gi.require_version("Rsvg","2.0")
from gi.repository import Rsvg
base=Path(__file__).resolve().parent
def frames(path):
    b=path.read_bytes()
    for i in range(struct.unpack_from('<I',b,12)[0]):
        kind,size,pos=struct.unpack_from('<III',b,16+12*i)
        if kind!=0xfffd0002: continue
        w,h,x,y=struct.unpack_from('<4I',b,pos+16)
        yield size,(w,h,x,y,b[pos+36:pos+36+w*h*4])
def render(folder,info,small_width,small_height,scale):
    w,h=small_width*scale,small_height*scale
    img=cairo.ImageSurface(cairo.FORMAT_ARGB32,w,h)
    svg=Rsvg.Handle.new_from_file(str(folder/info['filename']))
    rect=Rsvg.Rectangle();rect.width=w;rect.height=h
    svg.render_document(cairo.Context(img),rect)
    img.flush()
    return w,h,round(info['hotspot_x']*w/small_width),round(info['hotspot_y']*h/small_height),bytes(img.get_data())
def generate():
    for theme in (Path.home()/'.local/share/icons/catppuccin-mocha-mauve-cursors', Path('/usr/share/icons/Adwaita')):
        count=0
        for p in sorted((theme/'cursors').iterdir()):
            if p.is_symlink() or not p.is_file():continue
            sizes={}
            for s,frame in frames(p):sizes.setdefault(s,[]).append(frame)
            folder=theme/'cursors_scalable'/p.name
            meta=folder/'metadata.json'
            for i,small in enumerate(sizes.get(24,[])):
                if meta.exists():
                    info=json.loads(meta.read_text())[i]
                    for scale in (4, 8, 15):
                        yield small,render(folder,info,small[0],small[1],scale)
                    count+=1
                    continue
                elif i<len(sizes.get(96,[])):large=sizes[96][i]
                else:continue
                yield small,large
                count+=1
        print(theme.name,count)
with (base/'atlas.tmp').open('wb') as f:
    for s,l in generate():
        f.write(struct.pack('<8I',*s[:4],*l[:4]))
        f.write(s[4]);f.write(l[4])
(base/'atlas.tmp').replace(base/'atlas.bin')
