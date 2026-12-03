--- client/SDL/SDL3/sdl_context.cpp.orig
+++ client/SDL/SDL3/sdl_context.cpp
@@ -1231,6 +1231,49 @@
 	return &_windows.begin()->second;
 }
 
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
+	/* Restore the title the window had before the notification, if the window still exists. */
+	if (_notificationWindow != 0)
+	{
+		auto window = SDL_GetWindowFromID(_notificationWindow);
+		if (window)
+			std::ignore = SDL_SetWindowTitle(window, _notificationSavedTitle.c_str());
+		_notificationWindow = 0;
+		_notificationSavedTitle.clear();
+	}
+
+	if (message.empty())
+		return;
+
+	auto window = getFirstWindow();
+	if (!window)
+		return;
+
+	auto sdlWindow = window->window();
+	_notificationWindow = SDL_GetWindowID(sdlWindow);
+	_notificationSavedTitle = SDL_GetWindowTitle(sdlWindow);
+	const auto title = _notificationSavedTitle + " - " + message;
+	std::ignore = SDL_SetWindowTitle(sdlWindow, title.c_str());
+}
+
 sdlDispContext& SdlContext::getDisplayChannelContext()
 {
 	return _disp;
