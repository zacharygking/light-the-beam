# Export STLs from the OpenSCAD sources.
#   brew install --cask openscad   (or download from openscad.org)
#   make
OPENSCAD ?= $(shell command -v openscad 2>/dev/null || echo /Applications/OpenSCAD.app/Contents/MacOS/OpenSCAD)
OUT = exports

TARGETS = $(OUT)/plinth.stl $(OUT)/plinth_top.stl $(OUT)/plinth_lid.stl $(OUT)/plinth_test.stl \
          $(OUT)/beam_tube.stl $(OUT)/beam_spine.stl $(OUT)/beam_socket.stl \
          $(OUT)/beam_test_ring_12.stl $(OUT)/beam_test_ring_16.stl \
          $(OUT)/beam_test_spine_12.stl $(OUT)/beam_test_spine_16.stl

all: $(TARGETS)

$(OUT):
	mkdir -p $(OUT)

$(OUT)/plinth.stl: plinth.scad arena_outline.scad | $(OUT)
	$(OPENSCAD) -o $@ -D 'part="ring"' $<
$(OUT)/plinth_top.stl: plinth.scad arena_outline.scad | $(OUT)
	$(OPENSCAD) -o $@ -D 'part="plate"' $<
$(OUT)/plinth_lid.stl: plinth.scad arena_outline.scad | $(OUT)
	$(OPENSCAD) -o $@ -D 'part="lid"' $<
$(OUT)/plinth_test.stl: plinth.scad arena_outline.scad | $(OUT)
	$(OPENSCAD) -o $@ -D 'part="test"' $<
$(OUT)/beam_tube.stl: beam_tube.scad | $(OUT)
	$(OPENSCAD) -o $@ $<
$(OUT)/beam_spine.stl: strip_holder.scad | $(OUT)
	$(OPENSCAD) -o $@ -D 'part="spine"' $<
$(OUT)/beam_socket.stl: strip_holder.scad | $(OUT)
	$(OPENSCAD) -o $@ -D 'part="socket"' $<
$(OUT)/beam_test_ring_%.stl: beam_tube.scad | $(OUT)
	$(OPENSCAD) -o $@ -D tube_d=$* -D test_h=60 $<
$(OUT)/beam_test_spine_%.stl: strip_holder.scad | $(OUT)
	$(OPENSCAD) -o $@ -D 'part="spine"' -D tube_d=$* -D spine_h=60 $<

clean:
	rm -f $(TARGETS)

.PHONY: all clean
