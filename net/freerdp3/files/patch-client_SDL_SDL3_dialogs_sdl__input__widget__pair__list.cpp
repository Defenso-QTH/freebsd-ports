--- client/SDL/SDL3/dialogs/sdl_input_widget_pair_list.cpp.orig
+++ client/SDL/SDL3/dialogs/sdl_input_widget_pair_list.cpp
@@ -20,6 +20,7 @@
 #include <cassert>
 #include <algorithm>
 #include <optional>
+#include <unordered_set>
 
 #include <winpr/cast.h>
 
@@ -66,7 +67,7 @@
 	}
 }
 
-ssize_t SdlInputWidgetPairList::next(ssize_t current)
+ssize_t SdlInputWidgetPairList::next(ssize_t current, bool backward)
 {
 	size_t iteration = 0;
 	auto val = static_cast<size_t>(current);
@@ -76,13 +77,10 @@
 		if (iteration >= m_list.size())
 			return -1;
 
-		if (iteration == 0)
-		{
-			if (current < 0)
-				val = 0;
-			else
-				val++;
-		}
+		if ((iteration == 0) && (current < 0))
+			val = backward ? m_list.size() - 1 : 0;
+		else if (backward)
+			val += m_list.size() - 1;
 		else
 			val++;
 		iteration++;
@@ -156,6 +154,7 @@
 		return -3;
 
 	std::optional<SDL_Event> forward;
+	std::unordered_set<SDL_Scancode> pressed;
 	try
 	{
 		bool running = true;
@@ -171,8 +170,15 @@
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
@@ -194,7 +200,9 @@
 							}
 							break;
 							case SDLK_TAB:
-								m_currentActiveTextInput = next(m_currentActiveTextInput);
+								m_currentActiveTextInput =
+								    next(m_currentActiveTextInput,
+								         (event.key.mod & SDL_KMOD_SHIFT) != 0);
 								break;
 							case SDLK_RETURN:
 							case SDLK_RETURN2:
