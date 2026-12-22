import Clutter from 'gi://Clutter';
import GLib from 'gi://GLib';
import GObject from 'gi://GObject';
import Meta from 'gi://Meta';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';

const Sprite = GObject.registerClass({
    GTypeName: 'CursorVivoSprite', Implements: [Clutter.Content],
}, class Sprite extends GObject.Object {
    vfunc_paint_content(actor, parent) {
        if (!this.image) return;
        const filters = actor.get_content_scaling_filters();
        const node = new Clutter.TextureNode(this.image, null, ...filters);
        node.add_rectangle(actor.get_content_box());
        parent.add_child(node);
    }
});

export default class CursorVivo extends Extension {
    enable() {
        if (!Meta.is_wayland_compositor()) return;
        this.cfg = this.getSettings();
        this.tracker = Meta.CursorTracker.get_for_display(global.display);
        this.actor = new Clutter.Actor({content: new Sprite(), reactive: false, visible: false});
        Main.uiGroup.add_child(this.actor);
        this.points = [];
        this.preview = this.cfg.connect('changed::preview', () => { this.test = true; });
        this.timer = GLib.timeout_add(GLib.PRIORITY_DEFAULT, 16, () => {
            try { this.tick(); } catch (e) {
                this.restore();
                console.error(e);
                this.timer = 0;
                return GLib.SOURCE_REMOVE;
            }
            return GLib.SOURCE_CONTINUE;
        });
    }
    restore() {
        if (this.hidden) this.tracker.set_pointer_visible(true);
        this.hidden = false;
        this.actor.hide();
        this.actor.content.image = null;
    }
    shake(x, y, t) {
        const pts = this.points;
        const last = pts.at(-1);
        if (last && t-last.t > 155) pts.length = 0;
        if (last && x === last.x && y === last.y) return false;
        pts.push({x,y,t});
        while (t-pts[0].t > 480) pts.shift();
        const k = 0.86 ** (this.cfg.get_int('sensitivity')-5);
        for (const key of ['x','y']) {
            let pivot = pts[0][key], dir = 0, turns = 0, dist = 0, at;
            for (const p of pts) {
                const delta = p[key]-pivot;
                if (dir*delta > 0 || Math.abs(delta) >= 34*k) {
                    if (dir*delta < 0) { turns++; at = p; }
                    dir = Math.sign(delta);
                    dist += Math.abs(delta);
                    pivot = p[key];
                }
            }
            if (turns >= 3 && at === pts.at(-1) && dist >= 215*k) return true;
        }
        return false;
    }
    tick() {
        const t = GLib.get_monotonic_time()/1000;
        const [x,y,mask] = global.get_pointer();
        const cfg = this.cfg;
        const test = this.test;
        this.test = false;
        if (!cfg.get_boolean('enabled') || (mask & 0x700) || Main.sessionMode.isLocked) {
            this.points.length = 0;
            if (this.hidden) this.restore();
            return;
        }
        const duration = cfg.get_int('duration');
        const max = cfg.get_int('maximum');
        if (test || this.shake(x,y,t)) {
            if (!this.hidden && !this.tracker.get_pointer_visible()) return;
            this.target = test ? max : Math.min(max, this.hidden ? this.target+1.25 : 4);
            this.until = t+duration+cfg.get_int('hold');
            if (!this.hidden) this.scale = 1;
        } else if (!this.hidden) return;
        const texture = this.tracker.get_sprite();
        if (!texture || t >= this.until) { this.restore(); return; }
        const u = Math.min(1,(this.until-t)/duration);
        const goal = Math.min(max,this.target);
        this.scale = u < 1 ? 1+(goal-1)*u*u*(3-2*u) :
            Math.min(max, this.scale+(goal-this.scale)*(1-Math.exp(-68/duration)));
        const [hx,hy] = this.tracker.get_hot();
        const w = texture.get_width(), h = texture.get_height();
        const factor = Math.max(1,Math.floor((w+h)/2/Math.max(1,Meta.prefs_get_cursor_size())+.1));
        const ratio = this.scale/factor;
        this.actor.content.image = texture;
        this.actor.content.invalidate();
        this.actor.set_size(w*ratio,h*ratio);
        this.actor.set_position(x-hx*ratio,y-hy*ratio);
        if (!this.hidden) {
            this.actor.show();
            this.hidden = true;
            this.tracker.set_pointer_visible(false);
        }
    }
    disable() {
        if (!this.actor) return;
        if (this.timer) GLib.Source.remove(this.timer);
        this.cfg.disconnect(this.preview);
        this.restore();
        this.actor.destroy();
        this.actor = this.tracker = this.cfg = null;
    }
}
