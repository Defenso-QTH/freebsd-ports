--- client/SDL/SDL3/sdl_channels.cpp.orig
+++ client/SDL/SDL3/sdl_channels.cpp
@@ -114,41 +114,52 @@ void sdl_OnChannelDisconnectedEventHandler(void* context, const ChannelDisconnec
 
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
+	/* No message box: it would block the SDL main thread, which also draws the session and
+	 * handles its input, until someone closes it, and nothing closes it when the operation
+	 * ends.  Show a window the main loop keeps drawing instead, and close it when the
+	 * notification is cancelled. */
 	struct userdata
 	{
-		std::string sender;
+		SdlContext* sdl = nullptr;
 		std::string message;
-		uint32_t timeoutMS = 0;
 	};
 
 	auto ud = new struct userdata;
-	if (e->message)
+	ud->sdl = sdl;
+	if (!e->cancelPreviousNotification && e->message)
+	{
 		ud->message = e->message;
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
+		(void)fprintf(stderr, "[%s] %s\n", e->e.Sender, e->message);
+		(void)fflush(stderr);
+	}
+
+	if (!SDL_RunOnMainThread(
+	        [](void* userdata)
+	        {
+		        auto ed = static_cast<struct userdata*>(userdata);
+		        assert(ed);
+		        auto& notification = ed->sdl->getNotification();
+		        if (ed->message.empty())
+			        notification.hide();
+		        else
+		        {
+			        auto window = ed->sdl->getFirstWindow();
+			        if (!notification.show("Security key", ed->message,
+			                               window ? window->window() : nullptr))
+				        WLog_Print(ed->sdl->getWLog(), WLOG_WARN,
+				                   "Failed to show the notification window");
+		        }
+		        delete ed;
+	        },
+	        ud, false))
+		delete ud;
 }
