#ifndef PAINTER_H_
#define PAINTER_H_

#include "utils/Surface.h"
#include "Fonts/TomThumb.h"
#include <string>
#include <vector>

class Painter {
public:
	static Painter& getInstance();

	void drawRect(Surface& surface, int x, int y, int width, int height,
	              const Color& color, bool filled = true);
	void drawPixel(Surface& surface, int x, int y, const Color& color);
	void drawLine(Surface& surface, int x0, int y0, int x1, int y1, const Color& color);
	void drawCircle(Surface& surface, int cx, int cy, int cr,
	                const Color& color, bool filled = false);
	void drawBitmap(Surface& surface, int x, int y, int w, int h,
	                const std::vector<uint32_t>& data);
	void drawChar(Surface& surface, int x, int y, char c, const Color& color);
	void drawText(Surface& surface, int x, int y, const std::string& text,
	              const Color& color, int letterSpacing = 1);
	int getTextWidth(const std::string& text, int letterSpacing = 1);

private:
	Painter();
	~Painter();
	Painter(const Painter&) = delete;
	Painter& operator=(const Painter&) = delete;
};

#endif
