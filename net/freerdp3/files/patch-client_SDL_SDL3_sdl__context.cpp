--- client/SDL/SDL3/sdl_context.cpp.orig
+++ client/SDL/SDL3/sdl_context.cpp
@@ -176,6 +176,7 @@ int SdlContext::join()
 void SdlContext::cleanup()
 {
 	std::unique_lock lock(_critical);
+	_notification.hide();
 	_windows.clear();
 	_dialog.destroy();
 	_primary.reset();
@@ -1256,6 +1257,11 @@ SdlConnectionDialogWrapper& SdlContext::getDialog()
 	return _dialog;
 }
 
+SdlNotificationDialog& SdlContext::getNotification()
+{
+	return _notification;
+}
+
 wLog* SdlContext::getWLog()
 {
 	return _log;
