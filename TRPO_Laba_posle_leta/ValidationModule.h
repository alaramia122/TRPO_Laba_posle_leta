#pragma once

// ValidationModule.h
// Модуль для оценки качества POS-теггера
// Сравнивает результат работы теггера с эталонной разметкой (gold standard)
// Вычисляет точность, полноту, F1-меру и общую точность

class Validator {
private:
    // Статистика по каждой части речи
    struct Stats {
        int total_in_gold = 0;      // сколько раз эта часть речи встречается в эталоне
        int correctly_found = 0;    // сколько раз наш теггер правильно определил
        int wrongly_assigned = 0;   // сколько раз мы ошибочно приписали эту часть речи

        double precision() const {
            int predicted = correctly_found + wrongly_assigned;
            return predicted > 0 ? 100.0 * correctly_found / predicted : 0.0;
        }

        double recall() const {
            return total_in_gold > 0 ? 100.0 * correctly_found / total_in_gold : 0.0;
        }

        double f1() const {
            double p = precision();
            double r = recall();
            return (p + r) > 0 ? 2 * p * r / (p + r) : 0.0;
        }
    };

    std::unordered_map<std::string, std::string> gold_standard;
    std::unordered_map<std::string, Stats> stats;

    struct RhymeStats {
        int true_positive = 0;
        int false_positive = 0;
        int false_negative = 0;
        int total_gold = 0;

        int total_found() const { return true_positive + false_positive; }
        double precision() const { return total_found() ? 100.0 * true_positive / total_found() : 0.0; }
        double recall()    const { return total_gold ? 100.0 * true_positive / total_gold : 0.0; }
        double f1()        const { double p = precision(), r = recall(); return (p + r) > 0 ? 2 * p * r / (p + r) : 0.0; }
    };

    // 0 = все рифмы, 1 = точные, 2 = сильные, 3 = слабые
    RhymeStats rhyme_stats[4];

    std::set<std::pair<std::string, std::string>> gold_rhyme_pairs;
    std::set<std::pair<std::string, std::string>> found_rhyme_pairs[4];

public:
    // Запуск валидации: сравниваем наш Text с эталонным файлом
    void validate(const std::vector<word*>& Text, const std::string& gold_filename);

    // Красивый вывод результатов
    void printReport() const;

    // === ВАЛИДАЦИЯ РИФМ ===
    void validateRhymes(const std::vector<word*>& text,
        const std::string& gold_rhymes_file,
        const RhymeSettings& settings);

    void printRhymeReport() const;

    // === ОБЩАЯ РЕЗУЛЬТАТИВНОСТЬ ===
    void printOverallReport() const;

    // Сохранение ошибок в файл (по желанию)
    void saveErrorsToFile(const std::vector<word*>& Text, const std::string& output_filename) const;
};