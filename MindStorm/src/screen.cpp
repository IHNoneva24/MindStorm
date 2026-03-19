#include "screen.h"
#include "screens.h"


int screenW;
int screenH;

void InitScreens(int width, int height) {
	screenW = width;
	screenH = height;
}

void updateScreen(Screen& currentScreen) {
	switch (currentScreen) {
	case STARTGAME: DrawStartGame(currentScreen); break;
	case MAINMENU:  DrawMainMenu(currentScreen);  break;
	case GAME:      DrawGame(currentScreen);      break;
	case LOGIN:     DrawLogin(currentScreen);     break;
	case REGISTER:  DrawRegister(currentScreen);  break;
	case CLASSROOM: DrawClassroom(currentScreen); break;
	case RULES:		DrawRules(currentScreen);     break;
	case KINGDOM:   DrawKingdom(currentScreen);     break;
	}
}
