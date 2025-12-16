#include "Header.h"

namespace fs = std::filesystem;

/*
    loadContextRules — загружает правила из папки context_data/
    Вызывается автоматически из contextProbability()
*/

void loadContextRules(ContextRules& rules) {
    // Защита от повторной загрузки
    if (rules.loaded) {
        return;
    }

    const std::string dir = "context_data";

    // Если папки нет — создаём минимальные правила вручную
    if (!fs::exists(dir)) {
        std::cerr << "[ВНИМАНИЕ] Папка context_data не найдена! Используются встроенные правила.\n";

        rules.defaults["существительное"] = 0.40;
        rules.defaults["глагол"] = 0.25;
        rules.defaults["прилагательное"] = 0.15;
        rules.defaults["наречие"] = 0.10;
        rules.defaults["предлог"] = 0.05;
        rules.defaults["союз"] = 0.03;
        rules.defaults["частица"] = 0.02;
        rules.defaults["местоимение"] = 0.05;

        rules.bigrams["предлог+существительное"] = 0.92;
        rules.bigrams["прилагательное+существительное"] = 0.88;
        rules.bigrams["глагол+наречие"] = 0.75;

        rules.trigrams["прилагательное+существительное+глагол"] = 0.90;

        rules.loaded = true;
        return;
    }

    // === ЧИТАЕМ ФАЙЛЫ ТОЧНО ТАК ЖЕ, КАК В loadPOSData ===

    // 1. defaults.txt — одна часть речи + вероятность
    {
        std::ifstream file(dir + "/defaults.txt");
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                if (line.empty() || line[0] == '#') continue;

                std::stringstream ss(line);
                std::string pos;
                double prob;

                if (ss >> pos >> prob) {
                    rules.defaults[pos] = prob;
                }
            }
            file.close();
        }
    }

    // 2. bigrams.txt — предыдущая_часть + текущая_часть + вероятность
    {
        std::ifstream file(dir + "/bigrams.txt");
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                if (line.empty() || line[0] == '#') continue;

                std::stringstream ss(line);
                std::string prev_pos, curr_pos;
                double prob;

                if (ss >> prev_pos >> curr_pos >> prob) {
                    std::string key = prev_pos + "+" + curr_pos;
                    rules.bigrams[key] = prob;
                }
                
            }
            file.close();
        }
    }

    // 3. trigrams.txt — позапрошлая + предыдущая + текущая + вероятность
    {
        std::ifstream file(dir + "/trigrams.txt");
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                if (line.empty() || line[0] == '#') continue;

                std::stringstream ss(line);
                std::string pos1, pos2, pos3;
                double prob;

                if (ss >> pos1 >> pos2 >> pos3 >> prob) {
                    std::string key = pos1 + "+" + pos2 + "+" + pos3;
                    rules.trigrams[key] = prob;
                }
            }
            file.close();
        }
    }

    rules.loaded = true;
    std::cout << "[ОК] Контекстные правила загружены из context_data/\n";
}

/*
    contextProbability — возвращает вероятность части речи в контексте
    Автоматически вызывает loadContextRules() при первом использовании
*/

double contextProbability(const std::string& candidate_pos,
    const std::vector<std::string>& prev) {


    // Статическая переменная — живёт весь запуск программы
    static ContextRules global_rules;

    // Первый вызов — загружаем данные
    if (!global_rules.loaded) {
        loadContextRules(global_rules);
    }

    // 1. Триграмма: два слова назад + одно назад + кандидат
    if (prev.size() >= 2) {
        std::string key = prev[prev.size() - 2] + "+" + prev.back() + "+" + candidate_pos;
        std::unordered_map<std::string, double>::const_iterator it = global_rules.trigrams.find(key);
        if (it != global_rules.trigrams.end()) {
            return it->second;
        }
    }

    // 2. Биграмма: одно слово назад + кандидат
    if (!prev.empty()) {
        std::string key = prev.back() + "+" + candidate_pos;
        std::unordered_map<std::string, double>::const_iterator it = global_rules.bigrams.find(key);
        if (it != global_rules.bigrams.end()) {
            return it->second;
        }
    }

    // 3. Базовая вероятность
    std::unordered_map<std::string, double>::const_iterator it = global_rules.defaults.find(candidate_pos);
    if (it != global_rules.defaults.end()) {
        return it->second;
    }

    // 4. Минимальная вероятность — на всякий случай
    return 0.1;
}

