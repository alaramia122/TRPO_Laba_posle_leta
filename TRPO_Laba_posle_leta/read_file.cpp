#include "Header.h"

POSData loadPOSData(const std::string& directoryPath) {
    POSData data;  // Создаём пустую структуру для заполнения

    /*
        Шаг 1: Первый проход — собор статистики и заполнение структуры
        Нам нужно знать, сколько разных частей речи используют каждое окончание/слово.
        Это нужно для расчёта веса уникальности (IDF-подход).
    */
    std::unordered_map<std::string, int> morph_frequency;  // морфема → сколько частей речи её содержат

    /*
        Проходим по всем .txt файлам в папке pos_data/
        Каждый файл — это одна часть речи (например, существительное.txt, глагол.txt)
    */
    for (fs::directory_iterator it(directoryPath); it != fs::directory_iterator(); ++it) {
        // Проверяем, что это обычный файл и с расширением .txt
        if (it->is_regular_file() and it->path().extension() == ".txt") {
            std::ifstream file(it->path());
            if (!file.is_open()) {      //Если не удалось открыть файл
                std::cerr << "Ошибка: не удалось открыть файл " << it->path() << std::endl;
                continue;  // Переходим к следующему файлу
            }

            // Имя файла без расширения — это название части речи
            std::string pos = it->path().stem().string(); // тут часть речи хранится
            std::string line;                             // а тут сама морфема

            // Читаем файл построчно
            while (std::getline(file, line)) {
                if (line.empty()) continue;  // Пропускаем пустые строки

                // Приводим к нижнему регистру
                std::transform(line.begin(), line.end(), line.begin(), ::tolower);

                // Увеличиваем счётчик: эта морфема встречается ещё в одной части речи. 
                morph_frequency[line]++;                    //Тут происходит проверка наличия этой морфемы в списке, добавление в список в случае отсутствия в нем и увеличение значения счетчика

                // Временно сохраняем морфему с весом 1.0 (потом пересчитаем)

                if (data.exact_pos.count(pos)) {
                    // Это служебная часть речи — идёт в exact_words
                    data.exact_words[pos].emplace(line, 1.0f);
                }
                else {
                    // Это изменяемая часть речи — идёт в endings
                    data.endings[pos].emplace(line, 1.0f);
                }
            }
            file.close();
        }
    }

    /*
        Шаг 2: Пересчитываем веса всех морфем:
        Формула веса морфемы:
            вес = длина_морфемы × (общее_количество_частей_речи / сколько_частей_речи_содержат_эту_морфему)
        
        Пример:
            Окончание "ость" есть только у существительных → встречается в 1 части речи
            → вес = 4 × (8 / 1) = 32.0 — очень высокий вес!
            
            Окончание "а" есть у существительных, прилагательных, глаголов → встречается в 3 частях речи
            → вес = 1 × (8 / 3) ≈ 2.67 — низкий вес
        
        Чем уникальнее окончание — тем больше доверия к нему.
    */
    const int total_pos_count = data.exact_words.size() + data.endings.size();  // количество частей речи в системе

    // ==================================================================
    // ПЕРЕСЧИТЫВАЕМ ВЕСА ДЛЯ ТОЧНЫХ СЛОВ (я, в, но, чтобы и т.д.)
    // ==================================================================
    for (std::unordered_map<std::string, std::unordered_set<MorphTag>>::iterator pos_it = data.exact_words.begin();
        pos_it != data.exact_words.end(); ++pos_it) {           // pos_it - элемент unordered_map, который конкретная часть речи

        std::string current_pos = pos_it->first;  // название этой части речи
        std::unordered_set<MorphTag> new_set;                    // сюда запишем с новыми весами

        // Проходим по каждому слову из этой части речи
        for (std::unordered_set<MorphTag>::const_iterator word_it = pos_it->second.begin();
            word_it != pos_it->second.end(); ++word_it) {

            const std::string& word = word_it->form;   // само слово, например "и"

            // Сколько всего частей речи содержат это слово? (должно быть 1, но на всякий случай)
            int how_many_pos_use_it = morph_frequency[word];

            // Считаем настоящий вес по формуле
            float real_weight = static_cast<float>(word.length()) *
                (total_pos_count * 1.0f / std::max<int>(1, how_many_pos_use_it));        // защита от деления на 0

            // Добавляем в новое множество уже с правильным весом
            new_set.emplace(word, real_weight);
        }

        // Заменяем старое множество на новое с правильными весами
        pos_it->second = std::move(new_set);
    }

    // ==================================================================
    // ПЕРЕСЧИТЫВАЕМ ВЕСА ДЛЯ ОКОНЧАНИЙ (ость, ение, ить, ать и т.д.)
    // ==================================================================
    for (std::unordered_map<std::string, std::unordered_set<MorphTag>>::iterator pos_it = data.endings.begin();
        pos_it != data.endings.end(); ++pos_it) {

        std::string current_pos = pos_it->first;  // название этой части речи
        std::unordered_set<MorphTag> old_set = pos_it->second;

        // Временный список: будем хранить {вес, окончание}, чтобы отсортировать
        std::vector<std::pair<float, std::string>> ranked_endings;

        // Перебираем все окончания этой части речи
        for (std::unordered_set<MorphTag>::const_iterator end_it = old_set.begin();
            end_it != old_set.end(); ++end_it) {

            const std::string& ending = end_it->form;  // например, "ость"

            // Находим, в скольких частях речи вообще встречается это окончание
            int how_many_pos_use_it = morph_frequency[ending];

            // Считаем настоящий вес
            float real_weight = static_cast<float>(ending.length()) *
                (total_pos_count * 1.0f / std::max<int>(1, how_many_pos_use_it));        // защита от деления на 0

            // Сохраняем в список для сортировки
            ranked_endings.emplace_back(real_weight, ending);
        }

        // Сортируем по убыванию веса: самые надёжные окончания — первыми!
        std::sort(ranked_endings.rbegin(), ranked_endings.rend());
        // Теперь ranked_endings[0] — самое ценное окончание

        // Очищаем старое множество
        pos_it->second.clear();

        // Заполняем новое множество уже с правильными весами и в правильном порядке
        for (size_t i = 0; i < ranked_endings.size(); ++i) {
            float weight = ranked_endings[i].first;
            const std::string& ending = ranked_endings[i].second;
            pos_it->second.emplace(ending, weight);
        }
    }

    return data;  // Возвращаем полностью готовую структуру
}



