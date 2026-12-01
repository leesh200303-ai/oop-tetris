#pragma once

#include <array>

#include "Util.h"
#include "BlockType.h"
#include "Block.h"
#include "Colors.h"
#include "CutScene.h"

using std::array;


// 화면 출력 및 연출 담당
class DisplayManager
{
private:
	static inline constexpr int ROW = Util::MAXBOARDROW;
	static inline constexpr int COL = Util::MAXBOARDCOL;
	const int WIDTH = 2;
	int ab_x = Util::getDisplayX();
	int ab_y = Util::getDisplayY();
	static constexpr int previewWidth = 12;
	int halfBlockWidth = 1; // 콘솔에서 '▀' 1글자가 차지하는 실제 칸 수 (1 또는 2)
	void showPreviewFrame(int x, const wchar_t* title);
	int detectHalfBlockWidth();
public:
	DisplayManager();
	void gotoxy(int x, int y);
	void gotoxyFromRC(int row, int col);
	void showLogo();
	void showOpeningCutScene();
	int showKeys();
	void showBlock(Block& block);
	void showGameBoard();
	void showLayout(int stage = 1, int revealedRows = 0);
	void showHUD(int level, int score, int lines);
	void showHold(const Block& block);
	void showNext(const Block& block);
	void showGhost(const Block& block);
	void showStageArt(int stage = 1, int starFrame = 0, int revealedRows = 0);
	void updateStageArt(int stage, int starFrame, int revealedRows = -1);
	void showControls();
	void showGameStat(const int level, const int score, const int lines);
	void setTextColor(Colors color);
	void resetab_xy();
	void showNextBlockContainer(BlockType type, int level);
	void eraseBlock(Block& block);
	void showCells(const array<array<CellPtr, Util::MAXBOARDCOL>, Util::MAXBOARDROW>& cellList);
	void drawCell(int color);
	void drawCell(Colors color);
};
