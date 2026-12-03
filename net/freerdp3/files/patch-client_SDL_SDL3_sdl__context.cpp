--- client/SDL/SDL3/sdl_context.cpp.orig
+++ client/SDL/SDL3/sdl_context.cpp
@@ -176,6 +176,7 @@
 void SdlContext::cleanup()
 {
 	std::unique_lock lock(_critical);
+	_notificationDialog.hide();
 	_windows.clear();
 	_dialog.destroy();
 	_primary.reset();
@@ -1231,6 +1232,36 @@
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
+	if (message.empty())
+	{
+		_notificationDialog.hide();
+		return;
+	}
+
+	auto window = getFirstWindow();
+	if (!_notificationDialog.show("Security key", message, window ? window->window() : nullptr))
+		WLog_Print(_log, WLOG_WARN, "Failed to show the notification window");
+}
+
 sdlDispContext& SdlContext::getDisplayChannelContext()
 {
 	return _disp;
@@ -1254,6 +1285,11 @@
 SdlConnectionDialogWrapper& SdlContext::getDialog()
 {
 	return _dialog;
+}
+
+SdlNotificationDialog& SdlContext::getNotification()
+{
+	return _notificationDialog;
 }
 
 wLog* SdlContext::getWLog()
