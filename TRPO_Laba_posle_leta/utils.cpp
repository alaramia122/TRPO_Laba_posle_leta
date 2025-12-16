#include "Header.h"

using namespace std;
bool contains_only(std::string const& str, char flag) {
	switch (flag)
	{			//только буквы
	case 'б':	return str.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZабвгдеёжзийклмнопрстуфхцчшщъыьэюяАБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ") ==
		std::string::npos;
		break;	//только кириллица
	case 'р':	return str.find_first_not_of("абвгдеёжзийклмнопрстуфхцчшщъыьэюяАБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ") == std::string::npos;
		break;	//только латиница
	case 'а':	return str.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ") == std::string::npos;
		break;	//только цифры
	case 'ц':	return str.find_first_not_of("0123456789") == std::string::npos;
		break;	//все кроме этих символов
	case 'з':	return str.find_first_of(".!?\"'…") == std::string::npos;
		break;	//все кроме этих символов
	case 'с':	return str.find_first_of(",,></|=+&^%$#@*(){}[]№;:'»«\\") == std::string::npos;
		break;
	default:	return false;
		break;
	}
}

std::vector <std::string> Cutter_of_string(std::string const& stroka, const char razdel) {		//режем прочитанную строку по строкам-разделителям в вектор строк
	// строим поток из строки
	std::stringstream ss(stroka);
	std::string s;
	std::vector <std::string> out;
	while (getline(ss, s, razdel)) {
		out.push_back(s);
	}
	return out;
}

std::vector <char> Cutter_of_string_char(std::string const& stroka, const char razdel) {	//режем прочитанную строку по строкам-разделителям в вектор строк
	//Если нужно получить чаровый массив.
// строим поток из строки
	std::stringstream ss(stroka);
	std::string s;
	std::vector <char> out;
	while (getline(ss, s, razdel)) {
		out.push_back(*s.c_str());
	}
	return out;
}

Input_data input_data_reader(bool flag, bool flag2, bool flag3) {
	Input_data output_data;																						//создаём исходящую структуру
	output_data.Esc_controller = false;
	output_data.Enter_controller = false;
	output_data.Left_controller = false;
	output_data.Up_controller = false;
	output_data.Right_controller = false;
	output_data.Down_controller = false;
	output_data.Del_controller = false;
	char iinput;
	char iinput2;
	do {																										//начинаем чтение
		iinput = _getch();
		char i = iinput;
		switch (iinput)
		{
		case 27: output_data.Esc_controller = true; flag = false;												//проверяем Esc
			break;
		case 13:
			flag = false;																					//проверяем Enter
			output_data.Enter_controller = true;
			break;
		case 8: if (output_data.result.size())output_data.result.erase(output_data.result.size() - 1); std::cout << "\b \b";//проверяем Backspace
			break;
		case -32:	if (flag3) {
			iinput2 = _getch();																		//нажата стрелочка
			switch (iinput2)
			{
			case 75: output_data.Left_controller = true;											//проверяем стрелочка влево
				break;
			case 72: output_data.Up_controller = true;												//проверяем стрелочка вверх
				break;
			case 77: output_data.Right_controller = true;											//проверяем стрелочка вправо
				break;
			case 80: output_data.Down_controller = true;											//проверяем стрелочка вниз
				break;
			case 83: output_data.Del_controller = true;																//проверяем Delete
				break;
			default:
				break;
			}
		}
				else {
			output_data.result.push_back(iinput);																//добавляем символ к строке
			if (flag2) std::cout << iinput;																						//выводим символ на экран
		}
				break;

		default:
			output_data.result.push_back(iinput);																//добавляем символ к строке
			if (flag2) std::cout << iinput;																						//выводим символ на экран
			break;
		}
	} while (flag);
	return output_data;																							//отправляем исходящую структуру
}
