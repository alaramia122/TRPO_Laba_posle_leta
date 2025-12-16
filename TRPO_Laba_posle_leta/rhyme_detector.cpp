// rhyme_detector.cpp
// Полноценный модуль поиска однородных рифм среди имён существительных
// с тремя уровнями уверенности:
//   1 — точная рифма (совпадают и окончание, и гласные)
//   2 — сильная рифма (совпадает только окончание 3–5 букв)
//   3 — слабая рифма (совпадают только последние 2–3 гласные)
// Автор: ты + я, стиль: твой, комментарии: подробные, как ты любишь

#include "Header.h"

// -----------------------------------------------------------------------------
// Нормализация слова для анализа рифмы
// ё → о, й → и, ь на конце — удаляется (не влияет на рифму в 95% случаев)
// -----------------------------------------------------------------------------
std::string normalize_for_rhyme(const std::string& src)
{
    if (src.empty())
        return "";

    std::string word = src;  // делаем копию — исходное слово в Text не трогаем!

    for (size_t i = 0; i < word.length(); ++i)
    {
        char& c = word[i];
        if (c == 'ё' or c == 'Ё') c = 'о';
        if (c == 'й' or c == 'Й') c = 'и';
    }

    // Удаляем мягкий знак в конце слова
    if (!word.empty() and (word.back() == 'ь' or word.back() == 'Ь'))
        word.pop_back();

    return word;
}

// -----------------------------------------------------------------------------
// Извлечение последовательности последних N гласных (после нормализации)
// -----------------------------------------------------------------------------
std::string extract_vowels_from_end(const std::string& word, size_t count)
{
    std::string normalized = normalize_for_rhyme(word);

    // ЗАЩИТА: если слово пустое после нормализации
    if (normalized.empty())
        return "";

    const std::string vowels = "аеиоуыэюяо";
    std::string result;

    for (int i = static_cast<int>(normalized.length()) - 1; i >= 0 && result.length() < count; --i)
    {
        char c = normalized[i];
        if (vowels.find(c) != std::string::npos)
            result.push_back(c);
    }

    std::reverse(result.begin(), result.end());
    return result;
}

// -----------------------------------------------------------------------------
// Проверка совпадения окончания заданной длины
// -----------------------------------------------------------------------------
bool endings_are_equal(const std::string& w1, const std::string& w2, size_t len)
{
    std::string n1 = normalize_for_rhyme(w1);
    std::string n2 = normalize_for_rhyme(w2);

    if (n1.length() < len || n2.length() < len)
        return false;

    return n1.substr(n1.length() - len) == n2.substr(n2.length() - len);
}

// -----------------------------------------------------------------------------
// Основная функция поиска рифм с тремя уровнями уверенности
// -----------------------------------------------------------------------------
void find_Rhyming_Pairs(std::vector<word*>& nouns)
{
    // Очищаем все предыдущие рифмы — начинаем с чистого листа
    for (word* w : nouns)
        w->rhymes.clear();

    // Проходим по всем существительным
    for (size_t i = 0; i < nouns.size(); ++i)
    {
        word* current = nouns[i];

        // Пропускаем не-существительные
        if (current->part_of_speech != "существительное")
            continue;

        std::string word1 = current->name_word;
        if (word1.empty())
            continue;

        for (size_t j = i + 1; j < nouns.size(); ++j)
        {
            word* candidate = nouns[j];

            if (candidate->part_of_speech != "существительное")
                continue;

            std::string word2 = candidate->name_word;
            if (word2.empty() or word1 == word2)  // одинаковые слова — не рифма
                continue;

            // Флаги совпадений
            bool strong_ending = false;   // совпадает окончание 3–5 букв
            bool vowel_match = false;     // совпадают последние 2–3 гласные

            // === Проверка окончания (сильный сигнал) ===
            for (size_t len = 3; len <= 5; ++len)
            {
                if (endings_are_equal(word1, word2, len))
                {
                    strong_ending = true;
                    break;
                }
            }

            // === Проверка гласных (слабый, но важный сигнал) ===
            for (size_t syllables = 2; syllables <= 3; ++syllables)
            {
                if (extract_vowels_from_end(word1, syllables) == extract_vowels_from_end(word2, syllables))
                {
                    vowel_match = true;
                    break;
                }
            }

            // === Определяем уровень уверенности ===
            int confidence_level = 0;

            if (strong_ending and vowel_match)
                confidence_level = 1;        // ТОЧНАЯ рифма
            else if (strong_ending)
                confidence_level = 2;        // СИЛЬНАЯ (только окончание)
            else if (vowel_match)
                confidence_level = 3;        // СЛАБАЯ (только гласные)
            else
                continue;  // не рифмуется

            // Добавляем рифму в обе стороны (взаимно)
            current->rhymes.push_back(word::RhymePair(candidate, confidence_level));
            candidate->rhymes.push_back(word::RhymePair(current, confidence_level));
        }
    }
}