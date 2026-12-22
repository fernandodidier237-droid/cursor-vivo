#include <gio/gio.h>
static GSettings *prefs, *desktop;
static int maximum, duration, hold, enabled, preview;
static double threshold;
static void update_settings(void){
 maximum=g_settings_get_int(prefs,"maximum");
 duration=g_settings_get_int(prefs,"duration");
 hold=g_settings_get_int(prefs,"hold");
 enabled=g_settings_get_boolean(prefs,"enabled");
 threshold=pow(0.86,g_settings_get_int(prefs,"sensitivity")-5);
}
static void changed(GSettings *s,const char *key,gpointer unused){
 (void)s;(void)unused;
 update_settings();
 if(!strcmp(key,"preview"))preview=1;
}
static void regenerate(GSettings *s,const char *key,gpointer unused){
 (void)s;(void)key;(void)unused;
 char *script=g_build_filename(g_get_home_dir(),".local/share/cursor-vivo/atlas.py",NULL);
 char *args[]={"/usr/bin/python3",script,NULL};
 g_spawn_async(NULL,args,NULL,0,NULL,NULL,NULL,NULL);
 g_free(script);
}
static void settings_init(void){
 prefs=g_settings_new("io.github.cursorvivo");
 update_settings();
 g_signal_connect(prefs,"changed",G_CALLBACK(changed),NULL);
 desktop=g_settings_new("org.gnome.desktop.interface");
 g_signal_connect(desktop,"changed::cursor-theme",G_CALLBACK(regenerate),NULL);
 g_signal_connect(desktop,"changed::cursor-size",G_CALLBACK(regenerate),NULL);
}
