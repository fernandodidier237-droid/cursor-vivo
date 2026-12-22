#!/usr/bin/python3
from pathlib import Path
import gi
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
    win=Adw.ApplicationWindow(application=app,title='Cursor Vivo',default_width=560,default_height=630)
    view=Adw.ToolbarView()
    win.set_content(view)
    bar=Adw.HeaderBar()
    view.add_top_bar(bar)
    scroll=Gtk.ScrolledWindow(hscrollbar_policy=Gtk.PolicyType.NEVER)
    view.set_content(scroll)
    clamp=Adw.Clamp(maximum_size=580)
    scroll.set_child(clamp)
    box=Gtk.Box(orientation=Gtk.Orientation.VERTICAL,spacing=16,margin_start=22,margin_end=22,margin_top=12,margin_bottom=22)
    clamp.set_child(box)
    status=Adw.PreferencesGroup()
    box.append(status)
    switch=Adw.SwitchRow(title='Ampliar al agitar',subtitle='Mueve el mouse de lado a lado para localizarlo.')
    prefs.bind('enabled',switch,'active',Gio.SettingsBindFlags.DEFAULT)
    status.add(switch)
    group=Adw.PreferencesGroup(title='Movimiento')
    box.append(group)
    controls=[]
    for key,label,low,high,step,unit in [
        ('maximum','Tamaño máximo',2,30,1,'×'),
        ('sensitivity','Sensibilidad',1,10,1,' / 10'),
        ('hold','Tiempo ampliado',100,1500,10,' ms'),
        ('duration','Duración de la animación',80,500,10,' ms')]:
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
    info=Gtk.Label(label='Escribe un número y pulsa Enter o cambia de campo para guardarlo. También puedes usar los deslizadores.',wrap=True,xalign=0,css_classes=['dim-label'])
    box.append(info)
    test=Gtk.Button(label='Probar sobre el puntero',css_classes=['suggested-action','pill'],halign=Gtk.Align.CENTER)
    test.connect('clicked',lambda b:prefs.set_int('preview',(prefs.get_int('preview')+1)%1000000))
    prefs.bind('enabled',test,'sensitive',Gio.SettingsBindFlags.GET)
    box.append(test)
    reset=Gtk.Button(label='Restablecer valores',css_classes=['flat'],halign=Gtk.Align.CENTER)
    reset.connect('clicked',lambda b:[prefs.reset(k) for k in controls])
    box.append(reset)
    win.present()

app.connect('activate',open_panel)
if __name__ == '__main__':
    app.run(None)
