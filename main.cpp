#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <cctype>

class FileError : public std::exception {
    std::string msg;
public:
    explicit FileError(const std::string& m) : msg(m) {}
    const char* what() const noexcept override { return msg.c_str(); }
};

std::string lower(const std::string& s) {
    std::string r = s;
    for (char& c : r) c = std::tolower(static_cast<unsigned char>(c));
    return r;
}

// Удаляет знаки препинания с начала и конца строки
std::string stripPunct(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::ispunct(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::ispunct(static_cast<unsigned char>(s[e-1]))) --e;
    return s.substr(b, e - b);
}

// Удаляет пробельные символы с начала и конца строки
std::string trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e-1]))) --e;
    return s.substr(b, e - b);
}

int distance1(const std::string& a, const std::string& b) {
    if (a.size() > b.size() + 1 || b.size() > a.size() + 1) return 2;
    size_t i = 0, j = 0, edits = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] == b[j]) { ++i; ++j; continue; }
        if (++edits > 1) return 2;
        if (a.size() > b.size()) ++i;
        else if (b.size() > a.size()) ++j;
        else { ++i; ++j; }
    }
    edits += (a.size() - i) + (b.size() - j);
    return edits <= 1 ? edits : 2;
}

struct Token {
    std::string clean;   // слово без пунктуации, в нижнем регистре
    std::string prefix;  // пунктуация перед словом
    std::string suffix;  // пунктуация после слова
};

// Разбивает слово на prefix / clean / suffix
Token splitWord(const std::string& w) {
    Token t;
    size_t b = 0, e = w.size();
    while (b < e && std::ispunct(static_cast<unsigned char>(w[b]))) ++b;
    while (e > b && std::ispunct(static_cast<unsigned char>(w[e-1]))) --e;
    t.prefix = w.substr(0, b);
    t.clean = lower(w.substr(b, e - b));
    t.suffix = w.substr(e);
    return t;
}

// Сохранение словаря
void saveDict(const std::string& path, const std::map<std::string, std::string>& dict) {
    std::ofstream out(path);
    if (!out) throw FileError("Не удалось записать " + path);
    for (const auto& kv : dict) out << kv.first << ", " << kv.second << '\n';
}

int main() {
    const std::string textPath = "../text.txt";
    const std::string dictPath = "../dict.txt";

    // Читаем весь текст в строку
    std::ifstream tf(textPath);
    if (!tf) throw FileError("Не удалось открыть " + textPath);
    std::stringstream tb;
    tb << tf.rdbuf();
    std::string text = tb.str();

    // Читаем словарь: строка "слово, перевод"
    std::ifstream df(dictPath);
    if (!df) throw FileError("Не удалось открыть " + dictPath);

    std::map<std::string, std::string> dict;
    std::string line;
    while (std::getline(df, line)) {
        std::stringstream ls(line);
        std::string left, right;
        if (std::getline(ls, left, ',') && std::getline(ls, right)) {
            dict[lower(trim(stripPunct(left)))] = lower(trim(stripPunct(right)));
        }
    }
    df.close();

    // Разбиваем текст на слова-токены
    std::vector<Token> tokens;
    std::stringstream ts(text);
    std::string w;
    while (ts >> w) tokens.push_back(splitWord(w));

    // Ищет в словаре слово, отличающееся не более чем на 1 символ
    auto findClose = [&](const std::string& word) -> std::string {
        for (const auto& kv : dict) {
            if (distance1(word, kv.first) <= 1) return kv.second;
        }
        return "";
    };

    // Собираем уникальные слова, которых нет в словаре
    std::set<std::string> unknowns;
    for (const auto& t : tokens) if (!dict.count(t.clean)) unknowns.insert(t.clean);

    // Для каждого неизвестного слова спрашиваем режим отдельно
    bool dictChanged = false;
    for (const auto& u : unknowns) {
        std::cout << "\nСлово '" << u << "' отсутствует в словаре.\n"
                  << "1 - оставить как есть\n"
                  << "2 - перевести по похожему слову\n"
                  << "3 - добавить перевод в словарь\n"
                  << "Ваш выбор: ";
        int mode = 0;
        std::cin >> mode;
        std::cin.ignore();

        if (mode == 2) {
            std::string close = findClose(u);
            if (!close.empty()) {
                std::cout << "Найдено похожее слово, перевод: " << close << '\n';
                dict[u] = close;
                dictChanged = true;
            } else {
                std::cout << "Похожее слово не найдено, оставляем как есть.\n";
            }
        } else if (mode == 3) {
            std::string close = findClose(u);
            if (!close.empty()) {
                std::cout << "Найдено похожее слово, используем перевод: " << close << '\n';
                dict[u] = close;
                dictChanged = true;
            } else {
                std::cout << "Перевод для '" << u << "' (Enter — пропустить): ";
                std::string tr;
                std::getline(std::cin, tr);
                if (!tr.empty()) {
                    dict[u] = lower(trim(tr));
                    dictChanged = true;
                }
            }
        }
        // mode == 1 — ничего не делаем, слово останется как есть
    }

    if (dictChanged) saveDict(dictPath, dict);

    // Выводим текст с переводом, сохраняя пунктуацию
    for (const auto& t : tokens) {
        std::cout << t.prefix;
        auto it = dict.find(t.clean);
        if (it != dict.end()) {
            std::cout << it->second;
        } else {
            std::cout << t.clean;
        }
        std::cout << t.suffix << ' ';
    }
    std::cout << '\n';
    return 0;
}