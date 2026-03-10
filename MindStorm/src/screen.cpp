#include "enum.h"
#include "screens.h"

void updateScreen(Screen cureentScreen) {
	switch (cureentScreen) {
		case MAINMENU: drawMainMenu(); break;
		case GAME: drawGame(); break;
		case LOGIN: drawLogin(); break;
		case REGISTER: drawRegister(); break;
		case CLASSROOM: drawClassroom(); break;
	}
};