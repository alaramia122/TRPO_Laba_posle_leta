#include "Header.h"

#include <Windows.h>

void start() {																									//настройка консоли
	SetConsoleCP(1251);
	SetConsoleOutputCP(1251);
	setlocale(LC_ALL, "ru");
	system("color F0");

	fs::create_directory("TRPO_Records"); // создание директории хранения директорий с итоговыми файлами
}

int main() {
	start();
	start_window();
}