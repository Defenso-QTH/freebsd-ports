--- client/SDL/SDL3/sdl_overlay_model.hpp.orig
+++ client/SDL/SDL3/sdl_overlay_model.hpp
@@ -93,6 +93,12 @@ namespace sdl::overlay
 	[[nodiscard]] Layout layout(float leftWidth, float leftHeight, float rightWidth,
 	                            float rightHeight, float width, float margin);
 
+	/** Where a notification of w x h pixels goes in a window of width x height pixels: in the
+	 * middle, on whole pixels, or under the parts in panels when it would cover one of them and
+	 * there is room below. */
+	[[nodiscard]] Box notification(float w, float h, float width, float height,
+	                               const Layout& panels, float margin);
+
 	/** The build lines of freerdp_get_build_config(): its type, compiler and architecture. */
 	[[nodiscard]] std::string buildSummary(const char* config);
 } // namespace sdl::overlay
