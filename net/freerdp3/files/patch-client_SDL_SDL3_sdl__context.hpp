--- client/SDL/SDL3/sdl_context.hpp.orig
+++ client/SDL/SDL3/sdl_context.hpp
@@ -155,6 +155,11 @@
 	[[nodiscard]] bool allWindowsHidden() const;
 	[[nodiscard]] SdlWindow* getFirstWindow();
 
+	/** Shows message in the title of the first session window, or restores that title when
+	 * message is empty.  Can be called from any thread, the title changes on the main thread.
+	 */
+	[[nodiscard]] bool setNotification(const std::string& message);
+
 	[[nodiscard]] bool addDisplayWindow(SDL_DisplayID id);
 	[[nodiscard]] bool removeDisplayWindow(SDL_DisplayID id);
 	[[nodiscard]] bool detectDisplays();
@@ -291,6 +296,13 @@
 	SdlRail _rail;
 
 	SdlConnectionDialogWrapper _dialog;
+
+	void updateNotification();
+	std::mutex _notificationLock;
+	std::string _notification; /* under _notificationLock */
+	/* main thread only: the window showing the notification, and its title before that */
+	SDL_WindowID _notificationWindow = 0;
+	std::string _notificationSavedTitle;
 
 	std::map<SDL_DisplayID, rdpMonitor> _displays;
 	std::map<SDL_WindowID, SdlWindow> _windows;
