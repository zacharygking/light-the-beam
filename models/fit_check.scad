// Collision check for the plinth. Each `check` renders the overlap of two things that must not
// touch; an empty result is a pass. tools/check_fit.sh runs them all.
//   openscad -o /tmp/x.stl -D 'check="board_ring"' fit_check.scad
//
// The board and plug sizes are worst-case guesses until they are measured on the real parts.

include <plinth.scad>

part  = "none";     // stops plinth.scad drawing a part of its own
check = "plate_ring";

plug_l  = 30;     // straight micro-USB plug, overmold and cable bend
plug_w  = 11;
plug_t  = 8;
cn1_l   = 12;     // CN1 plug and wire bend below the board's bottom edge
cn1_w   = 12;
stack   = board_stack - 0.2;

module board_frame() { face_frame() translate([board_cx, 2.2, win_c]) children(); }
module board() { board_frame() translate([-board_w / 2, 0.1, -board_h / 2]) cube([board_w, stack, board_h]); }
module plug() { board_frame() translate([board_w / 2, stack / 2 - plug_t / 2, -plug_w / 2]) cube([plug_l, plug_t, plug_w]); }
module cn1() { board_frame() translate([-cn1_w / 2, stack / 2 - 3, -board_h / 2 - cn1_l]) cube([cn1_w, 6, cn1_l]); }
module plate_seated() { translate([0, 0, plinth_h - top_t]) plate(); }

if (check == "plate_ring") intersection() { ring(); plate_seated(); }
else if (check == "lid_ring") intersection() { ring(); lid(); }
else if (check == "board_ring") intersection() { ring(); board(); }
else if (check == "board_plate") intersection() { plate_seated(); board(); }
else if (check == "board_lid") intersection() { lid(); board(); }
else if (check == "plug_ring") intersection() { ring(); plug(); }
else if (check == "plug_lid") intersection() { lid(); plug(); }
else if (check == "plug_plate") intersection() { plate_seated(); plug(); }
else if (check == "cn1_ring") intersection() { ring(); cn1(); }
else if (check == "cn1_lid") intersection() { lid(); cn1(); }
