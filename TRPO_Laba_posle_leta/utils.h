#pragma once

bool contains_only(std::string const& str, char flag);											//проверяет соответствие символов строки условию

std::vector <std::string> Cutter_of_string(std::string const& stroka, const char razdel);		//режет прочитанную строку по символу-разделителю в вектор строк

std::vector <char> Cutter_of_string_char(std::string const& stroka, const char razdel);			//режет прочитанную строку по символу-разделителю в вектор чаров

Input_data input_data_reader(bool flag, bool flag2 = true, bool flag3 = false);					//читает клавиатуру. Первый флаг отвечает за режим работы чтения. Один символ или до ввода enter.