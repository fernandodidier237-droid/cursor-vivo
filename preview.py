"""Small normalized animation for the preferences panel and README."""
import math

def paint(c, width, height, t, mode, maximum, halo, color):
    v=max(0,min(1,t,3-t))
    k=[v*v*(3-2*v),1-(1-v)**3,v+.105*math.sin(3*math.pi*v),
       v*(1-.33*abs(math.sin(2*math.pi*v))),float(0<t<3)][mode]
    c.set_source_rgb(.105,.09,.18)
    c.paint()
    for i in range(8,width,20):
        for j in range(8,height,20):
            c.set_source_rgba(.85,.76,1,.23)
            c.arc(i,j,1,0,2*math.pi)
            c.fill()
    s=1+min(1,height/140)*3.5*(maximum-1)/29*k
    c.translate(width*.5-6*s+math.sin(t*math.pi*6)*24*max(0,1-t),height*.5-10*s)
    c.scale(s,s)
    c.set_source_rgb(*color)
    if halo and k>0:
        c.arc(2,2,9,0,math.tau)
        c.set_line_width(1)
        c.stroke()
    for x,y in [(0,0),(17,13),(10,13),(14,21),(10,23),(6,15),(0,21)]:
        c.line_to(x,y)
    c.close_path()
    c.set_line_join(1)
    c.set_line_width(2)
    c.set_source_rgb(.04,.03,.08)
    c.stroke_preserve()
    c.set_source_rgb(.94,.91,1)
    c.fill()
