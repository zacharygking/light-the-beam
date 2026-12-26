// Collision check for the plinth. Each `check` renders the overlap of two things that must not
// touch; an empty result is a pass. tools/check_fit.sh runs them all.
//   openscad -o /tmp/x.stl -D 'check="board_ring"' fit_check.scad
//
// The board is the maker's drawing (lcdwiki.com, ES3C28P Size V1.0). Plug sizes are worst-case
// guesses until they are measured on the real parts.
// Board frame, seen from the front: x to the right (USB end), y into the pocket from the glass, z up.
// Don't use the IO plug: it is on the board's top edge, where the plate leaves about 2 mm.

include <plinth.scad>

part  = "none";     // stops plinth.scad drawing a part of its own
check = "plate_ring";

pcb   = [86.0, 50.0];
glass = [69.2, 50.2, 4.3];    // touch glass, display and glue; 50.0 +0.2 tall
back  = 10.6;                 // glass front to the tallest part on the back
pcb_z = 5.9;                  // glass front to the PCB's back, where the connectors sit

plug_l  = 30;     // straight USB-C plug, overmold and cable bend
plug_w  = 12.5;
plug_t  = 7;
uart_l  = 12;     // UART plug and wire bend below the board's bottom edge
uart_w  = 12;
uart_x  = 8.0;    // plug centre from the board's centre, toward the USB end

module board_frame() { face_frame() translate([board_cx, 2.3, win_c]) children(); }
module board() {
    board_frame() translate([-pcb[0] / 2 + 8.22, 0, -glass[1] / 2]) cube([glass[0], glass[2], glass[1]]);
    board_frame() translate([-pcb[0] / 2, glass[2], -pcb[1] / 2]) cube([pcb[0], back - glass[2], pcb[1]]);
}
module plug() { board_frame() translate([pcb[0] / 2, pcb_z + 1.6 - plug_t / 2, -plug_w / 2]) cube([plug_l, plug_t, plug_w]); }
module uart() { board_frame() translate([uart_x - uart_w / 2, pcb_z, -pcb[1] / 2 - uart_l]) cube([uart_w, back - pcb_z, uart_l]); }
// the lit picture, pushed out through the window: the ring must not cover any of it
module picture() { board_frame() translate([-pcb[0] / 2 + 11.12, -6, -21.6]) cube([57.6, 6, 43.2]); }
module plate_seated() { translate([0, 0, plinth_h - top_t]) plate(); }

if (check == "plate_ring") intersection() { ring(); plate_seated(); }
else if (check == "lid_ring") intersection() { ring(); lid(); }
else if (check == "board_ring") intersection() { ring(); board(); }
else if (check == "board_plate") intersection() { plate_seated(); board(); }
else if (check == "board_lid") intersection() { lid(); board(); }
else if (check == "plug_ring") intersection() { ring(); plug(); }
else if (check == "plug_lid") intersection() { lid(); plug(); }
else if (check == "plug_plate") intersection() { plate_seated(); plug(); }
else if (check == "uart_ring") intersection() { ring(); uart(); }
else if (check == "uart_lid") intersection() { lid(); uart(); }
else if (check == "picture_ring") intersection() { ring(); picture(); }
