#include "Header.h"

// Окно настройки вывода рифм
// Принимает структуру настроек по ссылке и позволяет переключать уровни
// Запрещает отключение всех трёх уровней одновременно
void rhyme_output_settings(RhymeSettings& settings)
{
    bool flag_out = true;       // Флаг продолжения работы окна
    Input_data data;            // Структура для чтения ввода пользователя

    while (flag_out)
    {
        system("cls");  // Очищаем экран для свежего отображения
        std::cout << "=======================================================================================================================" << "\n";
        std::cout << "НАСТРОЙКА ФОРМАТА ВЫВОДА РИФМ" << "\n";
        std::cout << "=======================================================================================================================" << "\n";
        std::cout << "Текущие настройки вывода рифм:\n\n";
        std::cout << "\t1 - Точные рифмы (уровень 1):   " << (settings.show_level1 ? "ВКЛ" : "ВЫКЛ") << "\n";
        std::cout << "\t2 - Сильные рифмы (уровень 2):  " << (settings.show_level2 ? "ВКЛ" : "ВЫКЛ") << "\n";
        std::cout << "\t3 - Слабые рифмы (уровень 3):   " << (settings.show_level3 ? "ВКЛ" : "ВЫКЛ") << "\n";
        std::cout << "=======================================================================================================================" << "\n";
        std::cout << "Нажмите 1-3 для переключения соответствующего уровня, Enter — выход в главное меню\n\n";

        data = input_data_reader(false, false);  // Читаем один символ

        if (data.Enter_controller) {               // Пользователь нажал Enter — выходим
            flag_out = false;
            continue;
        }

        if (data.result.size() == 1) {
            char choice = data.result[0];

            switch (choice)
            {
            case '1':
            {
                bool new_state = !settings.show_level1;  // Предполагаемое новое состояние
                // Проверяем, не станет ли после переключения все уровни выключены
                if (new_state or settings.show_level2 or settings.show_level3) {
                    settings.show_level1 = new_state;
                }
                else {
                    std::cout << "\nНельзя отключить ВСЕ уровни рифм одновременно!\n";
                    std::cout << "Нажмите любую клавишу для продолжения...";
                    _getch();
                }
                break;
            }
            case '2':
            {
                bool new_state = !settings.show_level2;
                if (new_state or settings.show_level1 or settings.show_level3) {
                    settings.show_level2 = new_state;
                }
                else {
                    std::cout << "\nНельзя отключить ВСЕ уровни рифм одновременно!\n";
                    std::cout << "Нажмите любую клавишу для продолжения...";
                    _getch();
                }
                break;
            }
            case '3':
            {
                bool new_state = !settings.show_level3;
                if (new_state or settings.show_level1 or settings.show_level2) {
                    settings.show_level3 = new_state;
                }
                else {
                    std::cout << "\nНельзя отключить ВСЕ уровни рифм одновременно!\n";
                    std::cout << "Нажмите любую клавишу для продолжения...";
                    _getch();
                }
                break;
            }
            default:
                break;  // Неверный ввод — просто игнорируем
            }
        }
    }
}