--- client/SDL/SDL3/sdl_overlay.hpp.orig
+++ client/SDL/SDL3/sdl_overlay.hpp
@@ -54,6 +54,14 @@
 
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
 
@@ -94,6 +102,7 @@
 	std::vector<sdl::overlay::Row> _client;
 	std::vector<sdl::overlay::Row> _left;
 	std::vector<sdl::overlay::Row> _right;
+	std::string _notification;
 	uint64_t _generation = 0;
 };
 
@@ -123,13 +132,16 @@
 	[[nodiscard]] bool rebuild(const SdlOverlay& overlay, float scale);
 	[[nodiscard]] std::vector<Cell> cells(const std::vector<sdl::overlay::Row>& rows);
 	void drawPanel(const std::vector<Cell>& list, const sdl::overlay::Box& where);
+	void drawNotification(int width, int height);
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
