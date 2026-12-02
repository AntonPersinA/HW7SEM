#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <stdexcept>
#include <iomanip>

// Свой класс исключений
class ParseError : public std::runtime_error {
public:
    explicit ParseError(const std::string& msg) : std::runtime_error(msg) {}
};

struct Table {
    std::vector<std::string> headers;
    std::vector<std::vector<double>> data;
};

Table parseFile(const std::string& filename) {
    std::ifstream in(filename);
    if (!in.is_open()) {
        throw ParseError("Не удалось открыть файл: " + filename);
    }

    Table result;
    std::string line;
    std::size_t lineNum = 0;

    // Читаем первую строку: названия столбцов
    if (!std::getline(in, line)) {
        throw ParseError("Файл пуст");
    }
    ++lineNum;

    {
        std::istringstream iss(line);
        std::string header;
        while (std::getline(iss, header, '\t')) {
            if (!header.empty() && header.back() == '\r') header.pop_back(); // убираем возможный \r в конце (CRLF)
            result.headers.push_back(header);
        }
    }

    if (result.headers.empty()) {
        throw ParseError("Строка 1: не найдено ни одного названия столбца");
    }

    const std::size_t expectedCols = result.headers.size();

    // Читаем данные
    while (std::getline(in, line)) {
        ++lineNum;

        // Пропускаем пустые строки
        if (line.empty() || line == "\r") continue;

        std::vector<double> row;
        std::istringstream iss(line);
        std::string token;
        std::size_t col = 0;

        while (std::getline(iss, token, '\t')) {
            ++col;
            if (!token.empty() && token.back() == '\r') token.pop_back();

            // Попытка преобразовать в число
            std::istringstream numStream(token);
            double value;
            numStream >> value;

            if (numStream.fail() || !numStream.eof()) {
                throw ParseError(
                        "Строка " + std::to_string(lineNum) +
                        ", столбец " + std::to_string(col) +
                        ": '" + token + "' не является числом"
                );
            }
            row.push_back(value);
        }

        if (row.size() != expectedCols) {
            throw ParseError(
                    "Строка " + std::to_string(lineNum) +
                    ": ожидалось " + std::to_string(expectedCols) +
                    " чисел, найдено " + std::to_string(row.size())
            );
        }

        result.data.push_back(std::move(row));
    }

    return result;
}

void printTable(const Table& t) {
    // Ширина каждого столбца
    std::vector<std::size_t> widths(t.headers.size());
    for (std::size_t i = 0; i < t.headers.size(); ++i) {
        widths[i] = t.headers[i].size();
    }

    // Отформатирование чисел в строки, чтобы узнать ширину
    std::vector<std::vector<std::string>> cells;
    cells.reserve(t.data.size());
    for (const auto& row : t.data) {
        std::vector<std::string> srow;
        srow.reserve(row.size());
        for (std::size_t i = 0; i < row.size(); ++i) {
            std::ostringstream oss;
            oss << std::setprecision(10) << row[i];
            std::string s = oss.str();
            if (s.size() > widths[i]) widths[i] = s.size();
            srow.push_back(std::move(s));
        }
        cells.push_back(std::move(srow));
    }

    // Заголовок
    for (std::size_t i = 0; i < t.headers.size(); ++i) {
        std::cout << std::left << std::setw(static_cast<int>(widths[i]) + 2)
                  << t.headers[i];
    }
    std::cout << '\n';
    for (std::size_t i = 0; i < t.headers.size(); ++i) {
        std::cout << std::string(widths[i] + 2, '-');
    }
    std::cout << '\n';

    // Данные
    for (const auto& srow : cells) {
        for (std::size_t i = 0; i < srow.size(); ++i) {
            std::cout << std::left << std::setw(static_cast<int>(widths[i]) + 2)
                      << srow[i];
        }
        std::cout << '\n';
    }
}

int main(int argc, char* argv[]) {
    std::string filename = (argc > 1) ? argv[1] : "../data.txt";

    try {
        Table t = parseFile(filename);
        printTable(t);
    } catch (const ParseError& e) {
        std::cerr << "Ошибка разбора: " << e.what() << '\n';
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Неожиданная ошибка: " << e.what() << '\n';
        return 1;
    }

    return 0;
}