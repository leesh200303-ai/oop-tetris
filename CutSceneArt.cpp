#include "CutSceneArt.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace CutSceneArt {

namespace {

inline constexpr int OPENING_PX_W = OPENING_COLS;      // 108 px
inline constexpr int OPENING_PX_H = OPENING_ROWS * 2;  // 60 px

struct Clip {
	int x0, y0, x1, y1;
};

struct Star {
	int x, y, phase;
	bool sparkle;
};

// 하드코딩된 팔레트 (R, G, B)
constexpr Rgb PANEL_BG     { 8, 9, 16 };
constexpr Rgb PANEL_LINE   { 232, 236, 245 };

constexpr Rgb SKY_TOP      { 10, 14, 30 };
constexpr Rgb SKY_MID      { 22, 30, 58 };
constexpr Rgb SKY_HORIZ    { 40, 44, 78 };
constexpr Rgb SKY_DIS_TOP  { 24, 12, 22 };
constexpr Rgb SKY_DIS_MID  { 58, 22, 30 };
constexpr Rgb SKY_DIS_HOR  { 98, 38, 34 };

constexpr Rgb STAR_DIM     { 95, 110, 150 };
constexpr Rgb STAR_MID     { 175, 192, 230 };
constexpr Rgb STAR_BRIGHT  { 250, 252, 255 };
constexpr Rgb STAR_GOLD    { 255, 232, 168 };

constexpr Rgb HILL_FAR     { 18, 24, 42 };
constexpr Rgb GROUND_DARK  { 24, 34, 32 };
constexpr Rgb GROUND_TOP   { 38, 56, 46 };
constexpr Rgb RUIN_GROUND  { 30, 22, 24 };
constexpr Rgb CRATER_DARK  { 16, 11, 14 };
constexpr Rgb CRATER_GLOW  { 195, 68, 38 };
constexpr Rgb SMOKE_DARK   { 46, 42, 48 };
constexpr Rgb SMOKE_LIGHT  { 78, 72, 82 };

constexpr Rgb METEOR_GLOW  { 190, 48, 42 };
constexpr Rgb METEOR_TAIL  { 250, 128, 42 };
constexpr Rgb METEOR_CORE  { 255, 246, 205 };

constexpr Rgb HOUSE_WALL   { 176, 154, 132 };
constexpr Rgb HOUSE_SHADE  { 118, 100, 88 };
constexpr Rgb ROOF_RED     { 162, 62, 58 };
constexpr Rgb ROOF_BLUE    { 68, 96, 142 };
constexpr Rgb WIN_WARM     { 255, 212, 110 };
constexpr Rgb DEBRIS       { 82, 70, 68 };

constexpr Rgb FAC_WALL     { 122, 74, 62 };
constexpr Rgb FAC_DARK     { 78, 46, 42 };
constexpr Rgb FAC_ROOF     { 58, 66, 82 };
constexpr Rgb FAC_CHIMNEY  { 68, 54, 54 };

constexpr Rgb STONE_LIGHT  { 196, 204, 214 };
constexpr Rgb STONE_MID    { 138, 148, 164 };
constexpr Rgb STONE_DARK   { 86, 94, 112 };
constexpr Rgb WATER_DEEP   { 48, 132, 215 };
constexpr Rgb WATER_BRIGHT { 152, 228, 255 };

constexpr Rgb TOWER_WALL   { 156, 146, 134 };
constexpr Rgb TOWER_DARK   { 98, 90, 84 };
constexpr Rgb TOWER_ROOF   { 52, 74, 118 };
constexpr Rgb CLOCK_FACE   { 248, 240, 212 };
constexpr Rgb CLOCK_RIM    { 218, 174, 72 };
constexpr Rgb CLOCK_HAND   { 34, 34, 44 };

constexpr Rgb PAL_WALL     { 218, 214, 204 };
constexpr Rgb PAL_SHADE    { 158, 154, 148 };
constexpr Rgb PAL_ROOF     { 58, 88, 156 };
constexpr Rgb PAL_GOLD     { 240, 194, 78 };
constexpr Rgb PAL_BANNER   { 204, 52, 68 };
constexpr Rgb PAL_GATE     { 42, 34, 38 };

constexpr std::array<Star, 26> OPENING_STARS = {{
	{7, 5, 0, true},   {14, 11, 2, false}, {21, 6, 4, false},  {29, 9, 1, true},
	{36, 4, 3, false}, {44, 12, 5, false}, {50, 7, 2, true},   {58, 5, 0, false},
	{65, 10, 4, true}, {72, 6, 1, false},  {80, 11, 3, false}, {88, 5, 5, true},
	{96, 8, 2, false}, {102, 13, 0, false},{10, 18, 4, false}, {25, 16, 1, false},
	{39, 19, 3, true}, {48, 17, 5, false}, {61, 16, 2, false}, {76, 18, 0, true},
	{92, 16, 4, false},{101, 21, 1, false},{18, 23, 3, false}, {33, 24, 5, false},
	{68, 22, 2, false},{84, 23, 0, false},
}};

constexpr std::array<Star, 14> STAGE_STARS = {{
	{4, 3, 0, true},   {11, 6, 2, false},  {18, 3, 4, false},  {26, 5, 1, true},
	{34, 3, 3, false}, {42, 6, 5, true},   {7, 11, 2, false},  {15, 10, 4, true},
	{29, 11, 0, false},{38, 10, 3, false}, {44, 13, 1, false}, {5, 16, 5, false},
	{22, 14, 2, false},{41, 17, 4, false},
}};

void setPx(PixelBuffer& buf, int x, int y, Rgb c, const Clip* clip = nullptr) {
	if (clip != nullptr) {
		if (x < clip->x0 || x >= clip->x1 || y < clip->y0 || y >= clip->y1) return;
	}
	if (x >= 0 && x < buf.width && y >= 0 && y < buf.height) {
		buf.at(x, y) = c;
	}
}

void fillRect(PixelBuffer& buf, int x0, int y0, int x1, int y1, Rgb c, const Clip* clip = nullptr) {
	for (int y = y0; y < y1; ++y) {
		for (int x = x0; x < x1; ++x) {
			setPx(buf, x, y, c, clip);
		}
	}
}

void drawRectBorder(PixelBuffer& buf, int x0, int y0, int x1, int y1, Rgb c) {
	for (int x = x0; x < x1; ++x) {
		setPx(buf, x, y0, c);
		setPx(buf, x, y1 - 1, c);
	}
	for (int y = y0; y < y1; ++y) {
		setPx(buf, x0, y, c);
		setPx(buf, x1 - 1, y, c);
	}
}

void drawLine(PixelBuffer& buf, int x0, int y0, int x1, int y1, Rgb c, const Clip* clip = nullptr) {
	int dx = std::abs(x1 - x0);
	int dy = -std::abs(y1 - y0);
	int sx = (x0 < x1) ? 1 : -1;
	int sy = (y0 < y1) ? 1 : -1;
	int err = dx + dy;
	while (true) {
		setPx(buf, x0, y0, c, clip);
		if (x0 == x1 && y0 == y1) break;
		int e2 = 2 * err;
		if (e2 >= dy) { err += dy; x0 += sx; }
		if (e2 <= dx) { err += dx; y0 += sy; }
	}
}

void drawCircle(PixelBuffer& buf, int cx, int cy, int r, Rgb c, const Clip* clip = nullptr) {
	int r2 = r * r;
	for (int y = cy - r; y <= cy + r; ++y) {
		for (int x = cx - r; x <= cx + r; ++x) {
			if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r2) {
				setPx(buf, x, y, c, clip);
			}
		}
	}
}

