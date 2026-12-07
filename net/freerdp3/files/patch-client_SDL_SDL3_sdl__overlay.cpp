--- client/SDL/SDL3/sdl_overlay.cpp.orig
+++ client/SDL/SDL3/sdl_overlay.cpp
@@ -116,9 +116,29 @@ bool SdlOverlay::visible() const
 	return _visible;
 }
 
+void SdlOverlay::setNotification(const std::string& message)
+{
+	if (message == _notification)
+		return;
+	_notification = message;
+	_generation++;
+}
+
+const std::string& SdlOverlay::notification() const
+{
+	return _notification;
+}
+
+bool SdlOverlay::drawn() const
+{
+	return _visible || !_notification.empty();
+}
+
 bool SdlOverlay::show(bool on)
 {
 	_visible = on;
+	/* the painter drops or takes the rows */
+	_generation++;
 	if (!on || !_sdl->isConnected())
 		return true;
 	return arm();
@@ -273,6 +293,8 @@ SdlOverlayPainter::~SdlOverlayPainter()
 	clear();
 	if (_font)
 		TTF_CloseFont(_font);
+	if (_notificationFont)
+		TTF_CloseFont(_notificationFont);
 	if (_engine)
 		TTF_DestroyRendererTextEngine(_engine);
 }
@@ -290,6 +312,9 @@ void SdlOverlayPainter::clear()
 		}
 		list->clear();
 	}
+	if (_notification)
+		TTF_DestroyText(_notification);
+	_notification = nullptr;
 }
 
 std::vector<SdlOverlayPainter::Cell>
@@ -322,25 +347,41 @@ bool SdlOverlayPainter::rebuild(const SdlOverlay& overlay, float scale)
 		return false;
 
 	constexpr float points = 13.0F;
-	if (!_font)
+	constexpr float notificationPoints = 22.0F;
+	for (const auto& font :
+	     { std::make_pair(&_font, points), std::make_pair(&_notificationFont, notificationPoints) })
 	{
-		auto ops = SDL3ResourceManager::get(SDLResourceManager::typeFonts(),
-		                                    "OpenSans-VariableFont_wdth,wght.ttf");
-		if (!ops)
-			return false;
-		_font = TTF_OpenFontIO(ops, true, points * scale);
-		if (!_font)
+		auto& ttf = *font.first;
+		if (!ttf)
 		{
-			WLog_WARN(TAG, "TTF_OpenFontIO: %s", SDL_GetError());
-			return false;
+			auto ops = SDL3ResourceManager::get(SDLResourceManager::typeFonts(),
+			                                    "OpenSans-VariableFont_wdth,wght.ttf");
+			if (!ops)
+				return false;
+			ttf = TTF_OpenFontIO(ops, true, font.second * scale);
+			if (!ttf)
+			{
+				WLog_WARN(TAG, "TTF_OpenFontIO: %s", SDL_GetError());
+				return false;
+			}
 		}
+		else if (!sameScale(scale, _scale))
+			std::ignore = TTF_SetFontSize(ttf, font.second * scale);
 	}
-	else if (!sameScale(scale, _scale))
-		std::ignore = TTF_SetFontSize(_font, points * scale);
 
 	clear();
-	_left = cells(overlay.left());
-	_right = cells(overlay.right());
+	if (overlay.visible())
+	{
+		_left = cells(overlay.left());
+		_right = cells(overlay.right());
+	}
+	const auto& message = overlay.notification();
+	if (!message.empty())
+	{
+		_notification = TTF_CreateText(_engine, _notificationFont, message.c_str(), message.size());
+		if (_notification)
+			std::ignore = TTF_SetTextColor(_notification, 0xFF, 0xFF, 0xFF, 0xFF);
+	}
 	_scale = scale;
 	_generation = overlay.generation();
 	return true;
@@ -394,6 +435,26 @@ void SdlOverlayPainter::drawPanel(const std::vector<Cell>& list, const sdl::over
 	}
 }
 
+void SdlOverlayPainter::drawNotification(const sdl::overlay::Layout& panels, int width, int height)
+{
+	if (!_notification)
+		return;
+
+	int w = 0;
+	int h = 0;
+	if (!TTF_GetTextSize(_notification, &w, &h))
+		return;
+
+	const float pad = std::round(16.0F * _scale);
+	const auto where = sdl::overlay::notification(
+	    static_cast<float>(w) + (2.0F * pad), static_cast<float>(h) + (2.0F * pad),
+	    static_cast<float>(width), static_cast<float>(height), panels, 12.0F * _scale);
+	const SDL_FRect box = { where.x, where.y, where.w, where.h };
+	std::ignore = SDL_SetRenderDrawColor(_renderer, 0x10, 0x14, 0x18, 0xFF);
+	std::ignore = SDL_RenderFillRect(_renderer, &box);
+	std::ignore = TTF_DrawRendererText(_notification, box.x + pad, box.y + pad);
+}
+
 void SdlOverlayPainter::draw(const SdlOverlay& overlay, int width, int height, float scale)
 {
 	if ((scale <= 0.0F) || (width <= 0) || (height <= 0))
@@ -420,6 +481,7 @@ void SdlOverlayPainter::draw(const SdlOverlay& overlay, int width, int height, f
 	                                        static_cast<float>(width), 12.0F * _scale);
 	drawPanel(_left, where.left);
 	drawPanel(_right, where.right);
+	drawNotification(where, width, height);
 
 	std::ignore = SDL_SetRenderDrawBlendMode(_renderer, mode);
 	std::ignore = SDL_SetRenderDrawColor(_renderer, r, g, b, a);
