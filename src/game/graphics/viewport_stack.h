#ifndef VIEWPORT_STACK_H
#define VIEWPORT_STACK_H

// The stack of the viewports that are drawn into.

#include "graphics/viewport.h"

// What is drawn from now on goes into this viewport. Returns whether it has anything in this half of the screen.
inline int RS_pushViewport(Viewport *viewport, unsigned char strip, ViewCamera *camera)
{
    int is_applied = false; // the viewport before is the same, so the graphics chip has its settings already
    ViewportUse *use;
    if (viewport_stack_count != 0) {
        use = &viewport_stack[viewport_stack_count - 1];
        is_applied = use->viewport == viewport && use->strip == strip && use->camera == camera;
    }

    use = &viewport_stack[viewport_stack_count++];
    use->viewport = viewport;
    use->camera = camera;
    use->strip = strip;
    return RS_viewportApply(viewport, strip, camera, is_applied);
}

// Draws into the viewport before again.
inline void RS_popViewport()
{
    ViewportUse *last = &viewport_stack[--viewport_stack_count];
    if (viewport_stack_count != 0) {
        ViewportUse *use = &viewport_stack[viewport_stack_count - 1];
        if (use->viewport != last->viewport || use->strip != last->strip || use->camera != last->camera)
            RS_viewportApply(use->viewport, use->strip, use->camera, false);
    }
}

#endif
