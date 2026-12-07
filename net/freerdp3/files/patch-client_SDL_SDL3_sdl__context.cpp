--- client/SDL/SDL3/sdl_context.cpp.orig
+++ client/SDL/SDL3/sdl_context.cpp
@@ -1091,10 +1091,10 @@ bool SdlContext::showOverlay(bool on)
 	if (on || !isConnected())
 		return true;
 
-	/* hidden: present the picture once without it */
+	/* hidden: present the picture once without it, with a notification if there is one */
 	auto window = overlayWindow();
 	if (window)
-		window->updateSurface();
+		window->updateSurface(&_overlay);
 	return true;
 }
 
@@ -1243,6 +1243,13 @@ void SdlContext::updateNotification()
 		message = _notification;
 	}
 
+	/* Also over the session picture, where the user looks; RemoteApp windows are the
+	 * server's, so there only the title shows it. */
+	_overlay.setNotification(message);
+	auto overlay = overlayWindow();
+	if (overlay && isConnected())
+		overlay->updateSurface(&_overlay);
+
 	if (message.empty())
 	{
 		/* Restore the title the window had before the first notification. */
