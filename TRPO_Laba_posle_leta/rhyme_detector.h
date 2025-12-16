#pragma once

// Функция для нормализации слова. Тут нужна для использования в display_Rhymes
std::string normalize_for_rhyme(const std::string& src);

// Функция для нахождения рифмующихся пар слов
void find_Rhyming_Pairs(std::vector<word*>& nouns);