--- client/SDL/SDL3/sdl_overlay.cpp.orig
+++ client/SDL/SDL3/sdl_overlay.cpp
@@ -116,9 +116,29 @@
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
@@ -273,6 +293,8 @@
 	clear();
 	if (_font)
 		TTF_CloseFont(_font);
+	if (_notificationFont)
+		TTF_CloseFont(_notificationFont);
 	if (_engine)
 		TTF_DestroyRendererTextEngine(_engine);
 }
@@ -290,6 +312,9 @@
 		}
 		list->clear();
 	}
+	if (_notification)
+		TTF_DestroyText(_notification);
+	_notification = nullptr;
 }
 
 std::vector<SdlOverlayPainter::Cell>
@@ -322,25 +347,41 @@
 		return false;
 
 	constexpr float points = 13.0F;
-	if (!_font)
+	constexpr float notificationPoints = 22.0F;
+	for (auto font :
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
@@ -394,6 +435,29 @@
 	}
 }
 
+void SdlOverlayPainter::drawNotification(int width, int height)
+{
+	if (!_notification)
+		return;
+
+	int w = 0;
+	int h = 0;
+	if (!TTF_GetTextSize(_notification, &w, &h))
+		return;
+
+	/* In the middle of the window, where it is seen. On whole pixels: the glyphs come from a
+	 * texture, drawn between pixels they are filtered and blur. */
+	const float pad = std::round(16.0F * _scale);
+	const float boxWidth = static_cast<float>(w) + 2.0F * pad;
+	const float boxHeight = static_cast<float>(h) + 2.0F * pad;
+	const SDL_FRect box = { std::round((static_cast<float>(width) - boxWidth) / 2.0F),
+		                    std::round((static_cast<float>(height) - boxHeight) / 2.0F), boxWidth,
+		                    boxHeight };
+	std::ignore = SDL_SetRenderDrawColor(_renderer, 0x10, 0x14, 0x18, 0xFF);
+	std::ignore = SDL_RenderFillRect(_renderer, &box);
+	std::ignore = TTF_DrawRendererText(_notification, box.x + pad, box.y + pad);
+}
+
 void SdlOverlayPainter::draw(const SdlOverlay& overlay, int width, int height, float scale)
 {
 	if ((scale <= 0.0F) || (width <= 0) || (height <= 0))
@@ -420,6 +484,7 @@
 	                                        static_cast<float>(width), 12.0F * _scale);
 	drawPanel(_left, where.left);
 	drawPanel(_right, where.right);
+	drawNotification(width, height);
 
 	std::ignore = SDL_SetRenderDrawBlendMode(_renderer, mode);
 	std::ignore = SDL_SetRenderDrawColor(_renderer, r, g, b, a);