void drawTriangle(PixelBuffer& buf, int cx, int topY, int baseY, int halfW, Rgb c, const Clip* clip = nullptr) {
	int h = (std::max)(1, baseY - topY);
	for (int y = topY; y <= baseY; ++y) {
		int span = (halfW * (y - topY)) / h;
		for (int x = cx - span; x <= cx + span; ++x) {
			setPx(buf, x, y, c, clip);
		}
	}
}

Rgb lerpColor(Rgb a, Rgb b, double k) {
	return {
		static_cast<uint8_t>(a.r * (1.0 - k) + b.r * k),
		static_cast<uint8_t>(a.g * (1.0 - k) + b.g * k),
		static_cast<uint8_t>(a.b * (1.0 - k) + b.b * k),
	};
}

void drawSky(PixelBuffer& buf, Rgb top, Rgb mid, Rgb horiz, const Clip* clip) {
	int h = (std::max)(1, clip->y1 - clip->y0 - 1);
	for (int y = clip->y0; y < clip->y1; ++y) {
		double t = static_cast<double>(y - clip->y0) / h;
		Rgb c = (t < 0.55) ? lerpColor(top, mid, t / 0.55)
		                   : lerpColor(mid, horiz, (t - 0.55) / 0.45);
		for (int x = clip->x0; x < clip->x1; ++x) {
			setPx(buf, x, y, c, clip);
		}
	}
}

