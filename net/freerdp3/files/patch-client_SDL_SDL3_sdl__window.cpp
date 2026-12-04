--- client/SDL/SDL3/sdl_window.cpp.orig
+++ client/SDL/SDL3/sdl_window.cpp
@@ -682,7 +682,7 @@
 		return;
 	drawVideoOverlays();
 	/* over the picture, never into it */
-	if (overlay && overlay->visible())
+	if (overlay && overlay->drawn())
 		drawOverlay(*overlay);
 	if (!SDL_RenderPresent(_renderer))
 		return;
