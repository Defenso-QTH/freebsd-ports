--- client/SDL/SDL3/dialogs/sdl_input_widget_pair_list.cpp.orig
+++ client/SDL/SDL3/dialogs/sdl_input_widget_pair_list.cpp
@@ -20,6 +20,7 @@
 #include <cassert>
 #include <algorithm>
 #include <optional>
+#include <unordered_set>
 
 #include <winpr/cast.h>
 
@@ -156,6 +157,7 @@
 		return -3;
 
 	std::optional<SDL_Event> forward;
+	std::unordered_set<SDL_Scancode> pressed;
 	try
 	{
 		bool running = true;
@@ -171,8 +173,15 @@
 			{
 				switch (event.type)
 				{
+					case SDL_EVENT_KEY_DOWN:
+						if (!event.key.repeat)
+							pressed.insert(event.key.scancode);
+						break;
 					case SDL_EVENT_KEY_UP:
 					{
+						if (pressed.erase(event.key.scancode) == 0)
+							break;
+
 						switch (event.key.key)
 						{
 							case SDLK_BACKSPACE:
