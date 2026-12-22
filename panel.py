#!/usr/bin/python3
from pathlib import Path
import gi
import os,json,math,locale
english=(locale.getlocale()[0] or 'es').startswith('en')
def tr(es,en):
    return en if english else es

gi.require_version('Gtk','4.0')
gi.require_version('Adw','1')
from gi.repository import Adw, Gtk, Gio, GLib
root=Path(__file__).resolve().parent
folder=root/'schemas' if (root/'schemas').exists() else root/'wayland/schemas'
source=Gio.SettingsSchemaSource.new_from_directory(str(folder),Gio.SettingsSchemaSource.get_default(),False)
prefs=Gio.Settings.new_full(source.lookup('io.github.cursorvivo',False),None,None)
app=Adw.Application(application_id='io.github.cursorvivo.Panel')

def open_panel(app):
    if app.get_active_window():
        app.get_active_window().present()
        return
    win=Adw.ApplicationWindow(application=app,title='Cursor Vivo',default_width=570,default_height=775)
    view=Adw.ToolbarView()
    win.set_content(view)
    bar=Adw.HeaderBar()
    view.add_top_bar(bar)
    updates=Gtk.Button(icon_name='software-update-available-symbolic',tooltip_text=tr('Actualizaciones en GitHub','Updates on GitHub'))
    updates.connect('clicked',lambda *_:Gtk.show_uri(win,'https://github.com/fernandodidier237-droid/cursor-vivo/releases/latest',0))
    bar.pack_end(updates)
    scroll=Gtk.ScrolledWindow(hscrollbar_policy=Gtk.PolicyType.NEVER)
    view.set_content(scroll)
    clamp=Adw.Clamp(maximum_size=580)
    scroll.set_child(clamp)
    box=Gtk.Box(orientation=Gtk.Orientation.VERTICAL,spacing=16,margin_start=22,margin_end=22,margin_top=12,margin_bottom=22)
    clamp.set_child(box)
    hero=Gtk.Box(spacing=14,margin_start=8)
    hero.append(Gtk.Picture.new_for_filename(str(root/'cursor-vivo.svg')))
    hero.get_first_child().set_size_request(64,64)
    hero.get_first_child().set_can_shrink(True)
    labels=Gtk.Box(orientation=Gtk.Orientation.VERTICAL,valign=Gtk.Align.CENTER)
    labels.append(Gtk.Label(label="Cursor Vivo  3.2.0",xalign=0,css_classes=['title-2']))
    labels.append(Gtk.Label(label=tr("Agita, localiza y sigue trabajando.","Shake, locate and carry on."),xalign=0,css_classes=['dim-label']))
    hero.append(labels)
    box.append(hero)
    status=Adw.PreferencesGroup()
    box.append(status)
    switch=Adw.SwitchRow(title=tr('Ampliar al agitar','Enlarge on shake'),subtitle=tr('Mueve el mouse de lado a lado para localizarlo.','Move your mouse side to side to find it.'))
    prefs.bind('enabled',switch,'active',Gio.SettingsBindFlags.DEFAULT)
    status.add(switch)
    def combo(parent,title,options,key):
        row=Adw.ComboRow(title=title,model=Gtk.StringList.new(options))
        row.set_selected(prefs.get_int(key))
        parent.add(row)
        return row
    profile=combo(status,tr("Perfil","Profile"),[tr("Trabajo","Work"),tr("Juegos","Gaming"),tr("Presentación","Presentation")],"profile")
    def choose(row,*args):
        keys=['neural','maximum','hold','duration','sensitivity','halo','color','gaming','contrast','animation','adaptive','excluded','double-ctrl','monitors']
        data=json.loads(prefs.get_string('profiles'))
        data[str(prefs.get_int('profile'))]={k:prefs[k] for k in keys}
        prefs.set_string('profiles',json.dumps(data))
        index=row.get_selected()
        prefs.set_int('profile',index)
        values=data.get(str(index),[{},dict(gaming=True,maximum=6,sensitivity=3),dict(halo=True,maximum=20,hold=800)][index])
        for k in keys:
            prefs[k]=values.get(k,prefs.get_default_value(k).unpack())
    profile.connect('notify::selected',choose)
    test=Gtk.Button(label=tr('Probar sobre el puntero','Preview on pointer'),css_classes=['suggested-action','pill'],halign=Gtk.Align.CENTER)
    test.connect('clicked',lambda b:prefs.set_int('preview',(prefs.get_int('preview')+1)%1000000))
    prefs.bind('enabled',test,'sensitive',Gio.SettingsBindFlags.GET)
    import preview
    canvas=Gtk.DrawingArea(content_height=110)
    start=[None]
    def draw(area,c,w,h):
        t=0 if start[0] is None else (GLib.get_monotonic_time()-start[0])/1000/prefs['duration']
        rgb=tuple(int(prefs['color'][i:i+2],16)/255 for i in [1,3,5])
        preview.paint(c,w,h,t,prefs['animation'],prefs['maximum'],prefs['halo'],rgb)
    def frame(*args):
        canvas.queue_draw()
        if GLib.get_monotonic_time()-start[0]>3100*prefs['duration']:
            start[0]=None
            return False
        return True
    def play(*args):
        if start[0] is None:canvas.add_tick_callback(frame)
        start[0]=GLib.get_monotonic_time()
    canvas.set_draw_func(draw)
    click=Gtk.GestureClick()
    click.connect('pressed',play)
    canvas.add_controller(click)
    canvas.set_cursor_from_name('pointer')
    canvas.set_tooltip_text(tr('Pulsa para simular la animación','Click to simulate the animation'))
    prefs.connect('changed',play)
    box.append(canvas)
    box.append(test)
    group=Adw.PreferencesGroup(title=tr('Movimiento','Motion'))
    box.append(group)
    controls=[]
    for key,label,low,high,step,unit in [
        ('maximum',tr('Tamaño máximo','Maximum size'),2,30,1,'×'),
        ('sensitivity',tr('Sensibilidad','Sensitivity'),1,10,1,' / 10'),
        ('hold',tr('Tiempo ampliado','Hold time'),100,1500,10,' ms'),
        ('duration',tr('Duración de la animación','Animation duration'),80,500,10,' ms')]:
        row=Adw.ActionRow(title=label)
        group.add(row)
        scale=Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL,low,high,step)
        scale.set_size_request(115,-1)
        scale.set_round_digits(0)
        scale.set_valign(Gtk.Align.CENTER)
        value=Gtk.SpinButton(adjustment=scale.get_adjustment(),digits=0,
                             numeric=True,snap_to_ticks=False,width_chars=4,
                             valign=Gtk.Align.CENTER)
        value.set_tooltip_text(f'{label} ({low}–{high})')
        row.add_suffix(scale)
        row.add_suffix(value)
        row.add_suffix(Gtk.Label(label=unit.strip(),width_chars=4,xalign=0))
        row.set_activatable_widget(value)
        def refresh(*args,k=key,s=scale):
            s.set_value(prefs.get_int(k))
        refresh()
        prefs.connect('changed::'+key,refresh)
        scale.connect('value-changed',lambda s,k=key:prefs.set_int(k,round(s.get_value())))
        controls.append(key)
    info=Gtk.Label(label=tr('Escribe un número y pulsa Enter o cambia de campo para guardarlo. También puedes usar los deslizadores.','Enter a number and press Enter or use the sliders.'),wrap=True,xalign=0,css_classes=['dim-label'])
    box.append(info)
    style=Adw.PreferencesGroup(title=tr("Aspecto y gestos","Appearance and gestures"))
    box.append(style)
    styles=[tr('Suave','Smooth'),tr('Rápido','Quick'),tr('Elástico','Elastic'),tr('Rebote','Bounce'),tr('Instantáneo','Instant')]
    anim=combo(style,tr('Animación','Animation'),styles,'animation')
    anim.connect('notify::selected',lambda r,*_:prefs.set_int('animation',r.get_selected()))
    prefs.connect('changed::animation',lambda *_:anim.set_selected(prefs['animation']))
    def toggle(parent,key,title,detail=''):
        row=Adw.SwitchRow(title=title,subtitle=detail)
        prefs.bind(key,row,'active',Gio.SettingsBindFlags.DEFAULT)
        parent.add(row)
    toggle(style,'adaptive',tr('Crecimiento según la velocidad','Speed-sensitive growth'))
    toggle(style,'double-ctrl',tr('Pulsar Ctrl dos veces','Double-tap Ctrl'))
    toggle(style,'halo',tr('Halo de color','Colored halo'))
    color=Gtk.ColorButton(valign=Gtk.Align.CENTER)
    cr=Adw.ActionRow(title=tr('Color del halo','Halo color'))
    cr.add_suffix(color)
    style.add(cr)
    from gi.repository import Gdk
    def sync_color(*args):
        rgba=Gdk.RGBA()
        rgba.parse(prefs['color'])
        color.set_rgba(rgba)
    def set_color(b):
        c=b.get_rgba()
        prefs['color']='#%02x%02x%02x'%tuple(round(i*255) for i in (c.red,c.green,c.blue))
    color.connect('color-set',set_color)
    prefs.connect('changed::color',sync_color)
    sync_color()
    if os.environ.get('XDG_SESSION_TYPE')=='x11':
        toggle(style,'neural',tr('Nitidez con IA local','Local AI sharpening'),
               tr('Reconstruye los bordes cuando falta una versión vectorial.', 'Reconstruct edges when vector artwork is unavailable.'))
        toggle(style,'contrast',tr('Halo de contraste automático','Automatic contrast halo'),tr('Elige blanco o negro al iniciar el gesto.','Chooses black or white at gesture start.'))
    toggle(style,'monitors',tr('Adaptar al monitor','Adjust to monitor height'))
    filters=Adw.PreferencesGroup(title=tr('Aplicaciones','Applications'))
    box.append(filters)
    toggle(filters,'gaming',tr('Modo gaming','Gaming mode'),tr('Desactiva el efecto en pantalla completa.','Suppress the effect in fullscreen.'))
    entry=Adw.EntryRow(title=tr('Clases de ventana excluidas, separadas por comas','Excluded window classes, comma separated'))
    prefs.bind('excluded',entry,'text',Gio.SettingsBindFlags.DEFAULT)
    filters.add(entry)
    controls.extend(['neural','adaptive','double-ctrl','halo','contrast','color','animation','monitors','gaming','excluded'])
    reset=Gtk.Button(label=tr('Restablecer valores','Reset current profile'),css_classes=['flat'],halign=Gtk.Align.CENTER)
    reset.connect('clicked',lambda b:[prefs.reset(k) for k in controls])
    box.append(reset)
    win.present()

app.connect('activate',open_panel)
if __name__ == '__main__':
    app.run(None)
