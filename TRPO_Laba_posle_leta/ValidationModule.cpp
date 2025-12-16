// ValidationModule.cpp
#include "Header.h"



void Validator::validate(const std::vector<word*>&Text, const std::string & gold_filename) {
    std::cout << "\n[ВАЛИДАЦИЯ] Запуск проверки качества POS-теггера...\n";

    stats.clear();
    gold_standard.clear();

    std::ifstream gold_file(gold_filename);
    if (!gold_file.is_open()) {
        std::cerr << "[ОШИБКА] Не удалось открыть файл: " << gold_filename << "\n";
        return;
    }

    std::string line;
    int line_num = 0;

    while (std::getline(gold_file, line)) {
        line_num++;
        if (line.empty() || line[0] == '#') continue;

        // Ищем слеш
        size_t slash_pos = line.find('/');
        if (slash_pos == std::string::npos) {
            std::cerr << "[ПРЕДУПРЕЖДЕНИЕ] Нет слеша в строке " << line_num << ": " << line << "\n";
            continue;
        }

        std::string word = line.substr(0, slash_pos);
        std::string pos = line.substr(slash_pos + 1);

        // Приводим слово к нижнему регистру — как в твоём POS
        std::string word_lower = word;
        std::transform(word_lower.begin(), word_lower.end(), word_lower.begin(), ::tolower);

        gold_standard[word_lower] = pos;
        stats[pos].total_in_gold++;
    }
    gold_file.close();

    std::cout << "[ОК] Загружен эталон: " << gold_standard.size() << " слов\n";

    // Сравниваем с результатами теггера
    for (size_t i = 0; i < Text.size(); ++i) {
        const word* w = Text[i];
        const std::string& word_lower = w->name_word;
        const std::string& predicted = w->part_of_speech;

        auto it = gold_standard.find(word_lower);
        if (it != gold_standard.end()) {
            const std::string& correct = it->second;
            if (predicted == correct) {
                stats[correct].correctly_found++;
            }
            else {
                stats[predicted].wrongly_assigned++;
            }
        }
    }

    std::cout << "[ГОТОВО] Валидация завершена.\n";
}

void Validator::printReport() const {
    std::cout << "\n";
    std::cout << "============================================================\n";
    std::cout << "           РЕЗУЛЬТАТЫ РАБОТЫ POS-ТЕГГЕРА               \n";
    std::cout << "============================================================\n";
    std::cout << " Часть речи     | Точность | Полнота  | F1-мера  | В эталоне\n";
    std::cout << "----------------+----------+----------+----------+----------\n";

    int total_correct = 0;
    int total_gold = 0;

    for (std::unordered_map<std::string, Stats>::const_iterator it = stats.begin(); it != stats.end(); ++it) {
        const std::string& pos = it->first;
        const Stats& s = it->second;

        total_correct += s.correctly_found;
        total_gold += s.total_in_gold;

        std::cout << " " << std::left << std::setw(14) << pos
            << " | " << std::right << std::fixed << std::setprecision(1) << std::setw(7) << s.precision() << "%"
            << " | " << std::setw(7) << s.recall() << "%"
            << " | " << std::setw(7) << s.f1() << "%"
            << " | " << std::setw(8) << s.total_in_gold << "\n";
    }

    std::cout << "----------------+----------+----------+----------+----------\n";
    if (total_gold > 0) {
        double acc = 100.0 * total_correct / total_gold;
        std::cout << "           ОБЩАЯ ТОЧНОСТЬ: " << std::fixed << std::setprecision(2) << acc << "% ("
            << total_correct << "/" << total_gold << ")\n\n";
    }
}

