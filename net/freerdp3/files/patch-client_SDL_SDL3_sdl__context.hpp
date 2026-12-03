--- client/SDL/SDL3/sdl_context.hpp.orig
+++ client/SDL/SDL3/sdl_context.hpp
@@ -154,6 +154,7 @@ class SdlContext
 	[[nodiscard]] SdlWindow* getWindowForId(SDL_WindowID id);
 	[[nodiscard]] bool allWindowsHidden() const;
 	[[nodiscard]] SdlWindow* getFirstWindow();
+	[[nodiscard]] std::string windowTitle() const;
 
 	[[nodiscard]] bool addDisplayWindow(SDL_DisplayID id);
 	[[nodiscard]] bool removeDisplayWindow(SDL_DisplayID id);
@@ -231,7 +232,6 @@ class SdlContext
 	void deleteDisplay(SDL_DisplayID id);
 
 	[[nodiscard]] bool createPrimary();
-	[[nodiscard]] std::string windowTitle() const;
 	[[nodiscard]] bool waitForWindowsCreated();
 
 	void sdl_client_cleanup(int exit_code, const std::string& error_msg);
