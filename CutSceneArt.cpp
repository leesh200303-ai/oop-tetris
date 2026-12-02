#include "CutSceneArt.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace CutSceneArt {

namespace {

inline constexpr int OPENING_PX_W = OPENING_COLS;      // 108 px
inline constexpr int OPENING_PX_H = OPENING_ROWS * 2;  // 60 px
inline constexpr double PI = 3.14159265358979323846;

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
constexpr Rgb SKY_DAWN_TOP { 16, 22, 48 };
constexpr Rgb SKY_DAWN_MID { 38, 44, 82 };
constexpr Rgb SKY_DAWN_HOR { 94, 72, 92 };

constexpr Rgb STAR_DIM     { 95, 110, 150 };
constexpr Rgb STAR_MID     { 175, 192, 230 };
constexpr Rgb STAR_BRIGHT  { 250, 252, 255 };
constexpr Rgb STAR_GOLD    { 255, 232, 168 };

// 스테이지 클리어 원형 노란 후광 팔레트
constexpr Rgb HALO_SOFT    { 92, 74, 34 };
constexpr Rgb HALO_MID     { 182, 142, 42 };
constexpr Rgb HALO_BRIGHT  { 252, 214, 78 };
constexpr Rgb HALO_CORE    { 255, 246, 178 };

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

void blendPx(PixelBuffer& buf, int x, int y, Rgb c, double alpha, const Clip* clip = nullptr) {
	if (clip != nullptr) {
		if (x < clip->x0 || x >= clip->x1 || y < clip->y0 || y >= clip->y1) return;
	}
	if (x >= 0 && x < buf.width && y >= 0 && y < buf.height) {
		const Rgb dst = buf.at(x, y);
		buf.at(x, y) = {
			static_cast<uint8_t>(dst.r * (1.0 - alpha) + c.r * alpha),
			static_cast<uint8_t>(dst.g * (1.0 - alpha) + c.g * alpha),
			static_cast<uint8_t>(dst.b * (1.0 - alpha) + c.b * alpha),
		};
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

// ---------------------------------------------------------------------------
// 원형 노란 후광 + 회전 광선 (완성된 건물 뒤에 배치)
// ---------------------------------------------------------------------------
void drawRotatingGoldenHalo(PixelBuffer& buf, int cx, int cy, double baseRadius, int haloFrame, const Clip* clip) {
	const double rot = haloFrame * (PI / 12.0); // 15도씩 회전 (24프레임 1회전)
	const double outerR = baseRadius + 5.5;
	const int minX = (std::max)(clip->x0, static_cast<int>(cx - outerR - 2));
	const int maxX = (std::min)(clip->x1 - 1, static_cast<int>(cx + outerR + 2));
	const int minY = (std::max)(clip->y0, static_cast<int>(cy - outerR - 2));
	const int maxY = (std::min)(clip->y1 - 1, static_cast<int>(cy + outerR + 2));

	// 1) 부드러운 원형 황금 발광 + 8갈래 회전 광선
	for (int y = minY; y <= maxY; ++y) {
		for (int x = minX; x <= maxX; ++x) {
			const double dx = static_cast<double>(x - cx);
			const double dy = static_cast<double>(y - cy);
			const double dist = std::sqrt(dx * dx + dy * dy);
			if (dist > outerR) continue;

			const double angle = std::atan2(dy, dx);
			// 8방향 회전 광선 강도 (0.0 ~ 1.0)
			const double rayWave = 0.5 + 0.5 * std::cos(8.0 * (angle - rot));
			const double raySharp = std::pow(rayWave, 3.0);

			// 원형 후광 테두리 링 (dist ≈ baseRadius)
			const double ringDiff = std::abs(dist - baseRadius);
			if (ringDiff <= 1.25) {
				const Rgb ringColor = (rayWave > 0.65) ? HALO_CORE : HALO_BRIGHT;
				blendPx(buf, x, y, ringColor, 0.92, clip);
			}
			else if (dist < baseRadius) {
				// 링 안쪽 따뜻한 황금빛 + 회전 광선
				const double radial = 1.0 - (dist / (std::max)(1.0, baseRadius));
				const double alpha = (std::min)(0.85, 0.22 + radial * 0.35 + raySharp * 0.38);
				const Rgb col = (raySharp > 0.55) ? HALO_BRIGHT : HALO_MID;
				blendPx(buf, x, y, col, alpha, clip);
			}
			else {
				// 링 바깥으로 뻗어 회전하는 빛줄기
				const double falloff = 1.0 - (dist - baseRadius) / (outerR - baseRadius);
				if (raySharp > 0.45) {
					blendPx(buf, x, y, HALO_BRIGHT, falloff * raySharp * 0.85, clip);
				}
				else if (falloff > 0.35) {
					blendPx(buf, x, y, HALO_SOFT, falloff * 0.35, clip);
				}
			}
		}
	}

	// 2) 원형 궤도를 따라 공전하는 6개의 밝은 황금 빛망울
	for (int i = 0; i < 6; ++i) {
		const double a = rot + i * (PI / 3.0);
		const int px = static_cast<int>(std::llround(cx + std::cos(a) * baseRadius));
		const int py = static_cast<int>(std::llround(cy + std::sin(a) * baseRadius));
		setPx(buf, px, py, HALO_CORE, clip);
		setPx(buf, px + 1, py, HALO_BRIGHT, clip);
		setPx(buf, px - 1, py, HALO_BRIGHT, clip);
		setPx(buf, px, py + 1, HALO_BRIGHT, clip);
		setPx(buf, px, py - 1, HALO_BRIGHT, clip);
	}
}

// ---------------------------------------------------------------------------
// 공통 스테이지 건물 4종 드로잉 (클리핑 영역에 맞춰 렌더링)
// ---------------------------------------------------------------------------
void drawStageBuildingGeometry(PixelBuffer& buf, StageBuilding building, int groundY, int cx, const Clip* clip) {
	const int pxW = buf.width;
	const int pxH = buf.height;

	if (building == StageBuilding::FACTORY) {
		fillRect(buf, 0, groundY, pxW, groundY + 1, GROUND_TOP, clip);
		fillRect(buf, 0, groundY + 1, pxW, pxH, GROUND_DARK, clip);

		fillRect(buf, 7, groundY - 15, 11, groundY - 8, FAC_CHIMNEY, clip);
		fillRect(buf, 13, groundY - 13, 16, groundY - 8, FAC_CHIMNEY, clip);
		drawCircle(buf, 9, groundY - 18, 2, SMOKE_LIGHT, clip);
		drawCircle(buf, 12, groundY - 20, 2, SMOKE_DARK, clip);

		fillRect(buf, 4, groundY - 8, 44, groundY, FAC_WALL, clip);
		fillRect(buf, 4, groundY - 2, 44, groundY, FAC_DARK, clip);

		for (int gx = 4; gx < 44; gx += 10) {
			drawTriangle(buf, gx + 5, groundY - 11, groundY - 8, 5, FAC_ROOF, clip);
		}
		for (int wx = 7; wx <= 39; wx += 6) {
			fillRect(buf, wx, groundY - 6, wx + 4, groundY - 3, WIN_WARM, clip);
		}
	}
	else if (building == StageBuilding::FOUNTAIN) {
		fillRect(buf, 0, groundY, pxW, groundY + 1, STONE_DARK, clip);
		fillRect(buf, 0, groundY + 1, pxW, pxH, GROUND_DARK, clip);

		fillRect(buf, cx - 18, groundY - 4, cx + 18, groundY, STONE_MID, clip);
		fillRect(buf, cx - 19, groundY - 5, cx + 19, groundY - 4, STONE_LIGHT, clip);
		fillRect(buf, cx - 16, groundY - 4, cx + 16, groundY - 3, WATER_DEEP, clip);

		fillRect(buf, cx - 4, groundY - 12, cx + 4, groundY - 4, STONE_MID, clip);
		fillRect(buf, cx - 9, groundY - 13, cx + 9, groundY - 11, STONE_LIGHT, clip);
		fillRect(buf, cx - 2, groundY - 19, cx + 2, groundY - 13, STONE_LIGHT, clip);
		fillRect(buf, cx - 4, groundY - 20, cx + 4, groundY - 18, STONE_LIGHT, clip);

		fillRect(buf, cx - 1, groundY - 25, cx + 1, groundY - 20, WATER_BRIGHT, clip);
		for (int dx = 1; dx <= 14; ++dx) {
			int wy = (groundY - 24) + (dx * dx) / 9;
			if (wy <= groundY - 5) {
				Rgb wc = (dx % 2 == 0) ? WATER_BRIGHT : WATER_DEEP;
				setPx(buf, cx - dx, wy, wc, clip);
				setPx(buf, cx + dx, wy, wc, clip);
				if (wy + 1 <= groundY - 5) {
					setPx(buf, cx - dx, wy + 1, WATER_DEEP, clip);
					setPx(buf, cx + dx, wy + 1, WATER_DEEP, clip);
				}
			}
		}
	}
	else if (building == StageBuilding::CLOCK_TOWER) {
		fillRect(buf, 0, groundY, pxW, groundY + 1, GROUND_TOP, clip);
		fillRect(buf, 0, groundY + 1, pxW, pxH, GROUND_DARK, clip);

		fillRect(buf, cx - 8, groundY - 8, cx + 8, groundY, TOWER_DARK, clip);
		fillRect(buf, cx - 6, groundY - 25, cx + 6, groundY - 8, TOWER_WALL, clip);
		fillRect(buf, cx + 4, groundY - 25, cx + 6, groundY - 8, TOWER_DARK, clip);

		drawTriangle(buf, cx, groundY - 33, groundY - 25, 8, TOWER_ROOF, clip);
		drawLine(buf, cx, groundY - 36, cx, groundY - 33, CLOCK_RIM, clip);

		const int clockY = groundY - 19;
		drawCircle(buf, cx, clockY, 4, CLOCK_RIM, clip);
		drawCircle(buf, cx, clockY, 3, CLOCK_FACE, clip);
		drawLine(buf, cx, clockY, cx, clockY - 3, CLOCK_HAND, clip);
		drawLine(buf, cx, clockY, cx + 2, clockY, CLOCK_HAND, clip);

		fillRect(buf, cx - 2, groundY - 5, cx + 2, groundY, PAL_GATE, clip);
		fillRect(buf, cx - 1, groundY - 13, cx + 1, groundY - 10, WIN_WARM, clip);
	}
	else {
		fillRect(buf, 0, groundY, pxW, groundY + 1, STONE_LIGHT, clip);
		fillRect(buf, 0, groundY + 1, pxW, pxH, STONE_DARK, clip);

		fillRect(buf, 2, groundY - 15, pxW - 2, groundY, PAL_WALL, clip);
		fillRect(buf, 2, groundY - 3, pxW - 2, groundY, PAL_SHADE, clip);
		for (int bx = 2; bx < pxW - 2; bx += 3) {
			fillRect(buf, bx, groundY - 17, bx + 2, groundY - 15, PAL_WALL, clip);
		}

		const int outerTowers[] = { 6, pxW - 7 };
		for (int tx : outerTowers) {
			fillRect(buf, tx - 3, groundY - 23, tx + 4, groundY, PAL_WALL, clip);
			fillRect(buf, tx + 2, groundY - 23, tx + 4, groundY, PAL_SHADE, clip);
			drawTriangle(buf, tx, groundY - 30, groundY - 23, 4, PAL_ROOF, clip);
			drawLine(buf, tx, groundY - 33, tx, groundY - 30, PAL_GOLD, clip);
			fillRect(buf, tx + 1, groundY - 33, tx + 4, groundY - 31, PAL_BANNER, clip);
		}

		fillRect(buf, cx - 12, groundY - 23, cx + 12, groundY, PAL_WALL, clip);
		const int innerTowers[] = { cx - 10, cx + 10 };
		for (int tx : innerTowers) {
			fillRect(buf, tx - 2, groundY - 27, tx + 3, groundY, PAL_WALL, clip);
			drawTriangle(buf, tx, groundY - 32, groundY - 27, 3, PAL_ROOF, clip);
			setPx(buf, tx, groundY - 33, PAL_GOLD, clip);
		}

		drawCircle(buf, cx, groundY - 23, 7, PAL_ROOF, clip);
		fillRect(buf, cx - 8, groundY - 23, cx + 8, groundY - 15, PAL_WALL, clip);
		fillRect(buf, cx - 7, groundY - 24, cx + 7, groundY - 22, PAL_GOLD, clip);
		drawLine(buf, cx, groundY - 35, cx, groundY - 30, PAL_GOLD, clip);
		fillRect(buf, cx + 1, groundY - 35, cx + 5, groundY - 32, PAL_BANNER, clip);

		// 둥근 황금 테두리 정문 아치
		drawCircle(buf, cx, groundY - 8, 5, PAL_GOLD, clip);
		fillRect(buf, cx - 5, groundY - 8, cx + 6, groundY, PAL_GOLD, clip);
		drawCircle(buf, cx, groundY - 8, 4, PAL_GATE, clip);
		fillRect(buf, cx - 4, groundY - 8, cx + 5, groundY, PAL_GATE, clip);

		for (int wx = 10; wx <= pxW - 12; wx += 5) {
			if (std::abs(wx - cx) <= 6) continue;
			fillRect(buf, wx, groundY - 12, wx + 2, groundY - 9, WIN_WARM, clip);
			fillRect(buf, wx, groundY - 6, wx + 2, groundY - 4, WIN_WARM, clip);
		}
		for (int wx = cx - 6; wx <= cx + 4; wx += 4) {
			fillRect(buf, wx, groundY - 19, wx + 2, groundY - 16, WIN_WARM, clip);
		}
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

	drawSky(buf, SKY_TOP, SKY_MID, SKY_HORIZ, &fullClip);
	drawTwinklingStars(buf, STAGE_STARS, starFrame, &fullClip);

	const int clampedRows = (revealedRows < 0) ? rows : std::clamp(revealedRows, 0, rows);
	const int revealTopY = pxH - clampedRows * 2;
	if (clampedRows <= 0) {
		return buf;
	}
	Clip revealClip{ 0, revealTopY, pxW, pxH };

	const int groundY = pxH - 4;
	const int cx = pxW / 2;
	drawStageBuildingGeometry(buf, building, groundY, cx, &revealClip);
	return buf;
}

PixelBuffer renderStageClearHalo(StageBuilding building, int rows, int haloFrame) {
	const int pxW = STAGE_ART_COLS;
	const int pxH = (std::max)(8, rows * 2);
	PixelBuffer buf(pxW, pxH, SKY_TOP);
	Clip fullClip{ 0, 0, pxW, pxH };

	drawSky(buf, SKY_TOP, SKY_MID, SKY_HORIZ, &fullClip);
	drawTwinklingStars(buf, STAGE_STARS, haloFrame / 2, &fullClip);

	const int groundY = pxH - 4;
	const int cx = pxW / 2;

	// 각 건물 실루엣에 맞춘 원형 노란 후광 중심과 반지름
	int haloCy = groundY - 16;
	double haloR = 14.0;
	switch (building) {
	case StageBuilding::FACTORY:
		haloCy = groundY - 12;
		haloR = 14.5;
		break;
	case StageBuilding::FOUNTAIN:
		haloCy = groundY - 14;
		haloR = 15.0;
		break;
	case StageBuilding::CLOCK_TOWER:
		haloCy = groundY - 18;
		haloR = 15.5;
		break;
	case StageBuilding::PALACE:
		haloCy = groundY - 19;
		haloR = 17.5;
		break;
	}

	// 1) 완성 건물 뒤쪽에 회전하는 원형 노란 후광
	drawRotatingGoldenHalo(buf, cx, haloCy, haloR, haloFrame, &fullClip);
	// 2) 후광 앞쪽에 100% 완성된 건물 렌더링
	drawStageBuildingGeometry(buf, building, groundY, cx, &fullClip);
	return buf;
}

PixelBuffer renderEndingScene(EndingSceneId scene, int animFrame) {
	PixelBuffer buf(OPENING_PX_W, OPENING_PX_H, PANEL_BG);
	Clip panel{ 2, 2, OPENING_PX_W - 2, OPENING_PX_H - 4 }; // 하단 안내줄 여백 확보

	if (scene == EndingSceneId::VICTORY) {
		// [승리 엔딩] 4개 시설(공장 · 분수대 · 시계탑 · 왕궁)이 모두 복구된 소인국 파노라마
		drawSky(buf, SKY_DAWN_TOP, SKY_DAWN_MID, SKY_DAWN_HOR, &panel);
		drawTwinklingStars(buf, OPENING_STARS, animFrame / 2, &panel);

		// 중앙 왕궁 뒤로 회전하는 웅장한 원형 노란 후광
		drawRotatingGoldenHalo(buf, 54, 24, 18.0, animFrame, &panel);

		// 원경 언덕 & 지면
		const int groundY = 50;
		for (int x = panel.x0; x < panel.x1; ++x) {
			int hill = 45 + static_cast<int>(2.0 * std::sin(x * 0.09));
			fillRect(buf, x, hill, x + 1, groundY, HILL_FAR, &panel);
		}
		fillRect(buf, panel.x0, groundY, panel.x1, groundY + 1, GROUND_TOP, &panel);
		fillRect(buf, panel.x0, groundY + 1, panel.x1, panel.y1, GROUND_DARK, &panel);

		// 1) 좌측: 복구된 공장 (x: 5..25)
		fillRect(buf, 7, groundY - 12, 10, groundY - 6, FAC_CHIMNEY, &panel);
		drawCircle(buf, 8, groundY - 14, 2, SMOKE_LIGHT, &panel);
		fillRect(buf, 5, groundY - 6, 25, groundY, FAC_WALL, &panel);
		for (int gx = 5; gx < 25; gx += 10) {
			drawTriangle(buf, gx + 5, groundY - 9, groundY - 6, 5, FAC_ROOF, &panel);
		}
		for (int wx = 7; wx <= 20; wx += 5) {
			fillRect(buf, wx, groundY - 4, wx + 3, groundY - 2, WIN_WARM, &panel);
		}

		// 2) 좌중앙: 복구된 분수대 (cx = 32)
		const int fx = 32;
		fillRect(buf, fx - 5, groundY - 3, fx + 6, groundY, STONE_MID, &panel);
		fillRect(buf, fx - 1, groundY - 10, fx + 2, groundY - 3, STONE_LIGHT, &panel);
		fillRect(buf, fx, groundY - 14, fx + 1, groundY - 10, WATER_BRIGHT, &panel);
		for (int dx = 1; dx <= 4; ++dx) {
			int wy = (groundY - 13) + dx * dx / 2;
			if (wy < groundY - 3) {
				setPx(buf, fx - dx, wy, WATER_BRIGHT, &panel);
				setPx(buf, fx + dx, wy, WATER_BRIGHT, &panel);
			}
		}

		// 3) 중앙: 복구된 대왕궁 (cx = 54, 폭 30px)
		const int px = 54;
		fillRect(buf, px - 15, groundY - 12, px + 15, groundY, PAL_WALL, &panel);
		fillRect(buf, px - 15, groundY - 2, px + 15, groundY, PAL_SHADE, &panel);
		// 외곽 쌍둥이 탑
		for (int tx : { px - 13, px + 13 }) {
			fillRect(buf, tx - 2, groundY - 19, tx + 3, groundY, PAL_WALL, &panel);
			drawTriangle(buf, tx, groundY - 25, groundY - 19, 3, PAL_ROOF, &panel);
			drawLine(buf, tx, groundY - 28, tx, groundY - 25, PAL_GOLD, &panel);
			fillRect(buf, tx + 1, groundY - 28, tx + 4, groundY - 26, PAL_BANNER, &panel);
		}
		// 중앙 대형 돔 & 황금 깃발
		fillRect(buf, px - 8, groundY - 18, px + 8, groundY, PAL_WALL, &panel);
		drawCircle(buf, px, groundY - 19, 6, PAL_ROOF, &panel);
		fillRect(buf, px - 7, groundY - 19, px + 7, groundY - 12, PAL_WALL, &panel);
		fillRect(buf, px - 6, groundY - 20, px + 6, groundY - 18, PAL_GOLD, &panel);
		drawLine(buf, px, groundY - 30, px, groundY - 25, PAL_GOLD, &panel);
		fillRect(buf, px + 1, groundY - 30, px + 5, groundY - 27, PAL_BANNER, &panel);
		// 정문 아치 & 창문
		drawCircle(buf, px, groundY - 6, 3, PAL_GOLD, &panel);
		fillRect(buf, px - 3, groundY - 6, px + 4, groundY, PAL_GOLD, &panel);
		drawCircle(buf, px, groundY - 6, 2, PAL_GATE, &panel);
		fillRect(buf, px - 2, groundY - 6, px + 3, groundY, PAL_GATE, &panel);
		for (int wx = px - 10; wx <= px + 8; wx += 4) {
			if (std::abs(wx - px) <= 3) continue;
			fillRect(buf, wx, groundY - 9, wx + 2, groundY - 6, WIN_WARM, &panel);
		}

		// 4) 우중앙: 복구된 시계탑 (cx = 79)
		const int tx = 79;
		fillRect(buf, tx - 5, groundY - 6, tx + 5, groundY, TOWER_DARK, &panel);
		fillRect(buf, tx - 4, groundY - 20, tx + 4, groundY - 6, TOWER_WALL, &panel);
		drawTriangle(buf, tx, groundY - 27, groundY - 20, 5, TOWER_ROOF, &panel);
		drawLine(buf, tx, groundY - 30, tx, groundY - 27, CLOCK_RIM, &panel);
		drawCircle(buf, tx, groundY - 15, 3, CLOCK_RIM, &panel);
		drawCircle(buf, tx, groundY - 15, 2, CLOCK_FACE, &panel);
		setPx(buf, tx, groundY - 16, CLOCK_HAND, &panel);
		setPx(buf, tx + 1, groundY - 15, CLOCK_HAND, &panel);

		// 5) 우측: 다시 불이 켜진 소인국 작은 집들
		drawTinyHouse(buf, 89, groundY, 7, 5, ROOF_RED, &panel);
		drawTinyHouse(buf, 97, groundY, 7, 5, ROOF_BLUE, &panel);

		// 축하하는 소인들
		const int peopleX[] = { 27, 38, 43, 66, 72, 87 };
		for (int hx : peopleX) {
			setPx(buf, hx, groundY - 2, STAR_GOLD, &panel);
			setPx(buf, hx, groundY - 1, PAL_BANNER, &panel);
		}
	}
	else {
		// [게임 오버] 붉고 어두운 밤하늘 아래 재건이 멈춘 폐허와 꺼져가는 잔광
		drawSky(buf, SKY_DIS_TOP, SKY_DIS_MID, SKY_DIS_HOR, &panel);
		drawTwinklingStars(buf, OPENING_STARS, animFrame / 2, &panel);

		const int groundY = 47;
		// 어두운 연기 기둥
		drawCircle(buf, 54, 24, 10, SMOKE_DARK, &panel);
		drawCircle(buf, 45, 31, 7, SMOKE_DARK, &panel);
		drawCircle(buf, 63, 30, 7, SMOKE_LIGHT, &panel);

		// 그을린 지면 & 대형 크레이터
		fillRect(buf, panel.x0, groundY, panel.x1, panel.y1, RUIN_GROUND, &panel);
		drawCircle(buf, 54, 52, 16, CRATER_DARK, &panel);
		fillRect(buf, 36, groundY, 72, 50, RUIN_GROUND, &panel);
		drawCircle(buf, 54, 49, 12, CRATER_DARK, &panel);

		// 맥동하며 꺼져가는 잔광
		const Rgb ember = (animFrame % 6 < 3) ? CRATER_GLOW : METEOR_GLOW;
		drawCircle(buf, 54, 48, 4, ember, &panel);
		drawCircle(buf, 54, 48, 2, METEOR_TAIL, &panel);

		// 무너져 기울어진 시계탑 잔해 (좌측) & 성벽 잔해 (우측)
		fillRect(buf, 14, 38, 22, groundY, TOWER_DARK, &panel);
		drawLine(buf, 12, 39, 25, 35, TOWER_ROOF, &panel);
		drawCircle(buf, 18, 42, 2, CLOCK_RIM, &panel);

		fillRect(buf, 82, 39, 96, groundY, PAL_SHADE, &panel);
		drawLine(buf, 80, 39, 97, 42, PAL_ROOF, &panel);
		fillRect(buf, 27, 44, 34, groundY, DEBRIS, &panel);
		fillRect(buf, 73, 44, 79, groundY, DEBRIS, &panel);
	}

	drawRectBorder(buf, 1, 1, OPENING_PX_W - 1, OPENING_PX_H - 3, PANEL_LINE);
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
