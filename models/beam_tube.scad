// Beam diffuser tube. Print in WHITE PLA in vase (spiralize) mode, 0.4 nozzle, ZERO bottom
// layers (the foot must stay open for the spine and wires) and a 5 mm brim for adhesion.
// The slicer turns this solid into a single-wall tube; the wall diffuses the LED strip inside.
//
//   openscad -o exports/beam_tube.stl beam_tube.scad
//
// The strip spine (strip_holder.scad) slides in from the bottom; the foot flange seats in the
// socket glued to the arena floor. The tip is a 30-degree cone ending in a 3 mm opening: vase
// mode cannot close a dome, and a cone this shallow prints cleanly.

tube_d   = 16;     // outer diameter; the lid hole should be tube_d + 0.4
tube_h   = 240;    // straight section; the cone tip adds 8 -> 248 total, under Bambu Studio's 250 mm limit
test_h   = 0;      // > 0: a plain ring this tall, to judge diffusion over a few LEDs
foot_d   = tube_d + 4;
foot_h   = 3;

$fn = 96;

if (test_h > 0) cylinder(d = tube_d, h = test_h);
else union() {
    cylinder(d = foot_d, h = foot_h);
    translate([0, 0, foot_h - 0.01]) cylinder(d1 = foot_d, d2 = tube_d, h = 2);
    translate([0, 0, foot_h + 2 - 0.02]) cylinder(d = tube_d, h = tube_h - foot_h - 2);
    // cone tip, 3 mm opening at the top; steeper than 30 degrees would need the tip longer than 8 mm
    translate([0, 0, tube_h - 0.01]) cylinder(d1 = tube_d, d2 = 3, h = 8);
}