void read_file(std::string filename, std::vector <word*>& Text) {

    std::string dir_path = "pos_data";																							// Путь к директории с данными
    if (!fs::exists(dir_path)) {																								// Проверка существования директории
        std::cerr << "Директория " << dir_path << " не найдена!" << std::endl;
        return;
    }

    POSData posData = loadPOSData(dir_path);																						// Загружаем данные о частях речи

    std::ifstream file("TRPO_sourceFiles/" + filename);
    std::string filename_sentID = "TRPO_Records/" + filename + "/«" + filename + "»_with_sentID.txt";
    std::ofstream file_sentID(filename_sentID);
    file_sentID << "Файл-источник: " + filename << "\n";

    if (file.is_open()) {                                                                      // Если файл открылся
        int word_index = 0;
        int proposal_index = 1;
        std::string readed_string;
        std::vector<std::string> cutted_string;                                               // Строка, разбитая по пробелам
        std::vector<std::string> context;                                                     // Контекст (предыдущие части речи)
        std::string lower_word;                                                               // Хранение слова в нижнем регистре
        std::string clean_word;                                                               // Хранение слова в очищенном от знаков препинания виде
        std::string buf_clean_word;
        bool was_capitalized;                                                                 // Начинается ли слово с заглавной буквы

        bool flag4 = true;

        while (std::getline(file, readed_string)) {                                           // Чтение строки из файла
            if (!readed_string.size()) continue;                                                    //Пропускаем пустые строки

            cutted_string = Cutter_of_string(readed_string, ' ');                             // Разделение строки по пробелам
            for (const std::string& readed_word : cutted_string) {                                  //проходим по каждому слову в строке
                

                if (!readed_word.empty()) {                                                         //если слово не пустое
                    if (flag4) {
                    file_sentID << "\n[" << proposal_index << "]:";                                 //если это слово первое в предложении, выводим в файл для предложений индекс предложения
                    flag4 = false;
                    }
                    file_sentID << " " << readed_word;                                                  //выводим в файл для предложений само словоword_index += 1;                                                                    //увеличиваем счетчик слова
                    
                    was_capitalized = !readed_word.empty() and (readed_word[0] >= 'А' and readed_word[0] <= 'Я'); // Проверяем, начинается ли слово с заглавной буквы

                    lower_word = readed_word;                                                           // Приводим слово к нижнему регистру и записываем в новую переменную
                    std::transform(lower_word.begin(), lower_word.end(), lower_word.begin(), ::tolower);
                    
                    clean_word.clear();                                                                 //Очищаем переменную
                    
                    // 1. Удаление недопустимых символов (кроме '-' и '_' и символов - разделителей предложений)
                    /*
                    Посимвольно проверяем слово на наличие символов из черного списка( функция contains_only по метке 'с'). Ищет знаки препинания. Если символ прошел проверку, добавляется в переменную  clean_word
                    */
                    for (char c : lower_word) {
                        std::string char_str(1, c);
                        if (contains_only(char_str, 'с')) {
                            clean_word += c;
                        }
                    }

                    // 2. Удаление дефисов и подчеркиваний с краев
                    if (!clean_word.empty()) {
                        size_t start = clean_word.find_first_not_of("-_—");
                        if (start == std::string::npos) {
                            continue; // Пропустить слова из только '-' и '_'
                        }
                        size_t end = clean_word.find_last_not_of("-_—");
                        clean_word = clean_word.substr(start, end - start + 1);
                    }

                    // 3. Проверка на разделители предложений и очистка от них
                    if (!contains_only(clean_word, 'з')) {
                        proposal_index++;
                        flag4 = true;
                        context.clear();
                        buf_clean_word.clear();
                        for (char c : clean_word) {
                            std::string char_str(1, c);
                            if (contains_only(char_str, 'з')) {
                                buf_clean_word += c;
                            }
                        }
                        clean_word = buf_clean_word;
                        //continue;
                    }
                    
                    // 4. Пропуск пустых слов
                    if (clean_word.empty()) {
                        continue;
                    }

                    

                    // 5. Определение части речи слова

                    std::string pos = POS(clean_word, context, posData, was_capitalized);

                    // 6. Проверка, есть ли уже такое слово с такой же частью речи
                    bool found = false;
                    for (word* w : Text) {
                        if (w->name_word == clean_word and w->part_of_speech == pos) {
                            w->the_number_of_the_sentence_in_the_text.push_back(proposal_index);
                            w->context.push_back(context);
                            found = true;
                            break;
                        }
                    }

                    // Если слово с такой частью речи еще не встречалось, создаем новую запись
                    if (!found) {
                        Text.push_back(new word(clean_word, word_index, proposal_index, pos, context));
                    }

                    context.push_back(pos);                                                  // Обновляем контекст
                }
            }
        }

        file.close();
        file_sentID.close();
    }
    else {
        std::cerr << "Ошибка открытия файла" << std::endl;
    }
}