--- client/SDL/SDL3/sdl_context.hpp.orig
+++ client/SDL/SDL3/sdl_context.hpp
@@ -45,6 +45,7 @@
 #include "sdl_wheel.hpp"
 
 #include "dialogs/sdl_connection_dialog_wrapper.hpp"
+#include "dialogs/sdl_notification_dialog.hpp"
 
 class SdlContext
 {
@@ -155,6 +156,11 @@
 	[[nodiscard]] bool allWindowsHidden() const;
 	[[nodiscard]] SdlWindow* getFirstWindow();
 
+	/** Shows message in the notification window, or closes that window when message is
+	 * empty.  Can be called from any thread, the window changes on the main thread.
+	 */
+	[[nodiscard]] bool setNotification(const std::string& message);
+
 	[[nodiscard]] bool addDisplayWindow(SDL_DisplayID id);
 	[[nodiscard]] bool removeDisplayWindow(SDL_DisplayID id);
 	[[nodiscard]] bool detectDisplays();
@@ -168,6 +174,7 @@
 	[[nodiscard]] SdlRail& getRailChannelContext();
 
 	[[nodiscard]] SdlConnectionDialogWrapper& getDialog();
+	[[nodiscard]] SdlNotificationDialog& getNotification();
 
 	[[nodiscard]] wLog* getWLog();
 
@@ -291,6 +298,11 @@
 	SdlRail _rail;
 
 	SdlConnectionDialogWrapper _dialog;
+
+	void updateNotification();
+	std::mutex _notificationLock;
+	std::string _notification; /* under _notificationLock */
+	SdlNotificationDialog _notificationDialog;
 
 	std::map<SDL_DisplayID, rdpMonitor> _displays;
 	std::map<SDL_WindowID, SdlWindow> _windows;
