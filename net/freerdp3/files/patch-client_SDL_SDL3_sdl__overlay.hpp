--- client/SDL/SDL3/sdl_overlay.hpp.orig
+++ client/SDL/SDL3/sdl_overlay.hpp
@@ -41,7 +41,10 @@ class SdlContext;
  *
  * The client's runtime statistics are read once a second on the session thread, by a FreeRDP
  * timer that runs only while the overlay shows, and drawn on SDL's thread over the picture,
- * never into it: the session's size and picture do not change. Off, nothing runs. */
+ * never into it: the session's size and picture do not change. Off, nothing runs.
+ *
+ * It also draws a notification, such as a request to touch the security key, in the middle of
+ * the window until the notification ends, whether the stats show or not. */
 class SdlOverlay
 {
   public:
@@ -54,6 +57,14 @@ class SdlOverlay
 
 	[[nodiscard]] bool visible() const;
 
+	/** SDL's thread: a message shown in the middle of the window, shown or not, until it is
+	 * set empty. */
+	void setNotification(const std::string& message);
+	[[nodiscard]] const std::string& notification() const;
+
+	/** Whether there is anything to draw: the stats or a notification. */
+	[[nodiscard]] bool drawn() const;
+
 	/** SDL's thread: show or hide. Shown before the session connects, it starts with it. */
 	[[nodiscard]] bool show(bool on);
 
@@ -94,6 +105,7 @@ class SdlOverlay
 	std::vector<sdl::overlay::Row> _client;
 	std::vector<sdl::overlay::Row> _left;
 	std::vector<sdl::overlay::Row> _right;
+	std::string _notification;
 	uint64_t _generation = 0;
 };
 
@@ -123,13 +135,16 @@ class SdlOverlayPainter
 	[[nodiscard]] bool rebuild(const SdlOverlay& overlay, float scale);
 	[[nodiscard]] std::vector<Cell> cells(const std::vector<sdl::overlay::Row>& rows);
 	void drawPanel(const std::vector<Cell>& list, const sdl::overlay::Box& where);
+	void drawNotification(const sdl::overlay::Layout& panels, int width, int height);
 	[[nodiscard]] SDL_FPoint panelSize(const std::vector<Cell>& list, float& labelWidth) const;
 
 	SDL_Renderer* _renderer;
 	TTF_TextEngine* _engine = nullptr;
 	TTF_Font* _font = nullptr;
+	TTF_Font* _notificationFont = nullptr;
 	float _scale = 0.0F;
 	uint64_t _generation = UINT64_MAX;
 	std::vector<Cell> _left;
 	std::vector<Cell> _right;
+	TTF_Text* _notification = nullptr;
 };
