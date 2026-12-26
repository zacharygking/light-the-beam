// Two small parts for the beam:
//   spine  - a thin bar the WS2812B strip sticks to, held against the back of the tube so the
//            LEDs sit as far from the front wall as possible; prints flat
//   socket - a puck glued over the hole in the arena floor; the tube's foot drops in and the
//            wires go straight down through it
//
//   openscad -o exports/beam_spine.stl  -D part=\"spine\"  strip_holder.scad
//   openscad -o exports/beam_socket.stl -D part=\"socket\" strip_holder.scad

part = "spine";

tube_d    = 16;              // must match beam_tube.scad
tube_id   = tube_d - 2 * 0.45;   // inner diameter of the vase-mode tube (one 0.45 mm wall)
strip_w   = 10;              // WS2812B 60/m strip is 10 mm wide
led_count = 14;              // 14 x 16.67 = 233 mm of strip
led_pitch = 16.67;           // 60 LEDs per metre
spine_t   = 1.6;
spine_h   = 239;             // stops short of the tube's cone tip (tube_h 240): strip is 233 + wire notch

foot_d    = tube_d + 4;
socket_d  = 36;
socket_h  = 8;

$fn = 96;

module spine() {
    w = min(strip_w, tube_id - 0.6);
    r = tube_id / 2;
    back = sqrt(r * r - w * w / 4) - 0.25;                 // back face, against the tube wall
    foot_w = 2 * sqrt((r + 1) * (r + 1) - back * back);    // wider than the bore, so it seats in the tube's cone
    difference() {
        union() {
            // bar
            translate([-w / 2, -back, 0]) cube([w, spine_t, spine_h]);
            // foot, flush with the bar's back face so the whole spine lies flat on the bed
            translate([-foot_w / 2, -back, 0]) cube([foot_w, spine_t, 3.5]);
        }
        // wire notch at the bottom
        translate([-2, -back - 1, -0.01]) cube([4, spine_t + 2, 6]);
    }
}

module socket() {
    difference() {
        cylinder(d = socket_d, h = socket_h);
        translate([0, 0, 2]) cylinder(d = foot_d + 0.4, h = socket_h);
        // wires go straight down through the floor
        translate([0, 0, -0.01]) cylinder(d = 8, h = 3);
    }
}

if (part == "spine") spine();
else socket();
