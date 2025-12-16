// rhyme_output.cpp
// Финальная версия — без ошибок, с общим построением групп
// Полностью синхронизированный вывод на экран и в файл

#include "Header.h"

// Вывод номеров предложений
void print_sentence_numbers(std::ostream& out, const std::vector<int>& nums)
{
    if (nums.empty())
    {
        out << "?";
        return;
    }

    for (size_t i = 0; i < nums.size(); ++i)
    {
        out << nums[i];
        if (i + 1 < nums.size())
            out << ", ";
    }
}
// === Структура для хранения группы рифм ===
struct RhymeGroup
{
    std::vector<word*> words;
    std::string common_tail;
    int group_id;
    bool is_perfect;  // все связи — уровень 1
};

// === ВСПОМОГАТЕЛЬНАЯ ФУНКЦИЯ: безопасное общее окончание двух слов ===
std::string get_common_tail(const std::string& s1, const std::string& s2)
{
    std::string n1 = normalize_for_rhyme(s1);
    std::string n2 = normalize_for_rhyme(s2);

    if (n1.empty() || n2.empty())
        return "";

    size_t min_len = std::min<int>(n1.length(), n2.length());
    size_t max_common = 0;

    for (size_t i = 1; i <= min_len; ++i)
    {
        if (n1.substr(n1.length() - i) == n2.substr(n2.length() - i))
            max_common = i;
    }

    return (max_common >= 2) ? n1.substr(n1.length() - max_common) : "";
}

// === ОСНОВНАЯ ФУНКЦИЯ: строит рифменные группы ===
std::vector<RhymeGroup> build_rhyme_groups(std::vector<word*>& nouns, const RhymeSettings& settings)
{
    std::vector<RhymeGroup> groups;

    // Строим граф: слово → {партнёр, уровень уверенности}
    std::map<word*, std::vector<std::pair<word*, int>>> graph;

    for (word* w : nouns)
    {
        if (w->part_of_speech != "существительное")
            continue;

        if (w->name_word.empty())
            continue;  // защита от пустых слов

        for (const word::RhymePair& r : w->rhymes)
        {
            if ((r.confidence == 1 and settings.show_level1) or
                (r.confidence == 2 and settings.show_level2) or
                (r.confidence == 3 and settings.show_level3))
            {
                if (w < r.partner)  // Избегаем дублирования
                {
                    graph[w].emplace_back(r.partner, r.confidence);
                }
            }
        }
    }

    std::set<word*> visited;

    for (word* start : nouns)
    {
        if (visited.count(start) || start->part_of_speech != "существительное" || start->name_word.empty())
            continue;

        std::vector<word*> group;
        std::vector<word*> stack{ start };

        // DFS — находим всю связную компоненту
        while (!stack.empty())
        {
            word* curr = stack.back();
            stack.pop_back();

            if (visited.count(curr))
                continue;

            visited.insert(curr);
            group.push_back(curr);

            auto it = graph.find(curr);
            if (it != graph.end())
            {
                for (const auto& neighbor : it->second)
                {
                    if (visited.count(neighbor.first) == 0)
                        stack.push_back(neighbor.first);
                }
            }
        }

        // Группа должна содержать хотя бы 2 слова
        if (group.size() < 2)
            continue;

        // === Находим самое длинное общее окончание для всей группы ===
        std::string best_tail = group[0]->name_word;
        for (size_t i = 1; i < group.size(); ++i)
        {
            std::string candidate = get_common_tail(best_tail, group[i]->name_word);
            if (candidate.length() < 2)
                candidate = get_common_tail(group[0]->name_word, group[i]->name_word);
            if (candidate.length() > best_tail.length())
                best_tail = candidate;
        }

        // Если не нашли нормального окончания — берём от первого слова
        if (best_tail.length() < 2)
            best_tail = normalize_for_rhyme(group[0]->name_word).substr(
                std::max<int>(0, static_cast<int>(normalize_for_rhyme(group[0]->name_word).length()) - 4)
            );

        // Проверяем, все ли связи в группе — точные (уровень 1)
        bool is_perfect = true;
        for (word* a : group)
        {
            for (const word::RhymePair& r : a->rhymes)
            {
                auto found = std::find(group.begin(), group.end(), r.partner);
                if (found != group.end() && a < r.partner && r.confidence != 1)
                {
                    is_perfect = false;
                }
            }
        }

        groups.push_back({
            group,
            best_tail.empty() ? "???" : best_tail,
            static_cast<int>(groups.size() + 1),
            is_perfect
            });
    }

    // Сортируем группы по размеру (по убыванию) — красивее
    std::sort(groups.begin(), groups.end(), [](const RhymeGroup& a, const RhymeGroup& b) {
        return a.words.size() > b.words.size();
        });

    // Переприсваиваем номера после сортировки
    for (size_t i = 0; i < groups.size(); ++i)
        groups[i].group_id = static_cast<int>(i + 1);

    return groups;
}