template <size_t N>
void drawTwinklingStars(PixelBuffer& buf, const std::array<Star, N>& stars, int starFrame, const Clip* clip) {
	for (const auto& s : stars) {
		if (s.x < clip->x0 + 1 || s.x >= clip->x1 - 1 || s.y < clip->y0 + 1 || s.y >= clip->y1 - 1) {
			continue;
		}
		int cycle = (starFrame + s.phase) % 6;
		if (cycle == 0) {
			setPx(buf, s.x, s.y, STAR_BRIGHT, clip);
			if (s.sparkle) {
				setPx(buf, s.x - 1, s.y, STAR_MID, clip);
				setPx(buf, s.x + 1, s.y, STAR_MID, clip);
				setPx(buf, s.x, s.y - 1, STAR_MID, clip);
				setPx(buf, s.x, s.y + 1, STAR_MID, clip);
			}
		}
		else if (cycle == 1 || cycle == 5) {
			setPx(buf, s.x, s.y, s.sparkle ? STAR_GOLD : STAR_MID, clip);
		}
		else {
			setPx(buf, s.x, s.y, STAR_DIM, clip);
		}
	}
}

void drawTinyHouse(PixelBuffer& buf, int x, int groundY, int w, int h, Rgb roof, const Clip* clip) {
	int topY = groundY - h;
	fillRect(buf, x, topY, x + w, groundY, HOUSE_WALL, clip);
	fillRect(buf, x + w - 2, topY, x + w, groundY, HOUSE_SHADE, clip);
	drawTriangle(buf, x + w / 2, topY - (w / 2 + 1), topY, w / 2 + 1, roof, clip);
	if (w >= 6 && h >= 5) {
		fillRect(buf, x + 2, topY + 2, x + 4, topY + 4, WIN_WARM, clip);
	}
}

void appendAnsiW(std::wstring& out, bool isFg, Rgb c) {
	out += (isFg ? L"\x1b[38;2;" : L"\x1b[48;2;");
	out += std::to_wstring(c.r);
	out += L';';
	out += std::to_wstring(c.g);
	out += L';';
	out += std::to_wstring(c.b);
	out += L'm';
}

Rgb avgColor(Rgb a, Rgb b) {
	return {
		static_cast<uint8_t>((static_cast<int>(a.r) + b.r) / 2),
		static_cast<uint8_t>((static_cast<int>(a.g) + b.g) / 2),
		static_cast<uint8_t>((static_cast<int>(a.b) + b.b) / 2),
	};
}

} // namespace

PixelBuffer::PixelBuffer(int w, int h, Rgb fill)
	: width(w), height(h), pixels(static_cast<size_t>(w * h), fill) {}

Rgb& PixelBuffer::at(int x, int y) {
	return pixels[static_cast<size_t>(y * width + x)];
}

const Rgb& PixelBuffer::at(int x, int y) const {
	return pixels[static_cast<size_t>(y * width + x)];
}

StageBuilding buildingFromStage(int stage) {
	if (stage <= 1) return StageBuilding::FACTORY;
	if (stage == 2) return StageBuilding::FOUNTAIN;
	if (stage == 3) return StageBuilding::CLOCK_TOWER;
	return StageBuilding::PALACE;
}

