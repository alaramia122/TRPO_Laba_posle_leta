#include "Header.h"
Input_data name_of_file() {
	Input_data data;
	while (true) {
        int curr = 1;
        std::vector <std::string> f_names = {}; // вектор для хранения имен файлов
        int file_count = 0; // счетчик файлов
        std::string path = "TRPO_sourceFiles";

        system("cls");
        std::cout << "=======================================================================================================================" << "\n";
        std::cout << "Вы находитесь в окне выбора файла." << "\n";
        std::cout << "Директория TRPO_sourceFiles с файлами для анализа должна находиться в ТОЙ ЖЕ ДИРЕКТОРИИ, что и программа." << "\n";
        std::cout << "=======================================================================================================================" << "\n";
        std::cout << "Выберите файл:" << "\n";
        std::cout << "=======================================================================================================================" << "\n";

        for (const auto& entry : fs::directory_iterator(path))
        {
            std::cout << curr << ". " << entry.path().filename().string() << "\n";
            f_names.push_back(entry.path().filename().string());
            file_count++;
            curr++;
        }
        std::cout << "=======================================================================================================================" << "\n";
        std::cout << "\n";
        data = input_data_reader(true);
        if (!data.Esc_controller) {
            if (data.result.size()) {
                if (contains_only(data.result, 'ц')) {
                    if (stoi(data.result) < f_names.size() + 1) {
                        data.result = f_names.at(stoi(data.result) - 1);
                        return data;
                    }
                }
            }
        }
        else return data;
	}
}