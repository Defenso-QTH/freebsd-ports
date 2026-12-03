--- client/SDL/SDL3/sdl_channels.cpp.orig
+++ client/SDL/SDL3/sdl_channels.cpp
@@ -114,41 +114,27 @@
 
 void sdl_OnUserNotificationEventHandler(void* context, const UserNotificationEventArgs* e)
 {
-	WINPR_UNUSED(context);
+	auto sdl = get_context(context);
+
+	WINPR_ASSERT(sdl);
 	WINPR_ASSERT(e);
 	WINPR_ASSERT(e->e.Sender);
 
 	if (strcmp(e->e.Sender, RDPEWA_CHANNEL_NAME) != 0)
 		return;
 
-	if (e->cancelPreviousNotification)
-		return;
-
-	struct userdata
+	/* No message box: it would block the SDL main thread, which also draws the session and
+	 * handles its input, until someone closes it, and nothing closes it when the operation
+	 * ends.  Show the message in the window title instead, the title is restored when the
+	 * notification is cancelled. */
+	std::string message;
+	if (!e->cancelPreviousNotification && e->message)
 	{
-		std::string sender;
-		std::string message;
-		uint32_t timeoutMS = 0;
-	};
+		message = e->message;
+		WLog_Print(sdl->getWLog(), WLOG_DEBUG, "[%s] %s", e->e.Sender, e->message);
+	}
 
-	auto ud = new struct userdata;
-	if (e->message)
-		ud->message = e->message;
-	if (e->e.Sender)
-		ud->sender = e->e.Sender;
-	ud->timeoutMS = e->timeoutMS;
-
-	SDL_RunOnMainThread(
-	    [](void* userdata)
-	    {
-		    auto ed = static_cast<struct userdata*>(userdata);
-		    assert(ed);
-		    auto parent = SDL_GetMouseFocus();
-		    if (!parent)
-			    parent = SDL_GetKeyboardFocus();
-		    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, ed->sender.c_str(),
-		                             ed->message.c_str(), parent);
-		    delete ed;
-	    },
-	    ud, false);
+	if (!sdl->setNotification(message))
+		WLog_Print(sdl->getWLog(), WLOG_WARN, "[%s] SDL_RunOnMainThread failed with %s",
+		           e->e.Sender, SDL_GetError());
 }