PixelBuffer renderOpeningScene(OpeningSceneId scene, int starFrame) {
	PixelBuffer buf(OPENING_PX_W, OPENING_PX_H, PANEL_BG);
	Clip panel{ 2, 2, OPENING_PX_W - 2, OPENING_PX_H - 2 };

	if (scene == OpeningSceneId::METEOR) {
		drawSky(buf, SKY_TOP, SKY_MID, SKY_HORIZ, &panel);
		drawTwinklingStars(buf, OPENING_STARS, starFrame, &panel);

		for (int x = panel.x0; x < panel.x1; ++x) {
			int hill = 43 + static_cast<int>(2.5 * std::sin(x * 0.08));
			fillRect(buf, x, hill, x + 1, 50, HILL_FAR, &panel);
		}
		fillRect(buf, panel.x0, 49, panel.x1, 51, GROUND_TOP, &panel);
		fillRect(buf, panel.x0, 51, panel.x1, panel.y1, GROUND_DARK, &panel);

		drawTinyHouse(buf, 10, 49, 8, 6, ROOF_RED, &panel);
		drawTinyHouse(buf, 22, 49, 7, 5, ROOF_BLUE, &panel);
		drawTinyHouse(buf, 34, 49, 9, 6, ROOF_RED, &panel);
		drawTinyHouse(buf, 49, 49, 8, 7, ROOF_BLUE, &panel);
		drawTinyHouse(buf, 64, 49, 7, 5, ROOF_RED, &panel);
		drawTinyHouse(buf, 77, 49, 9, 6, ROOF_BLUE, &panel);
		drawTinyHouse(buf, 91, 49, 8, 5, ROOF_RED, &panel);

		const int tinyPeopleX[] = { 20, 45, 60, 88 };
		for (int px : tinyPeopleX) {
			setPx(buf, px, 47, STAR_GOLD, &panel);
			setPx(buf, px, 48, PAL_BANNER, &panel);
		}

		for (int i = -4; i <= 4; ++i) {
			drawLine(buf, 96 + i, 4, 58 + i / 2, 30, METEOR_GLOW, &panel);
		}
		for (int i = -2; i <= 2; ++i) {
			drawLine(buf, 90 + i, 8, 58, 30, METEOR_TAIL, &panel);
		}
		drawCircle(buf, 58, 30, 5, METEOR_GLOW, &panel);
		drawCircle(buf, 58, 30, 3, METEOR_TAIL, &panel);
		drawCircle(buf, 57, 30, 2, METEOR_CORE, &panel);
	}
	else {
		drawSky(buf, SKY_DIS_TOP, SKY_DIS_MID, SKY_DIS_HOR, &panel);
		drawTwinklingStars(buf, OPENING_STARS, starFrame, &panel);

		drawCircle(buf, 54, 24, 9, SMOKE_DARK, &panel);
		drawCircle(buf, 48, 32, 7, SMOKE_DARK, &panel);
		drawCircle(buf, 60, 31, 6, SMOKE_LIGHT, &panel);
		drawCircle(buf, 26, 36, 5, SMOKE_DARK, &panel);
		drawCircle(buf, 83, 34, 5, SMOKE_DARK, &panel);

		fillRect(buf, panel.x0, 47, panel.x1, panel.y1, RUIN_GROUND, &panel);
		drawCircle(buf, 54, 53, 16, CRATER_DARK, &panel);
		fillRect(buf, 36, 47, 72, 50, RUIN_GROUND, &panel);
		drawCircle(buf, 54, 49, 12, CRATER_DARK, &panel);
		drawCircle(buf, 54, 48, 5, CRATER_GLOW, &panel);
		drawCircle(buf, 54, 48, 2, METEOR_TAIL, &panel);

		fillRect(buf, 10, 44, 17, 48, HOUSE_SHADE, &panel);
		drawLine(buf, 9, 44, 19, 46, ROOF_RED, &panel);
		drawLine(buf, 9, 43, 18, 45, ROOF_RED, &panel);
		fillRect(buf, 22, 45, 29, 48, DEBRIS, &panel);
		drawLine(buf, 21, 46, 31, 43, ROOF_BLUE, &panel);

		fillRect(buf, 77, 44, 85, 48, HOUSE_SHADE, &panel);
		drawLine(buf, 75, 45, 86, 42, ROOF_BLUE, &panel);
		fillRect(buf, 90, 45, 98, 48, DEBRIS, &panel);
		drawLine(buf, 89, 43, 99, 46, ROOF_RED, &panel);

		const int debrisPts[][2] = {
			{33, 47}, {35, 46}, {38, 48}, {70, 47}, {73, 46}, {75, 48}, {19, 48}, {87, 48}
		};
		for (const auto& pt : debrisPts) {
			fillRect(buf, pt[0], pt[1], pt[0] + 2, pt[1] + 2, DEBRIS, &panel);
		}
	}

	drawRectBorder(buf, 1, 1, OPENING_PX_W - 1, OPENING_PX_H - 1, PANEL_LINE);
	return buf;
}

