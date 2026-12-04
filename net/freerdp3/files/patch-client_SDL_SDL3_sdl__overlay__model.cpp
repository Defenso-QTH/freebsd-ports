--- client/SDL/SDL3/sdl_overlay_model.cpp.orig
+++ client/SDL/SDL3/sdl_overlay_model.cpp
@@ -20,6 +20,7 @@
 #include <algorithm>
 #include <array>
 #include <cinttypes>
+#include <cmath>
 #include <cstdio>
 #include <cstring>
 #include <sstream>
@@ -234,6 +235,28 @@
 		if (hasLeft && (margin + leftWidth + margin + rightWidth + margin > width))
 			l.right.y = margin + leftHeight + margin;
 		return l;
+	}
+
+	static bool overlaps(const Box& a, const Box& b)
+	{
+		return (a.w > 0) && (a.h > 0) && (b.w > 0) && (b.h > 0) && (a.x < b.x + b.w) &&
+		       (b.x < a.x + a.w) && (a.y < b.y + b.h) && (b.y < a.y + a.h);
+	}
+
+	Box notification(float w, float h, float width, float height, const Layout& panels,
+	                 float margin)
+	{
+		/* on whole pixels: glyphs drawn between pixels are filtered and blur */
+		Box box = { std::round((width - w) / 2.0F), std::round((height - h) / 2.0F), w, h };
+		if (!overlaps(box, panels.left) && !overlaps(box, panels.right))
+			return box;
+
+		const float below = std::max(panels.left.h > 0 ? panels.left.y + panels.left.h : 0.0F,
+		                             panels.right.h > 0 ? panels.right.y + panels.right.h : 0.0F);
+		const float y = std::round(below + margin);
+		if (y + h <= height)
+			box.y = y;
+		return box;
 	}
 
 	std::string buildSummary(const char* config)
