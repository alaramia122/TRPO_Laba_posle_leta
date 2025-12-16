#pragma once


//MorphTag писала нейронка. Настройки хеширования мне пока неподвластны.

/*
	MorphTag — тег морфемы: содержит слово/окончание и его вес.
	Нужен, потому что std::pair<string, float> не хешируется в unordered_set.
	Мы создаём свою структуру — и пишем для неё хеш-функцию.
*/
struct MorphTag {
	std::string form;   // само слово или окончание: "ость", "я", "в"
	float       weight; // вес уникальности

	// Конструктор для удобства
	MorphTag(const std::string& f, float w) : form(f), weight(w) {}

	// ОБЯЗАТЕЛЬНО: оператор сравнения для unordered_set
	bool operator==(const MorphTag& other) const {
		return form == other.form && weight == other.weight;
	}
};

// Хеш-функция для MorphTag — без неё будет та же ошибка!
namespace std {
	template<>
	struct hash<MorphTag> {
		size_t operator()(const MorphTag& tag) const {
			// Хешируем только форму (вес не влияет на уникальность)
			return hash<std::string>()(tag.form);
		}
	};
}


/*
	POSData — основная структура для хранения всех морфологических данных.
	Мы храним информацию о том, какие слова и окончания относятся к каким частям речи,
	и какой у них "вес уверенности" (чем уникальнее морфема — тем выше вес).
*/

struct POSData {
	/*
		exact_words:
		Ключ — часть речи (например, "союз", "предлог")
		Значение — множество пар {слово, вес
		Пример: "союз" → {"и", 15.0}, "предлог" → {"в", 12.0}
		Слова из этой группы определяются по точному совпадению.
		Вес высокий, потому что эти слова почти всегда принадлежат одной части речи.
	*/
	std::unordered_map<std::string, std::unordered_set<MorphTag>> exact_words;
	/*
		endings:
		Ключ — часть речи (например, "существительное", "глагол")
		Значение — множество парокончание, вес
		Пример: "существительное" → {"ость", 18.4}, "глагол" → {"ить", 14.2}
		Эти окончания используются для анализа слов, не попавших в exact_words.
		Вес рассчитывается по формуле: длина × (общее_количество_частей_речи / сколько_частей_речи_используют_это_окончание)
	*/
	std::unordered_map<std::string, std::unordered_set<MorphTag>> endings;
	/*
		exact_pos:
		Список частей речи, которые определяются по точному совпадению.
		Нужен только на этапе загрузки данных.
		Если имя файла совпадает с одним из этих названий — его содержимое идёт в exact_words.
		Иначе — в endings.
	*/
	std::unordered_set<std::string> exact_pos = {
		"местоимение", "предлог", "союз", "частица", "междометие", "числительное"
	};
};

/*
	ContextRules — система контекстных правил для POS-теггера

	Содержит:
		defaults   — базовая вероятность части речи (если нет других сигналов)
		bigrams    — вероятность "предыдущая_часть_речи → текущая_частьречи"
		trigrams   — вероятность "две_предыдущие → текущая"

	Все данные загружаются из внешних файлов.
*/
struct ContextRules {
	std::unordered_map<std::string, double> defaults;      // "существительное" → 0.4
	std::unordered_map<std::string, double> bigrams;       // "предлог+существительное" → 0.92
	std::unordered_map<std::string, double> trigrams;      // "прилагательное+существительное+глагол" → 0.88

	bool loaded = false;  // флаг: загружены ли данные
};

struct RhymeSettings {
	bool show_level1;  // Показывать точные рифмы (уровень 1)
	bool show_level2;  // Показывать сильные рифмы (уровень 2)
	bool show_level3;  // Показывать слабые рифмы (уровень 3)

	// Конструктор с значениями по умолчанию — все уровни включены
	RhymeSettings() : show_level1(true), show_level2(true), show_level3(true) {}
};



struct word {
	std::string name_word;                                      // Само слово
	std::string part_of_speech;                                // Часть речи
	std::vector<int> the_number_in_the_sentence;                   // Индекс слова в предложении
	std::vector<int> the_number_of_the_sentence_in_the_text;   // Номер предложения
	std::vector<std::vector<std::string>> context;             // Контекст (предыдущие части речи)
	
	struct RhymePair {
		word* partner;      // указатель на слово-рифму
		int   confidence;   // 1 = точная, 2 = сильная, 3 = слабая
	
		RhymePair(word* p, int c) : partner(p), confidence(c) {}
	};

	
	std::vector<RhymePair> rhymes;							// Вектор адресов рифмующихся слов

	word(std::string name, int index, int nyn_index, const std::string& pos = "", const std::vector<std::string>& ctx = {}) {
		this->name_word = name;
		this->part_of_speech = pos;
		this->the_number_in_the_sentence.push_back(index);
		this->the_number_of_the_sentence_in_the_text.push_back(nyn_index);
		if (!ctx.empty()) this->context.push_back(ctx);
	}
};


struct Input_data
{
	bool Esc_controller;
	bool Enter_controller;
	bool Del_controller;
	bool Left_controller;
	bool Up_controller;
	bool Right_controller;
	bool Down_controller;
	std::string result;
};