PixelBuffer renderStageBuilding(StageBuilding building, int rows, int starFrame, int revealedRows) {
	const int pxW = STAGE_ART_COLS;
	const int pxH = (std::max)(8, rows * 2);
	PixelBuffer buf(pxW, pxH, SKY_TOP);
	Clip fullClip{ 0, 0, pxW, pxH };

	// 1. 배경 밤하늘 + 반짝이는 별빛은 항상 전체 영역에 그림
	drawSky(buf, SKY_TOP, SKY_MID, SKY_HORIZ, &fullClip);
	drawTwinklingStars(buf, STAGE_STARS, starFrame, &fullClip);

	// 2. 아래에서부터 revealedRows행(한 행 = 2픽셀)만큼만 건물이 드러나도록 클립 영역 제한
	const int clampedRows = (revealedRows < 0) ? rows : std::clamp(revealedRows, 0, rows);
	const int revealTopY = pxH - clampedRows * 2;
	if (clampedRows <= 0) {
		return buf;
	}
	Clip revealClip{ 0, revealTopY, pxW, pxH };

	const int groundY = pxH - 4;
	const int cx = pxW / 2;

	if (building == StageBuilding::FACTORY) {
		fillRect(buf, 0, groundY, pxW, groundY + 1, GROUND_TOP, &revealClip);
		fillRect(buf, 0, groundY + 1, pxW, pxH, GROUND_DARK, &revealClip);

		fillRect(buf, 7, groundY - 15, 11, groundY - 8, FAC_CHIMNEY, &revealClip);
		fillRect(buf, 13, groundY - 13, 16, groundY - 8, FAC_CHIMNEY, &revealClip);
		drawCircle(buf, 9, groundY - 18, 2, SMOKE_LIGHT, &revealClip);
		drawCircle(buf, 12, groundY - 20, 2, SMOKE_DARK, &revealClip);

		fillRect(buf, 4, groundY - 8, 44, groundY, FAC_WALL, &revealClip);
		fillRect(buf, 4, groundY - 2, 44, groundY, FAC_DARK, &revealClip);

		for (int gx = 4; gx < 44; gx += 10) {
			drawTriangle(buf, gx + 5, groundY - 11, groundY - 8, 5, FAC_ROOF, &revealClip);
		}
		for (int wx = 7; wx <= 39; wx += 6) {
			fillRect(buf, wx, groundY - 6, wx + 4, groundY - 3, WIN_WARM, &revealClip);
		}
	}
	else if (building == StageBuilding::FOUNTAIN) {
		fillRect(buf, 0, groundY, pxW, groundY + 1, STONE_DARK, &revealClip);
		fillRect(buf, 0, groundY + 1, pxW, pxH, GROUND_DARK, &revealClip);

		fillRect(buf, cx - 18, groundY - 4, cx + 18, groundY, STONE_MID, &revealClip);
		fillRect(buf, cx - 19, groundY - 5, cx + 19, groundY - 4, STONE_LIGHT, &revealClip);
		fillRect(buf, cx - 16, groundY - 4, cx + 16, groundY - 3, WATER_DEEP, &revealClip);

		fillRect(buf, cx - 4, groundY - 12, cx + 4, groundY - 4, STONE_MID, &revealClip);
		fillRect(buf, cx - 9, groundY - 13, cx + 9, groundY - 11, STONE_LIGHT, &revealClip);
		fillRect(buf, cx - 2, groundY - 19, cx + 2, groundY - 13, STONE_LIGHT, &revealClip);
		fillRect(buf, cx - 4, groundY - 20, cx + 4, groundY - 18, STONE_LIGHT, &revealClip);

		fillRect(buf, cx - 1, groundY - 25, cx + 1, groundY - 20, WATER_BRIGHT, &revealClip);
		for (int dx = 1; dx <= 14; ++dx) {
			int wy = (groundY - 24) + (dx * dx) / 9;
			if (wy <= groundY - 5) {
				Rgb wc = (dx % 2 == 0) ? WATER_BRIGHT : WATER_DEEP;
				setPx(buf, cx - dx, wy, wc, &revealClip);
				setPx(buf, cx + dx, wy, wc, &revealClip);
				if (wy + 1 <= groundY - 5) {
					setPx(buf, cx - dx, wy + 1, WATER_DEEP, &revealClip);
					setPx(buf, cx + dx, wy + 1, WATER_DEEP, &revealClip);
				}
			}
		}
	}
	else if (building == StageBuilding::CLOCK_TOWER) {
		fillRect(buf, 0, groundY, pxW, groundY + 1, GROUND_TOP, &revealClip);
		fillRect(buf, 0, groundY + 1, pxW, pxH, GROUND_DARK, &revealClip);

		fillRect(buf, cx - 8, groundY - 8, cx + 8, groundY, TOWER_DARK, &revealClip);
		fillRect(buf, cx - 6, groundY - 25, cx + 6, groundY - 8, TOWER_WALL, &revealClip);
		fillRect(buf, cx + 4, groundY - 25, cx + 6, groundY - 8, TOWER_DARK, &revealClip);

		drawTriangle(buf, cx, groundY - 33, groundY - 25, 8, TOWER_ROOF, &revealClip);
		drawLine(buf, cx, groundY - 36, cx, groundY - 33, CLOCK_RIM, &revealClip);

		const int clockY = groundY - 19;
		drawCircle(buf, cx, clockY, 4, CLOCK_RIM, &revealClip);
		drawCircle(buf, cx, clockY, 3, CLOCK_FACE, &revealClip);
		drawLine(buf, cx, clockY, cx, clockY - 3, CLOCK_HAND, &revealClip);
		drawLine(buf, cx, clockY, cx + 2, clockY, CLOCK_HAND, &revealClip);

		fillRect(buf, cx - 2, groundY - 5, cx + 2, groundY, PAL_GATE, &revealClip);
		fillRect(buf, cx - 1, groundY - 13, cx + 1, groundY - 10, WIN_WARM, &revealClip);
	}
	else {
		fillRect(buf, 0, groundY, pxW, groundY + 1, STONE_LIGHT, &revealClip);
		fillRect(buf, 0, groundY + 1, pxW, pxH, STONE_DARK, &revealClip);

		fillRect(buf, 2, groundY - 15, pxW - 2, groundY, PAL_WALL, &revealClip);
		fillRect(buf, 2, groundY - 3, pxW - 2, groundY, PAL_SHADE, &revealClip);
		for (int bx = 2; bx < pxW - 2; bx += 3) {
			fillRect(buf, bx, groundY - 17, bx + 2, groundY - 15, PAL_WALL, &revealClip);
		}

		const int outerTowers[] = { 6, pxW - 7 };
		for (int tx : outerTowers) {
			fillRect(buf, tx - 3, groundY - 23, tx + 4, groundY, PAL_WALL, &revealClip);
			fillRect(buf, tx + 2, groundY - 23, tx + 4, groundY, PAL_SHADE, &revealClip);
			drawTriangle(buf, tx, groundY - 30, groundY - 23, 4, PAL_ROOF, &revealClip);
			drawLine(buf, tx, groundY - 33, tx, groundY - 30, PAL_GOLD, &revealClip);
			fillRect(buf, tx + 1, groundY - 33, tx + 4, groundY - 31, PAL_BANNER, &revealClip);
		}

		fillRect(buf, cx - 12, groundY - 23, cx + 12, groundY, PAL_WALL, &revealClip);
		const int innerTowers[] = { cx - 10, cx + 10 };
		for (int tx : innerTowers) {
			fillRect(buf, tx - 2, groundY - 27, tx + 3, groundY, PAL_WALL, &revealClip);
			drawTriangle(buf, tx, groundY - 32, groundY - 27, 3, PAL_ROOF, &revealClip);
			setPx(buf, tx, groundY - 33, PAL_GOLD, &revealClip);
		}

		drawCircle(buf, cx, groundY - 23, 7, PAL_ROOF, &revealClip);
		fillRect(buf, cx - 8, groundY - 23, cx + 8, groundY - 15, PAL_WALL, &revealClip);
		fillRect(buf, cx - 7, groundY - 24, cx + 7, groundY - 22, PAL_GOLD, &revealClip);
		drawLine(buf, cx, groundY - 35, cx, groundY - 30, PAL_GOLD, &revealClip);
		fillRect(buf, cx + 1, groundY - 35, cx + 5, groundY - 32, PAL_BANNER, &revealClip);

		// 둥근 황금 테두리 정문 아치
		drawCircle(buf, cx, groundY - 8, 5, PAL_GOLD, &revealClip);
		fillRect(buf, cx - 5, groundY - 8, cx + 6, groundY, PAL_GOLD, &revealClip);
		drawCircle(buf, cx, groundY - 8, 4, PAL_GATE, &revealClip);
		fillRect(buf, cx - 4, groundY - 8, cx + 5, groundY, PAL_GATE, &revealClip);

		for (int wx = 10; wx <= pxW - 12; wx += 5) {
			if (std::abs(wx - cx) <= 6) continue;
			fillRect(buf, wx, groundY - 12, wx + 2, groundY - 9, WIN_WARM, &revealClip);
			fillRect(buf, wx, groundY - 6, wx + 2, groundY - 4, WIN_WARM, &revealClip);
		}
		for (int wx = cx - 6; wx <= cx + 4; wx += 4) {
			fillRect(buf, wx, groundY - 19, wx + 2, groundY - 16, WIN_WARM, &revealClip);
		}
	}

	return buf;
}

