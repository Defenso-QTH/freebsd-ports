--- client/SDL/SDL3/sdl_context.cpp.orig
+++ client/SDL/SDL3/sdl_context.cpp
@@ -1098,10 +1098,10 @@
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
 
@@ -1229,6 +1229,71 @@
 	if (_windows.empty())
 		return nullptr;
 	return &_windows.begin()->second;
+}
+
+bool SdlContext::setNotification(const std::string& message)
+{
+	{
+		std::scoped_lock lock(_notificationLock);
+		_notification = message;
+	}
+
+	return SDL_RunOnMainThread(
+	    [](void* user) { static_cast<SdlContext*>(user)->updateNotification(); }, this, false);
+}
+
+void SdlContext::updateNotification()
+{
+	std::string message;
+	{
+		std::scoped_lock lock(_notificationLock);
+		message = _notification;
+	}
+
+	/* Also over the session picture, where the user looks; RemoteApp windows are the
+	 * server's, so there only the title shows it. */
+	_overlay.setNotification(message);
+	auto overlay = overlayWindow();
+	if (overlay && isConnected())
+		overlay->updateSurface(&_overlay);
+
+	if (message.empty())
+	{
+		/* Restore the title the window had before the first notification. */
+		if (_notificationWindow != 0)
+		{
+			auto window = SDL_GetWindowFromID(_notificationWindow);
+			if (window)
+				std::ignore = SDL_SetWindowTitle(window, _notificationSavedTitle.c_str());
+		}
+		_notificationWindow = 0;
+		_notificationSavedTitle.clear();
+		return;
+	}
+
+	/* Save the title only for the first notification: a following one replaces the
+	 * message, the saved title stays the one to restore. */
+	if (_notificationWindow == 0)
+	{
+		auto window = getFirstWindow();
+		if (!window)
+			return;
+
+		auto sdlWindow = window->window();
+		_notificationWindow = SDL_GetWindowID(sdlWindow);
+		_notificationSavedTitle = SDL_GetWindowTitle(sdlWindow);
+	}
+
+	auto window = SDL_GetWindowFromID(_notificationWindow);
+	if (!window)
+	{
+		_notificationWindow = 0;
+		_notificationSavedTitle.clear();
+		return;
+	}
+
+	const auto title = _notificationSavedTitle + " - " + message;
+	std::ignore = SDL_SetWindowTitle(window, title.c_str());
 }
 
 sdlDispContext& SdlContext::getDisplayChannelContext()
