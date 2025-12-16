#include "Header.h"
void start_window()
{
	Input_data data;
	Input_data filename;
	RhymeSettings settings; //настройки вывода
	bool flag_out = true;
	Validator validator;
	bool validator_flag = false;
	while (flag_out) {
		
		system("cls");
		std::cout << "=======================================================================================================================" << "\n";
		std::cout << "Добро пожаловать в программу сбора статистики о рифмующихся словах в тексте!" << "\n";
		std::cout << "=======================================================================================================================" << "\n";
		std::cout << "\n!!!ВНИМАНИЕ!!! Анализируемые файлы должны быть сохранены в кодировке ANSI! !!!ВНИМАНИЕ!!!\n" << "\n";
		std::cout << "=======================================================================================================================" << "\n";
		std::cout << "Выберите действие: \n";
		std::cout << "=======================================================================================================================" << "\n";
		std::cout << "\t 1 - открыть файл \n\t 2 - переключить валидатор. Работает с файлом test_text.txt. Текущее состояние: " << validator_flag << "\n";
		std::cout << "\t 3 - настройка вывода рифм \n\t 4- завершить работу\n";
		std::cout << "=======================================================================================================================" << "\n\n";

		do
		{
			data = input_data_reader(false, false);																		//читаем следующий шаг
			if (!data.Esc_controller and data.result.size() == 1) {
				switch (data.result.c_str()[0])
				{
				case '1':
					filename = name_of_file();
					if (!filename.Esc_controller) {
						fs::create_directory("TRPO_Records/" + filename.result);
						std::vector <word*> Text;
						read_file(filename.result, Text); 					//запускаем функцию чтения файла
						if (validator_flag){								//валидатор POS
							validator.validate(Text, "TRPO_test_corpus/test_gold.txt");
							validator.printReport();

							data = input_data_reader(false, false);
						}
						if (Text.size()) {
							find_Rhyming_Pairs(Text);
							display_Rhymes(Text, filename.result, settings);
						}
						if(validator_flag){
							validator.validate(Text, "TRPO_test_corpus/test_gold.txt");
							validator.validateRhymes(Text, "TRPO_test_corpus/test_rhymes_gold.txt", settings);
							validator.printOverallReport();
						}
					}
					filename.Esc_controller = true;
					break;
				case '2':
					validator_flag = !validator_flag;
					filename.Esc_controller = true;
					break;
				case '3':
					rhyme_output_settings(settings);  // Передаём настройки в окно конфигурации
					filename.Esc_controller = true;
					break;
				case '4':
					flag_out = false;
					exit(0);
					break;
				}
			}
		} while (!filename.Esc_controller);
	}
}