std::vector<std::wstring> encodeHalfBlockLines(const PixelBuffer& buf, int cellWidth) {
	const int stepX = (cellWidth >= 2) ? 2 : 1;
	const int rows = buf.height / 2;
	std::vector<std::wstring> lines;
	lines.reserve(static_cast<size_t>(rows));

	for (int row = 0; row < rows; ++row) {
		const int yTop = row * 2;
		const int yBot = yTop + 1;
		std::wstring line;
		line.reserve(static_cast<size_t>((buf.width / stepX) * 18));

		bool hasFg = false;
		bool hasBg = false;
		Rgb prevFg{};
		Rgb prevBg{};

		for (int x = 0; x < buf.width; x += stepX) {
			Rgb fg = buf.at(x, yTop);
			Rgb bg = buf.at(x, yBot);
			if (stepX == 2 && x + 1 < buf.width) {
				fg = avgColor(fg, buf.at(x + 1, yTop));
				bg = avgColor(bg, buf.at(x + 1, yBot));
			}
			if (!hasFg || fg != prevFg) {
				appendAnsiW(line, true, fg);
				prevFg = fg;
				hasFg = true;
			}
			if (!hasBg || bg != prevBg) {
				appendAnsiW(line, false, bg);
				prevBg = bg;
				hasBg = true;
			}
			line.push_back(L'\u2580'); // '▀' (상단 = 전경색, 하단 = 배경색)
		}
		line += L"\x1b[0m";
		lines.push_back(std::move(line));
	}
	return lines;
}

} // namespace CutSceneArt