#ifndef PICROSS_BITMAP_H
#define PICROSS_BITMAP_H

// ROM back buffer behind the picross::butano drawing functions. Drawing goes
// to an EWRAM copy of the screen; present() copies the changed spans of each
// line to the visible mode 3 bitmap once per frame, so redraws never show
// half-drawn screens.
namespace picross::bitmap {

void init(void);
// Call right after VBlank (after bn::core::update()).
void present(void);

} // namespace picross::bitmap

#endif