std::string POS(const std::string& word,
    const std::vector<std::string>& context,
    const POSData& data,
    bool was_capitalized = false) {

    // ==================================================================
    // 1. Подготовка: создаём словарь для накопления очков доверия
    // ==================================================================
    // Ключ — название части речи, значение — общий счёт (чем выше — тем вероятнее)
    std::map<std::string, double> scores;

    // ==================================================================
    // 2. САМЫЙ СИЛЬНЫЙ СИГНАЛ: имя собственное
    // ==================================================================
    // Если слово начиналось с заглавной буквы (например, "Москва", "Пушкин", "Артур")
    // И это не первое слово в предложении (чтобы не путать с "Как", "Не", "Чтобы", стоящими первыми в прредложении)
    // → почти 100% существительное
    if (was_capitalized and !context.empty() and word.length() >= 3) {
        scores["существительное"] += 10000.0;  // практически гарантированная победа
        // Пример: "Сегодня Гавриил пошёл в институт" → "Гавриил" → существительное
    }

    // ==================================================================
    // 3. ТОЧНОЕ СОВПАДЕНИЕ: служебные слова (я, в, и, но, чтобы, если...)
    // ==================================================================
    // Эти слова почти всегда принадлежат одной части речи.
    // У них очень высокий вес в loadPOSData (из-за уникальности)
    for (std::unordered_map<std::string,
        std::unordered_set<MorphTag>>::const_iterator pos_it = data.exact_words.begin();
        pos_it != data.exact_words.end(); ++pos_it) {

        const std::string& current_pos = pos_it->first;  // название текущей части речи
        const std::unordered_set<MorphTag>& word_set = pos_it->second; // множество пар слово-вес

        // Перебираем все слова из этой части речи
        for (std::unordered_set<MorphTag>::const_iterator word_it = word_set.begin();
            word_it != word_set.end(); ++word_it) {         // word_it - пара слово-вес

            const std::string& known_word = word_it->form;   // слово
            float weight = word_it->weight;                   // вес

            if (known_word == word) {
                // Найдено точное совпадение!
                scores[current_pos] += weight*10;       //Десятка здесь из-за того что это полное совпадение. 
                                                        //Чтобы пересилить ситуацию, когда при дальнейших проверках будут морфемы совпадающие с союзом, например
                // Пример: слово "в" → сразу +12.0 к "предлог"
            }
        }
    }

    // ==================================================================
    // 4. АНАЛИЗ ПО ОКОНЧАНИЯМ — основной морфологический признак
    // ==================================================================
    // Окончания уже отсортированы по убыванию веса в loadPOSData
    // Берём только первое (самое надёжное) совпадение для каждой части речи
    for (std::unordered_map<std::string,
        std::unordered_set<MorphTag>>::const_iterator pos_it = data.endings.begin();
        pos_it != data.endings.end(); ++pos_it) {

        const std::string& current_pos = pos_it->first;  // название текущей части речи
        const std::unordered_set<MorphTag>& endings_set = pos_it->second;  // множество пар морфема-вес

        // Перебираем окончания по убыванию веса (благодаря сортировке в loadPOSData)
        for (std::unordered_set<MorphTag>::const_iterator end_it = endings_set.begin();
            end_it != endings_set.end(); ++end_it) {

            const std::string& ending = end_it->form;   // окончание
            float weight = end_it->weight;               // вес

            // Проверяем, заканчивается ли анализируемое слово на это окончание
            if (word.length() >= ending.length() and
                word.substr(word.length() - ending.length()) == ending) {

                // Да! Добавляем очки этой части речи
                scores[current_pos] += weight;

                // Выходим из цикла — больше не ищем другие окончания этой части речи
                // Потому что они уже отсортированы: первое — самое сильное
                break;
            }
        }
    }

    // ==================================================================
    // 5. КОНТЕКСТНЫЙ АНАЛИЗ
    // ==================================================================
    // Усиливаем веса частей речи в зависимости от предыдущих слов
    // Например: после "очень" → скорее наречие, после "в" → скорее существительное
    for (std::map<std::string, double>::iterator it = scores.begin(); it != scores.end(); ++it) {
        // Умножаем морфемный вес на контекстной вероятностью

        it->second = it->second * contextProbability(it->first, context);
        // Пример: "красивый" + контекст "очень" → прилагательное - коэффициент 1.8
    }

    // ==================================================================
    // 6. БОНУС ЗА ПЕРВОЕ СЛОВО В ПРЕДЛОЖЕНИИ
    // ==================================================================
    // Первое слово в предложении (context пуст) — чаще всего существительное или местоимение
    // Но не всегда (например, "Как"), поэтому не 10000, а мягкий бонус
    if (context.empty() and word.length() >= 4) {
        // Усиливаем существительные
        if (scores.find("существительное") != scores.end()) {
            scores["существительное"] *= 2.5;
        }
        // Усиливаем местоимения
        if (scores.find("местоимение") != scores.end()) {
            scores["местоимение"] *= 2.0;
        }
        // Пример: "Дом стоит у реки" → "Дом" получит бонус
    }

    // ==================================================================
    // 7. FALLBACK: если ни один сигнал не сработал
    // ==================================================================
    // Сделаем неоднозначные случаи существительными
    if (scores.empty()) {
        return "существительное";
    }

    // ==================================================================
    // 8. ВЫБОР ПОБЕДИТЕЛЯ: часть речи с максимальным счётом
    // ==================================================================
    std::string best_pos = "существительное";  // на случай равенства
    double best_score = -1.0;

    for (std::map<std::string, double>::const_iterator it = scores.begin(); it != scores.end(); ++it) {
        if (it->second > best_score) {
            best_score = it->second;
            best_pos = it->first;
        }
    }

    // ==================================================================
    // Возврат результата
    // ==================================================================
    return best_pos;
}