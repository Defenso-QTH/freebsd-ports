--- client/SDL/SDL3/sdl_window.cpp.orig
+++ client/SDL/SDL3/sdl_window.cpp
@@ -693,7 +693,7 @@ void SdlWindow::updateSurface(const SdlOverlay* overlay)
 		return;
 	drawVideoOverlays();
 	/* over the picture, never into it */
-	if (overlay && overlay->visible())
+	if (overlay && overlay->drawn())
 		drawOverlay(*overlay);
 	if (!SDL_RenderPresent(_renderer))
 		return;
