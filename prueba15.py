import gi,subprocess,time
gi.require_version('Gtk','3.0')
from gi.repository import Gtk,Gdk,GLib
w=Gtk.Window(type=Gtk.WindowType.POPUP)
w.set_default_size(640,250);w.move(150,160);w.show_all()
s=Gdk.Display.get_default();pointer=s.get_default_seat().get_pointer();screen,x0,y0=pointer.get_position()
def move(x):pointer.warp(screen,x,300);s.flush()
def cursor(name):w.get_window().set_cursor(Gdk.Cursor.new_from_name(s,name));s.flush()
def size():
 a=subprocess.run(['xdotool','search','--onlyvisible','--name','^Cursor Vivo$','getwindowgeometry','%@'],capture_output=True,text=True)
 return a.stdout.strip().split('\n')[-1]
i=0
def step():
 global i
 if i==0:cursor('default')
 if i<10: move(260+i*28)
 if i==11:print('straight',size())
 if 15<=i<95:move(460+int(105*__import__('math').cos((i-15)*.78)))
 if i==35:print('shake',size())
 if i==39:cursor('pointer')
 if i==42:print('hand',size())
 if i==43:cursor('text')
 if i==46:print('text',size())
 if i in (30,38,49,60,72,90,102,110):print(i,size())
 if i==120:
  print('end',size());w.destroy();pointer.warp(screen,x0,y0);s.flush();Gtk.main_quit();return False
 i+=1;return True
GLib.timeout_add(25,step);Gtk.main()
