#pragma once

namespace pmw2_overlay
{
    // Call once per host frame inside BeginDrawing()..EndDrawing() after the game texture is presented.
    // Returns true if the overlay is currently open.
    bool updateAndDraw(double guestHz, bool &stretchWidescreenRef, bool &bilinearFilterRef, bool &showFpsRef);

    // Thread-safe query for PSPadBackend to suppress game inputs while navigating the overlay.
    bool isOpen();
}