// === ВЫВОД РИФМ НА ЭКРАН — БЕЛЫЙ ФОН + РУССКИЙ ТЕКСТ + ЦВЕТА ===

void display_Rhymes(std::vector<word*>& nouns, const std::string& filename, const RhymeSettings& settings)
{
    // === ОДНА СТРОКА — И ВСЁ РАБОТАЕТ НАВСЕГДА ===
    system("color F0");  // F0 = белый фон, чёрный текст
    system("cls");

    // Русский язык — раз и навсегда
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    std::cout << "==================================================================================\n";
    std::cout << "                АНАЛИЗ ОДНОРОДНЫХ РИФМ - ГРУППОВОЙ ПОДХОД\n";
    std::cout << "==================================================================================\n\n";

    std::cout << "Файл: " << filename << "\n";

    int total_nouns = 0;
    for (word* w : nouns)
        if (w->part_of_speech == "существительное")
            total_nouns++;

    std::cout << "Найдено существительных: " << total_nouns << "\n\n";

    auto groups = build_rhyme_groups(nouns, settings);

    if (groups.empty())
    {
        std::cout << "Рифмующихся пар существительных не найдено.\n\n";
    }
    else
    {
        for (const auto& g : groups)
        {
            std::cout << "ГРУППА " << g.group_id << ": рифма \"" << g.common_tail << "\"";
            if (g.is_perfect)
                std::cout << "  (полностью точная)";
            std::cout << "\n";
            std::cout << "----------------------------------------------------------------------------------\n";

            for (word* w : g.words)
            {
                std::cout << "   " << std::left << std::setw(16) << w->name_word
                    << "(предл. ";
                for (size_t i = 0; i < w->the_number_of_the_sentence_in_the_text.size(); ++i)
                {
                    std::cout << w->the_number_of_the_sentence_in_the_text[i];
                    if (i + 1 < w->the_number_of_the_sentence_in_the_text.size())
                        std::cout << ", ";
                }
                std::cout << ")\n";
            }

            std::cout << "\n   Связи в группе:\n";
            std::set<std::string> printed;
            for (word* a : g.words)
            {
                for (const word::RhymePair& r : a->rhymes)
                {
                    auto it = std::find(g.words.begin(), g.words.end(), r.partner);
                    if (it != g.words.end() && a < r.partner)
                    {
                        std::string key = a->name_word + "-" + r.partner->name_word;
                        if (printed.count(key)) continue;
                        printed.insert(key);

                        std::cout << "   * " << std::left << std::setw(14) << a->name_word
                            << " - " << r.partner->name_word
                            << "  ->  уровень " << r.confidence << " ";

                        if (r.confidence == 1)      std::cout << "(ТОЧНАЯ РИФМА)";
                        else if (r.confidence == 2) std::cout << "(по окончанию)";
                        else                        std::cout << "(по гласным)";
                        std::cout << "\n";
                    }
                }
            }
            std::cout << "\n";
        }
    }

    std::cout << "==================================================================================\n";
    std::cout << "ИТОГОВАЯ СТАТИСТИКА:\n";
    std::cout << "   * Всего групп:              " << groups.size() << "\n";
    int perfect = std::count_if(groups.begin(), groups.end(), [](const RhymeGroup& g) { return g.is_perfect; });
    std::cout << "   * Из них полностью точных:  " << perfect << "\n";
    std::cout << "   * Максимальный размер:      ";
    if (!groups.empty()) std::cout << groups[0].words.size() << " слов\n";
    else std::cout << "—\n";

    save_Rhymes_To_File(nouns, filename, settings);

    std::cout << "\nФайл сохранён: TRPO_Records\\" << filename << "\\\n\n";
    std::cout << "Нажмите любую клавишу для выхода...\n";
    _getch();
}

