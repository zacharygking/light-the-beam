#!/bin/sh
# Render every collision in models/fit_check.scad. An empty overlap passes; print the rest.
set -u
cd "$(dirname "$0")/../models"
OPENSCAD="${OPENSCAD:-/Applications/OpenSCAD.app/Contents/MacOS/OpenSCAD}"
tmp=$(mktemp -d); bad=0
checks="plate_ring lid_ring board_ring board_plate board_lid plug_ring plug_lid plug_plate uart_ring uart_lid picture_ring"
n=0
for c in $checks; do   # four at a time
  "$OPENSCAD" -o "$tmp/$c.stl" -D "check=\"$c\"" fit_check.scad >"$tmp/$c.log" 2>&1 &
  n=$((n+1)); [ $((n % 4)) = 0 ] && wait
done
wait
for c in $checks; do
  if grep -q "Current top level object is empty" "$tmp/$c.log"; then echo "  ok   $c"
  else bad=$((bad+1)); echo "  HIT  $c"; [ -f "$tmp/$c.stl" ] && python3 - "$tmp/$c.stl" <<'PY'
import re,sys
v=[tuple(map(float,x)) for x in re.findall(rb'vertex\s+(\S+)\s+(\S+)\s+(\S+)',open(sys.argv[1],'rb').read())]
t=[v[i:i+3] for i in range(0,len(v),3)]
vol=abs(sum((a[0]*(b[1]*c[2]-c[1]*b[2])-a[1]*(b[0]*c[2]-c[0]*b[2])+a[2]*(b[0]*c[1]-c[0]*b[1]))/6 for a,b,c in t))
r=lambda k:(round(min(p[k] for p in v),1),round(max(p[k] for p in v),1))
print(f"       overlap {vol:.0f} mm3  x{r(0)} y{r(1)} z{r(2)}")
PY
  fi
done
rm -rf "$tmp"; exit $bad
