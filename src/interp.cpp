#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdint>
#include <stdexcept>
#include <iomanip>
#include <windows.h>

using namespace std;

const size_t MEMORY_SIZE = 1 << 20;

// Машинный код программы
vector<uint8_t> instructionMemory;

// Память данных
vector<uint32_t> dataMemory(MEMORY_SIZE, 0);

// Стек
vector<uint32_t> stackMemory;

// Считывание бинарного файла
void loadProgram(const string& filename)
{
    ifstream file(filename, ios::binary);

    if (!file.is_open())
        throw runtime_error("Не удалось открыть бинарный файл");

    vector<char> buffer(
        (istreambuf_iterator<char>(file)),
        istreambuf_iterator<char>()
    );

    if (buffer.empty())
        throw runtime_error("Бинарный файл пуст");

    instructionMemory.clear();

    for (unsigned char byte : buffer)
        instructionMemory.push_back(byte);

    cout << "Программа загружена.\n";
    cout << "Размер программы: "
        << instructionMemory.size() << " байт\n";
}

// Получение байта из памяти команд
uint8_t readByte(size_t& pc)
{
    if (pc >= instructionMemory.size())
        throw runtime_error("Выход за границы памяти команд");

    return instructionMemory[pc++];
}

// Получение элемента со стека
uint32_t popStack()
{
    if (stackMemory.empty())
        throw runtime_error("Ошибка: стек пуст");

    uint32_t value = stackMemory.back();
    stackMemory.pop_back();

    return value;
}

// Проверка адреса памяти
void checkAddress(uint64_t address)
{
    if (address >= MEMORY_SIZE)
        throw runtime_error("Выход за границы памяти данных");
}

// Выполнение программы
void executeProgram()
{
    size_t pc = 0;
    size_t commandCount = 0;

    while (pc < instructionMemory.size())
    {
        uint8_t opcode = readByte(pc);

        commandCount++;

        // PUSH
        if (opcode == 214)
        {
            uint32_t low = readByte(pc);
            uint32_t high = readByte(pc) & 0x3F;

            uint32_t value = low | (high << 8);

            stackMemory.push_back(value);

            cout << "PUSH " << value << '\n';
        }

        // LOAD
        else if (opcode == 60)
        {
            uint32_t low = readByte(pc);
            uint32_t high = readByte(pc);

            uint32_t offset = low | (high << 8);

            uint32_t baseAddress = popStack();

            uint64_t address =
                static_cast<uint64_t>(baseAddress) + offset;

            checkAddress(address);

            uint32_t value = dataMemory[address];

            stackMemory.push_back(value);

            cout << "LOAD: адрес " << address
                << ", значение " << value << '\n';
        }

        // STORE
        else if (opcode == 87)
        {
            // Сначала снимаем адрес,
            // затем значение для записи.
            uint32_t address = popStack();
            uint32_t value = popStack();

            checkAddress(address);

            dataMemory[address] = value;

            cout << "STORE: адрес " << address
                << ", значение " << value << '\n';
        }
        else if (opcode == 218) // BSWAP
        {
            uint64_t packed = 0;

            for (int i = 0; i < 5; i++)
            {
                packed |= static_cast<uint64_t>(readByte(pc)) << (i * 8);
            }

            uint32_t b = packed & 0xFFFFF;
            uint32_t c = (packed >> 20) & 0xFFFFF;

            checkAddress(b);
            checkAddress(c);

            swap(dataMemory[b], dataMemory[c]);

            cout << "BSWAP: адреса " << b << " и " << c << '\n';
        }
        else
        {
            throw runtime_error(
                "Неизвестный или пока не реализованный код команды: "
                + to_string(opcode)
            );
        }
    }

    cout << "\nВыполнение завершено.\n";
    cout << "Количество команд: " << commandCount << '\n';
    cout << "Элементов в стеке: " << stackMemory.size() << '\n';
}

// Сохранение диапазона памяти в XML
void saveMemoryXML(
    const string& filename,
    uint32_t startAddress,
    uint32_t endAddress)
{
    ofstream file(filename);

    if (!file.is_open())
        throw runtime_error("Не удалось создать XML-файл");

    file << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    file << "<memory>\n";

    for (uint32_t address = startAddress;
        address <= endAddress;
        address++)
    {
        file << "    <cell address=\"" << address
            << "\" value=\"" << dataMemory[address]
            << "\" />\n";
    }

    file << "</memory>\n";

    if (!file)
        throw runtime_error("Ошибка записи XML-файла");

    cout << "\nДамп памяти сохранён: " << filename << '\n';
}

// Преобразование аргумента в число
uint32_t parseArgument(const string& value)
{
    size_t position = 0;
    unsigned long long number = stoull(value, &position);

    if (position != value.size() || number >= MEMORY_SIZE)
        throw runtime_error("Некорректный адрес памяти");

    return static_cast<uint32_t>(number);
}

// Точка входа
int main(int argc, char* argv[])
{
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);

    if (argc != 5)
    {
        cout << "Использование:\n";
        cout << "interpreter.exe <input.bin> <output.xml> "
            << "<start_address> <end_address>\n";

        return 1;
    }

    try
    {
        string inputFile = argv[1];
        string outputFile = argv[2];

        uint32_t startAddress = parseArgument(argv[3]);
        uint32_t endAddress = parseArgument(argv[4]);

        if (startAddress > endAddress)
            throw runtime_error("Начальный адрес больше конечного");

        loadProgram(inputFile);

        cout << "\nВыполнение программы:\n";
        cout << "-----------------------------\n";

        executeProgram();

        saveMemoryXML(outputFile, startAddress, endAddress);
    }
    catch (const exception& e)
    {
        cerr << "\nОшибка интерпретатора: "
            << e.what() << '\n';

        return 1;
    }

    return 0;
}
