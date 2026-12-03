--- client/SDL/SDL3/sdl_context.hpp.orig
+++ client/SDL/SDL3/sdl_context.hpp
@@ -45,6 +45,7 @@
 #include "sdl_wheel.hpp"
 
 #include "dialogs/sdl_connection_dialog_wrapper.hpp"
+#include "dialogs/sdl_notification_dialog.hpp"
 
 class SdlContext
 {
@@ -168,6 +169,7 @@ class SdlContext
 	[[nodiscard]] SdlRail& getRailChannelContext();
 
 	[[nodiscard]] SdlConnectionDialogWrapper& getDialog();
+	[[nodiscard]] SdlNotificationDialog& getNotification();
 
 	[[nodiscard]] wLog* getWLog();
 
@@ -291,6 +293,7 @@ class SdlContext
 	SdlRail _rail;
 
 	SdlConnectionDialogWrapper _dialog;
+	SdlNotificationDialog _notification;
 
 	std::map<SDL_DisplayID, rdpMonitor> _displays;
 	std::map<SDL_WindowID, SdlWindow> _windows;
