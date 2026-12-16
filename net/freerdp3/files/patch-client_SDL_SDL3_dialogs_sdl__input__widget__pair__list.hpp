--- client/SDL/SDL3/dialogs/sdl_input_widget_pair_list.hpp.orig
+++ client/SDL/SDL3/dialogs/sdl_input_widget_pair_list.hpp
@@ -55,7 +55,7 @@
 		INPUT_BUTTON_CANCEL = -2
 	};
 
-	[[nodiscard]] ssize_t next(ssize_t current);
+	[[nodiscard]] ssize_t next(ssize_t current, bool backward = false);
 	[[nodiscard]] bool valid(ssize_t current) const;
 	[[nodiscard]] std::shared_ptr<SdlInputWidgetPair> get(ssize_t index);
 