void Validator::validateRhymes(const std::vector<word*>& text, const std::string& gold_rhymes_file, const RhymeSettings& settings)
{
    // Очищаем статистику
    for (int i = 0; i < 4; ++i) {
        rhyme_stats[i] = RhymeStats{};
        found_rhyme_pairs[i].clear();
    }
    gold_rhyme_pairs.clear();

    // === Читаем эталонные рифмы ===
    std::ifstream gold(gold_rhymes_file);
    if (!gold.is_open()) {
        std::cerr << "[ОШИБКА] Не найден файл эталона рифм: " << gold_rhymes_file << "\n";
        return;
    }

    std::string line;
    while (std::getline(gold, line))
    {
        if (line.empty() || line[0] == '#') continue;

        size_t delim = line.find(" - ");
        if (delim == std::string::npos) continue;

        std::string w1 = line.substr(0, delim);
        std::string w2 = line.substr(delim + 3);

        // Приводим к нижнему регистру
        std::transform(w1.begin(), w1.end(), w1.begin(), ::tolower);
        std::transform(w2.begin(), w2.end(), w2.begin(), ::tolower);

        if (w1 > w2) std::swap(w1, w2);
        gold_rhyme_pairs.emplace(w1, w2);
        rhyme_stats[0].total_gold++;
    }
    gold.close();

    // === Собираем найденные рифмы ===
    for (word* w1 : text)
    {
        if (w1->part_of_speech != "существительное") continue;
        std::string s1 = w1->name_word;
        std::transform(s1.begin(), s1.end(), s1.begin(), ::tolower);

        for (const word::RhymePair& r : w1->rhymes)
        {
            std::string s2 = r.partner->name_word;
            std::transform(s2.begin(), s2.end(), s2.begin(), ::tolower);

            if (s1 > s2) std::swap(s1, s2);
            std::pair<std::string, std::string> pair = { s1, s2 };

            int level = r.confidence;
            if ((r.confidence == 1 and settings.show_level1) or
                (r.confidence == 2 and settings.show_level2) or
                (r.confidence == 3 and settings.show_level3))
            {
                found_rhyme_pairs[0].insert(pair);
                found_rhyme_pairs[level].insert(pair);
            }

            if (gold_rhyme_pairs.count(pair))
            {
                rhyme_stats[0].true_positive++;
                rhyme_stats[level].true_positive++;
            }
            else
            {
                rhyme_stats[0].false_positive++;
                rhyme_stats[level].false_positive++;
            }
        }
    }

    // false_negative
    for (const auto& p : gold_rhyme_pairs)
    {
        if (found_rhyme_pairs[0].count(p) == 0)
        {
            rhyme_stats[0].false_negative++;
        }
    }
}

void Validator::printRhymeReport() const
{
    std::cout << "\n";
    std::cout << "==================================================================================\n";
    std::cout << "                    ВАЛИДАЦИЯ ПОИСКА РИФМ\n";
    std::cout << "==================================================================================\n";

    const std::vector <std::string> names = { "ВСЕ РИФМЫ", "ТОЧНЫЕ (уровень 1)", "СИЛЬНЫЕ (уровень 2)", "СЛАБЫЕ (уровень 3)" };

    for (int i = 0; i < 4; ++i)
    {
        if (i > 0 && rhyme_stats[i].total_found() == 0 && rhyme_stats[i].total_gold == 0) continue;

        std::cout << names[i] << ":\n";
        std::cout << "   Точность (Precision):  " << std::fixed << std::setprecision(1) << rhyme_stats[i].precision() << "%\n";
        std::cout << "   Полнота (Recall):      " << rhyme_stats[i].recall() << "%\n";
        std::cout << "   F1-мера:               " << rhyme_stats[i].f1() << "%\n";
        std::cout << "   Найдено: " << rhyme_stats[i].total_found()
            << " | В эталоне: " << rhyme_stats[i].total_gold << "\n\n";
    }
}

void Validator::printOverallReport() const
{
    system("cls");
    system("color F0");

    std::cout << "==================================================================================\n";
    std::cout << "                     ОБЩАЯ РЕЗУЛЬТАТИВНОСТЬ ПРОГРАММЫ\n";
    std::cout << "==================================================================================\n\n";

    std::cout << "1. РАБОТА POS-ТЕГГЕРА (определение существительных)\n";
    printReport();  // уже есть

    std::cout << "\n";
    std::cout << "2. РАБОТА МОДУЛЯ ПОИСКА РИФМ\n";
    printRhymeReport();

    std::cout << "\n";
    std::cout << "3. СВОДКА\n";
    std::cout << "   • Программа успешно обработала текст\n";
    std::cout << "   • Найдено рифм: " << rhyme_stats[0].total_found() << "\n";
    std::cout << "   • Из них точных: " << rhyme_stats[1].true_positive << "\n";
    std::cout << "   • Общая F1 по рифмам: " << std::fixed << std::setprecision(1) << rhyme_stats[0].f1() << "%\n";
    std::cout << "   • Программа готова к использованию\n";

    std::cout << "\nНажмите любую клавишу...\n";
    _getch();
}

void Validator::saveErrorsToFile(const std::vector<word*>& Text, const std::string& filename) const {
    std::ofstream out("TRPO_Records/" + filename + "_errors.txt");
    if (!out) return;

    out << "Ошибки POS-теггера\n\n";
    int errors = 0;
    for (const word* w : Text) {
        auto it = gold_standard.find(w->name_word);
        if (it != gold_standard.end() && w->part_of_speech != it->second) {
            out << w->name_word << " → " << w->part_of_speech << " (правильно: " << it->second << ")\n";
            errors++;
        }
    }
    out << "\nВсего ошибок: " << errors << "\n";
    out.close();
}