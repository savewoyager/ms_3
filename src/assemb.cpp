
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <windows.h>
using namespace std;

// Внутреннее представление одной команды УВМ
struct Instruction
{
    uint8_t opcode;
    uint32_t b;
    uint32_t c;
    uint8_t size;
    string name;
};

// Удаление пробелов в начале и конце строки
string trim(const string& str)
{
    size_t first = str.find_first_not_of(" \t\r\n");

    if (first == string::npos)
        return "";

    size_t last = str.find_last_not_of(" \t\r\n");

    return str.substr(first, last - first + 1);
}

// Разделение CSV-строки по запятым
vector<string> splitCSV(const string& line)
{
    vector<string> fields;
    string field;
    stringstream ss(line);

    while (getline(ss, field, ','))
        fields.push_back(trim(field));

    // Учитываем пустое последнее поле
    if (!line.empty() && line.back() == ',')
        fields.push_back("");

    return fields;
}

// Преобразование строки в целое число с проверкой
uint32_t parseNumber(const string& value, uint32_t maxValue)
{
    if (value.empty())
        throw runtime_error("Пустой операнд");

    for (char ch : value)
    {
        if (ch < '0' || ch > '9')
            throw runtime_error("Операнд должен быть целым неотрицательным числом");
    }

    unsigned long long number = stoull(value);

    if (number > maxValue)
        throw runtime_error("Операнд выходит за допустимый диапазон");

    return static_cast<uint32_t>(number);
}

// Трансляция одной CSV-строки
Instruction parseInstruction(const vector<string>& fields)
{
    if (fields.empty() || fields[0].empty())
        throw runtime_error("Не указана команда");

    Instruction instruction{};

    if (fields[0] == "PUSH")
    {
        if (fields.size() != 2)
            throw runtime_error("PUSH принимает один операнд");

        instruction.opcode = 214;
        instruction.b = parseNumber(fields[1], 16383);
        instruction.c = 0;
        instruction.size = 3;
        instruction.name = "PUSH";
    }
    else if (fields[0] == "LOAD")
    {
        if (fields.size() != 2)
            throw runtime_error("LOAD принимает один операнд");

        instruction.opcode = 60;
        instruction.b = parseNumber(fields[1], 65535);
        instruction.c = 0;
        instruction.size = 3;
        instruction.name = "LOAD";
    }
    else if (fields[0] == "STORE")
    {
        if (fields.size() != 1)
            throw runtime_error("STORE не принимает операнды");

        instruction.opcode = 87;
        instruction.b = 0;
        instruction.c = 0;
        instruction.size = 1;
        instruction.name = "STORE";
    }
    else if (fields[0] == "BSWAP")
    {
        if (fields.size() != 3)
            throw runtime_error("BSWAP принимает два операнда");

        instruction.opcode = 218;
        instruction.b = parseNumber(fields[1], 1048575);
        instruction.c = parseNumber(fields[2], 1048575);
        instruction.size = 6;
        instruction.name = "BSWAP";
    }
    else
    {
        throw runtime_error("Неизвестная команда: " + fields[0]);
    }

    return instruction;
}

// Чтение и трансляция всей программы
vector<Instruction> assemble(const string& filename)
{
    ifstream file(filename);

    if (!file.is_open())
        throw runtime_error("Не удалось открыть входной файл: " + filename);

    vector<Instruction> program;
    string line;
    int lineNumber = 0;

    while (getline(file, line))
    {
        lineNumber++;
        line = trim(line);

        if (line.empty())
            continue;

        try
        {
            vector<string> fields = splitCSV(line);
            program.push_back(parseInstruction(fields));
        }
        catch (const exception& e)
        {
            throw runtime_error(
                "Ошибка в строке " + to_string(lineNumber) +
                ": " + e.what()
            );
        }
    }

    if (program.empty())
        throw runtime_error("Входная программа не содержит команд");

    return program;
}

// Вывод промежуточного представления
void printProgram(const vector<Instruction>& program)
{
    for (size_t i = 0; i < program.size(); i++)
    {
        const Instruction& instruction = program[i];

        cout << "Команда " << i + 1 << ": "
             << instruction.name << '\n';

        cout << "Поле A: " << static_cast<int>(instruction.opcode)
             << '\n';

        if (instruction.name != "STORE")
            cout << "Поле B: " << instruction.b << '\n';

        if (instruction.name == "BSWAP")
            cout << "Поле C: " << instruction.c << '\n';

        cout << "Размер: " << static_cast<int>(instruction.size)
             << " байт\n\n";
    }

    cout << "Всего команд: " << program.size() << '\n';
}

// Точка входа
int main(int argc, char* argv[])
{
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
    if (argc != 4)
    {
        cout << "Использование:\n";
        cout << "assemb.exe <input.csv> <output.bin> --test\n";
        return 1;
    }

    string inputFile = argv[1];
    string outputFile = argv[2];
    string mode = argv[3];

    if (mode != "--test")
    {
        cerr << "Ошибка: на первом этапе доступен режим --test\n";
        return 1;
    }

    try
    {
        vector<Instruction> program = assemble(inputFile);

        printProgram(program);

        cout << "\nАссемблирование успешно завершено.\n";
    }
    catch (const exception& e)
    {
        cerr << "Ошибка ассемблера: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
