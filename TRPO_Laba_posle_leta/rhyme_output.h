#pragma once


// Функция для вывода рифм на консоль
void display_Rhymes(std::vector<word*>& nouns, const std::string& filename, const RhymeSettings& settings);

// Функция для записи рифм в текстовый файл
void save_Rhymes_To_File(std::vector<word*>& nouns, const std::string& filename, const RhymeSettings& settings);