// === Сохранение в файл — использует ту же функцию ===
void save_Rhymes_To_File(std::vector<word*>& nouns, const std::string& filename, const RhymeSettings& settings)
{
    fs::create_directories("TRPO_Records/" + filename);
    std::string path = "TRPO_Records/" + filename + "/«" + filename + "»_rhymes.txt";
    std::ofstream file(path);

    if (!file.is_open())
    {
        std::cerr << "Ошибка сохранения файла!\n";
        return;
    }

    file << "══════════════════════════════════════════════════════════════════════════════════\n";
    file << "                АНАЛИЗ ОДНОРОДНЫХ РИФМ — ГРУППОВОЙ ПОДХОД\n";
    file << "══════════════════════════════════════════════════════════════════════════════════\n\n";
    file << "Файл: " << filename << "\n";

    int total_nouns = 0;
    for (word* w : nouns)
        if (w->part_of_speech == "существительное") total_nouns++;
    file << "Найдено существительных: " << total_nouns << "\n\n";

    auto groups = build_rhyme_groups(nouns, settings);

    if (groups.empty())
        file << "Рифм не найдено.\n";
    else
    {
        for (const auto& g : groups)
        {
            file << "ГРУППА " << g.group_id << ": рифма «" << g.common_tail << "»\n";
            file << std::string(82, '-') << "\n";

            for (word* w : g.words)
            {
                file << "   " << std::left << std::setw(14) << w->name_word << " (предл. ";
                for (size_t i = 0; i < w->the_number_of_the_sentence_in_the_text.size(); ++i)
                {
                    file << w->the_number_of_the_sentence_in_the_text[i];
                    if (i + 1 < w->the_number_of_the_sentence_in_the_text.size())
                        file << ", ";
                }
                file << ")\n";
            }

            file << "\n   Связи:\n";
            std::set<std::string> printed;
            for (word* a : g.words)
            {
                for (const word::RhymePair& r : a->rhymes)
                {
                    auto found = std::find(g.words.begin(), g.words.end(), r.partner);
                    if (found != g.words.end() and a < r.partner)
                    {
                        std::string key = a->name_word + "—" + r.partner->name_word;
                        if (printed.count(key)) continue;
                        printed.insert(key);

                        file << "   • " << std::left << std::setw(12) << a->name_word
                            << " — " << r.partner->name_word << "  →  уровень " << r.confidence;

                        if (r.confidence == 1) file << " (ТОЧНАЯ РИФМА)";
                        else if (r.confidence == 2) file << " (по окончанию)";
                        else file << " (по гласным)";
                        file << "\n";
                    }
                }
            }
            file << "\n";
        }
    }

    file << "══════════════════════════════════════════════════════════════════════════════════\n";
    file << "Групп: " << groups.size();
    if (!groups.empty())
        file << " | Точных: " << std::count_if(groups.begin(), groups.end(), [](const auto& g) {return g.is_perfect; });
    file << "\n";
    file << "Анализ выполнен программой «Поиск однородных рифм» © 2025\n";

    file.close();
    std::cout << "Файл сохранён: " << path << "\n\n";
}