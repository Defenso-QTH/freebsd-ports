--- client/SDL/SDL3/sdl_freerdp.cpp.orig
+++ client/SDL/SDL3/sdl_freerdp.cpp
@@ -187,6 +187,8 @@ static void sdl_term_handler([[maybe_unused]] int signum, [[maybe_unused]] const
 				 * after the session is gone: it may still show an error message. */
 				if (sdl->getDialog().handleEvent(windowEvent))
 					continue;
+				if (sdl->getNotification().handleEvent(windowEvent))
+					continue;
 
 				/* Still handle a quit, it cancels the session */
 				if (sdl->shallAbort(true) && (windowEvent.type != SDL_EVENT_QUIT))
